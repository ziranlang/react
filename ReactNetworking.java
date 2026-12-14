package com.ziran.modules;

import android.util.Base64;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.net.CookieManager;
import java.net.HttpURLConnection;
import java.net.SocketTimeoutException;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.Collections;
import java.util.HashMap;
import java.util.Iterator;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.Future;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/**
 * Per-runtime Android connections. An app opts into networking in its own
 * manifest. Results cross the ZX boundary in request order on the UI thread.
 */
final class ReactNetworking {
    private final CookieManager cookies = new CookieManager();
    private final HashMap<Integer, Request> requests = new HashMap<>();
    private final ThreadPoolExecutor workers = new ThreadPoolExecutor(
        4, 4, 20, TimeUnit.SECONDS, new ArrayBlockingQueue<Runnable>(32));
    private int next;
    ReactNetworking() {
        workers.allowCoreThreadTimeOut(true);
    }

    private final class Request implements Runnable {
        final int id;
        final JSONArray args;
        final ArrayBlockingQueue<JSONArray> events = new ArrayBlockingQueue<>(16);
        volatile HttpURLConnection connection;
        Future<?> task;
        Request(int id, JSONArray args) {
            this.id = id;
            this.args = args;
        }
        void emit(String name, Object... fields) throws InterruptedException {
            JSONArray data = new JSONArray().put(id);
            for (Object field : fields)
                data.put(field);
            events.put(new JSONArray().put(name).put(data));
        }
        private void transfer() throws Exception {
            URL url = new URL(args.getString(1));
            if (!url.getProtocol().equals("http") && !url.getProtocol().equals("https"))
                throw new IOException("Expected an HTTP or HTTPS URL");
            HttpURLConnection http = (HttpURLConnection) url.openConnection();
            connection = http;
            if (Thread.currentThread().isInterrupted())
                throw new InterruptedException();
            http.setRequestMethod(args.getString(0));
            int timeout = args.getInt(6);
            http.setConnectTimeout(timeout);
            http.setReadTimeout(timeout);
            boolean credentials = args.optBoolean(7);
            if (credentials) {
                for (Map.Entry<String, List<String>> header :
                    cookies.get(url.toURI(), Collections.emptyMap()).entrySet()) {
                    for (String value : header.getValue())
                        http.addRequestProperty(header.getKey(), value);
                }
            }
            JSONObject headers = args.getJSONObject(2);
            for (Iterator<String> keys = headers.keys(); keys.hasNext();) {
                String key = keys.next();
                http.setRequestProperty(key, headers.getString(key));
            }
            String type = args.getString(4);
            boolean text = type.equals("text");
            if (!text && !type.equals("base64"))
                throw new IOException("Unsupported network response type: " + type);
            if (!args.isNull(3)) {
                Object body = args.get(3);
                byte[] bytes;
                if (body instanceof String)
                    bytes = ((String) body).getBytes(StandardCharsets.UTF_8);
                else if (body instanceof JSONObject
                    && ((JSONObject) body).has("base64"))
                    bytes = Base64.decode(
                        ((JSONObject) body).getString("base64"), Base64.DEFAULT);
                else if (body instanceof JSONObject
                    && ((JSONObject) body).has("string"))
                    bytes = ((JSONObject) body)
                                .getString("string")
                                .getBytes(StandardCharsets.UTF_8);
                else
                    throw new IOException("Unsupported network request body");
                http.setDoOutput(true);
                http.setFixedLengthStreamingMode(bytes.length);
                try (OutputStream stream = http.getOutputStream()) {
                    stream.write(bytes);
                }
                emit("didSendNetworkData", bytes.length, bytes.length);
            }
            int status = http.getResponseCode();
            if (credentials)
                cookies.put(http.getURL().toURI(), http.getHeaderFields());
            JSONObject response = new JSONObject();
            for (Map.Entry<String, List<String>> header :
                http.getHeaderFields().entrySet()) {
                if (header.getKey() != null)
                    response.put(header.getKey(),
                        android.text.TextUtils.join(", ", header.getValue()));
            }
            emit("didReceiveNetworkResponse", status, response,
                http.getURL().toString());
            int total = http.getContentLength();
            boolean incremental = args.optBoolean(5);
            try (InputStream input =
                     status >= 400 ? http.getErrorStream() : http.getInputStream()) {
                if (input == null) {
                    emit("didReceiveNetworkData", "");
                    return;
                }
                if (text && incremental) {
                    InputStreamReader reader =
                        new InputStreamReader(input, StandardCharsets.UTF_8);
                    char[] buffer = new char[8193];
                    long loaded = 0;
                    for (int n;
                        (n = reader.read(buffer, 0, buffer.length - 1)) != -1;) {
                        // Never split a Unicode scalar across two JSON events.
                        if (n > 0 && Character.isHighSurrogate(buffer[n - 1])) {
                            int low = reader.read();
                            if (low < 0 || !Character.isLowSurrogate((char) low))
                                throw new IOException("Invalid UTF-16 pair");
                            buffer[n++] = (char) low;
                        }
                        String chunk = new String(buffer, 0, n);
                        loaded += chunk.getBytes(StandardCharsets.UTF_8).length;
                        emit("didReceiveNetworkIncrementalData", chunk, loaded, total);
                    }
                } else {
                    ByteArrayOutputStream data = new ByteArrayOutputStream();
                    byte[] buffer = new byte[16384];
                    for (int n; (n = input.read(buffer)) != -1;) {
                        if (Thread.currentThread().isInterrupted())
                            throw new InterruptedException();
                        data.write(buffer, 0, n);
                        if (incremental)
                            emit("didReceiveNetworkDataProgress", data.size(), total);
                    }
                    emit("didReceiveNetworkData",
                        text ? data.toString("UTF-8")
                             : Base64.encodeToString(
                                   data.toByteArray(), Base64.NO_WRAP));
                }
            }
        }
        @Override
        public void run() {
            try {
                String error = null;
                boolean timeout = false;
                try {
                    transfer();
                } catch (InterruptedException e) {
                    throw e;
                } catch (Exception e) {
                    error = e.toString();
                    timeout = e instanceof SocketTimeoutException;
                } finally {
                    if (connection != null)
                        connection.disconnect();
                }
                emit("didCompleteNetworkResponse", error, timeout);
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
        void abort() {
            task.cancel(true);
            HttpURLConnection http = connection;
            if (http != null)
                http.disconnect();
        }
    }
    synchronized int start(JSONArray args) {
        Request request = new Request(++next, args);
        request.task = workers.submit(request);
        requests.put(next, request);
        return next;
    }
    synchronized JSONArray poll(int id) throws JSONException {
        Request request = requests.get(id);
        if (request == null)
            return null;
        JSONArray batch = new JSONArray();
        while (batch.length() < 16) {
            JSONArray event = request.events.poll();
            if (event == null)
                break;
            batch.put(event);
            if (event.getString(0).equals("didCompleteNetworkResponse")) {
                requests.remove(id);
                break;
            }
        }
        return batch;
    }
    synchronized void abort(int id) {
        Request request = requests.remove(id);
        if (request != null)
            request.abort();
    }
    boolean clearCookies() {
        return cookies.getCookieStore().removeAll();
    }
    synchronized void close() {
        for (Request request : requests.values())
            request.abort();
        requests.clear();
        workers.shutdownNow();
    }
}
