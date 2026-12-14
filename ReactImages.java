package com.ziran.modules;

import android.content.ContentResolver;
import android.graphics.BitmapFactory;
import android.net.Uri;
import android.util.Base64;
import android.util.LruCache;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.HashMap;
import java.util.Iterator;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.FutureTask;
import java.util.concurrent.ThreadPoolExecutor;
import java.util.concurrent.TimeUnit;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** Android owns URI streams and decoder lifetimes. Never decode pixels for getSize. */
final class ReactImages {
    interface Result {
        void finish(Object value, Exception error);
    }
    private static final int LIMIT = 8 * 1024 * 1024;
    private final LruCache<String, byte[]> cache = new LruCache<String, byte[]>(LIMIT) {
        @Override
        protected int sizeOf(String key, byte[] bytes) {
            return bytes.length;
        }
    };
    private final ThreadPoolExecutor pool = new ThreadPoolExecutor(
        2, 2, 10, TimeUnit.SECONDS, new ArrayBlockingQueue<>(24));
    private final HashMap<Integer, FutureTask<Object>> requests = new HashMap<>();
    private final ContentResolver resolver;
    ReactImages(ContentResolver resolver) {
        this.resolver = resolver;
        pool.allowCoreThreadTimeOut(true);
    }
    synchronized void start(String op, JSONArray args, Result reply)
        throws JSONException {
        boolean prefetch = op.equals("imagePrefetch");
        int id = prefetch ? args.getInt(1) : 0;
        FutureTask<Object> task = new FutureTask<Object>(() -> read(op, args)) {
            @Override
            protected void done() {
                synchronized (ReactImages.this) {
                    if (prefetch && requests.get(id) == this)
                        requests.remove(id);
                }
                try {
                    reply.finish(get(), null);
                } catch (Exception error) {
                    reply.finish(null, error);
                }
            }
        };
        if (prefetch) {
            abort(id);
            requests.put(id, task);
        }
        try {
            pool.execute(task);
        } catch (RuntimeException e) {
            if (prefetch)
                requests.remove(id);
            throw e;
        }
    }
    synchronized void abort(int id) {
        FutureTask<?> task = requests.remove(id);
        if (task != null) {
            task.cancel(true);
            pool.remove(task);
        }
    }
    JSONObject query(JSONArray urls) throws JSONException {
        JSONObject result = new JSONObject();
        for (int i = 0; i < urls.length(); i++) {
            String url = urls.getString(i);
            if (cache.get(url) != null)
                result.put(url, "memory");
        }
        return result;
    }
    void clear() {
        cache.evictAll();
    }
    synchronized void close() {
        pool.shutdownNow();
        requests.clear();
        clear();
    }
    private Object read(String op, JSONArray args) throws Exception {
        String url = args.getString(0);
        JSONObject headers = args.optJSONObject(1);
        byte[] cached = headers == null ? cache.get(url) : null;
        HttpURLConnection connection = null;
        InputStream source;
        try {
            if (cached != null)
                source = new ByteArrayInputStream(cached);
            else if (url.startsWith("data:")) {
                int split = url.indexOf(',');
                if (split < 0 || !url.substring(0, split).endsWith(";base64"))
                    throw new IOException("Expected base64 image");
                if (url.length() - split > LIMIT * 4 / 3 + 8)
                    throw new IOException("Image too large");
                source = new ByteArrayInputStream(
                    Base64.decode(url.substring(split + 1), Base64.DEFAULT));
            } else if (url.startsWith("https://") || url.startsWith("http://")) {
                connection = (HttpURLConnection) new URL(url).openConnection();
                connection.setConnectTimeout(15000);
                connection.setReadTimeout(15000);
                if (headers != null)
                    for (Iterator<String> it = headers.keys(); it.hasNext();) {
                        String key = it.next();
                        connection.setRequestProperty(key, headers.getString(key));
                    }
                source = connection.getInputStream();
            } else
                source = resolver.openInputStream(Uri.parse(url));
            try (InputStream input = source) {
                if (input == null)
                    throw new IOException("Image not found");
                if (op.equals("imageSize")) {
                    BitmapFactory.Options bounds = new BitmapFactory.Options();
                    bounds.inJustDecodeBounds = true;
                    BitmapFactory.decodeStream(input, null, bounds);
                    if (bounds.outWidth < 1 || bounds.outHeight < 1)
                        throw new IOException("Invalid image");
                    return new JSONObject()
                        .put("width", bounds.outWidth)
                        .put("height", bounds.outHeight);
                }
                ByteArrayOutputStream data = new ByteArrayOutputStream();
                byte[] chunk = new byte[16384];
                for (int n; (n = input.read(chunk)) != -1;) {
                    if (Thread.currentThread().isInterrupted())
                        throw new InterruptedException();
                    if (data.size() + n > LIMIT)
                        throw new IOException("Image too large");
                    data.write(chunk, 0, n);
                }
                byte[] bytes = data.toByteArray();
                if (op.equals("imageBase64"))
                    return Base64.encodeToString(bytes, Base64.NO_WRAP);
                if (Thread.currentThread().isInterrupted())
                    throw new InterruptedException();
                cache.put(url, bytes);
                return true;
            }
        } finally {
            if (connection != null)
                connection.disconnect();
        }
    }
}
