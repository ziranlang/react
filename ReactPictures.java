package com.ziran.modules;

import android.content.ContentResolver;
import android.content.res.AssetFileDescriptor;
import android.net.Uri;
import java.io.IOException;
import java.io.InputStream;
import java.net.HttpURLConnection;
import java.net.URL;
import java.util.Arrays;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;

/** Opens the addresses of pictures. The threads that read them are native. */
public final class ReactPictures {
    private static final class Source {
        HttpURLConnection connection;
        InputStream input;
        long total = -1;
    }
    private final ConcurrentHashMap<Integer, Source> sources =
        new ConcurrentHashMap<>();
    private final AtomicInteger next = new AtomicInteger();
    private final ContentResolver resolver;
    private volatile boolean stopped;
    ReactPictures(ContentResolver resolver) {
        this.resolver = resolver;
    }
    public int open(String address, String headers) throws IOException {
        Source source = new Source();
        int id = next.incrementAndGet();
        sources.put(id, source);
        try {
            if (address.startsWith("https://") || address.startsWith("http://"))
                connect(source, address, headers);
            else if (address.startsWith("file:") || address.startsWith("content:"))
                open(source, Uri.parse(address));
            else
                source.input = resolver.openInputStream(Uri.parse(address));
            if (source.input == null || stopped)
                throw new IOException("Image not found");
        } catch (IOException | RuntimeException error) {
            close(id);
            throw error;
        }
        return id;
    }
    /* Unlike openInputStream, this also tells how long it is. */
    private void open(Source source, Uri address) throws IOException {
        AssetFileDescriptor file = resolver.openAssetFileDescriptor(address, "r");
        if (file != null) {
            source.total = file.getLength();
            source.input = file.createInputStream();
        }
    }
    private static void connect(Source source, String address, String headers)
        throws IOException {
        for (int hops = 0; hops <= 10; hops++) {
            HttpURLConnection connection =
                (HttpURLConnection) new URL(address).openConnection();
            source.connection = connection;
            connection.setConnectTimeout(15000);
            connection.setReadTimeout(15000);
            connection.setInstanceFollowRedirects(false);
            for (String line : headers.split("\n")) {
                int split = line.indexOf(": ");
                if (split > 0)
                    connection.setRequestProperty(
                        line.substring(0, split), line.substring(split + 2));
            }
            int status = connection.getResponseCode();
            String moved = connection.getHeaderField("Location");
            /* Android itself doesn't go on from http to https. */
            if (status >= 300 && status < 400 && status != 304 && moved != null) {
                URL target = new URL(connection.getURL(), moved);
                if (!target.getHost().equals(connection.getURL().getHost()))
                    headers = "";
                address = target.toString();
                connection.disconnect();
                continue;
            }
            if (status < 200 || status >= 300)
                throw new IOException("Unexpected HTTP code " + status);
            source.input = connection.getInputStream();
            source.total = connection.getContentLength();
            return;
        }
        throw new IOException("Too many redirects");
    }
    public long total(int id) {
        Source source = sources.get(id);
        return source == null ? -1 : source.total;
    }
    /** The next bytes, or null at the end. */
    public byte[] next(int id) throws IOException {
        Source source = sources.get(id);
        if (source == null || stopped)
            throw new IOException("Image not found");
        byte[] part = new byte[32768];
        int length = source.input.read(part);
        return length < 0           ? null
            : length == part.length ? part
                                    : Arrays.copyOf(part, length);
    }
    public void close(int id) {
        Source source = sources.remove(id);
        if (source == null)
            return;
        try {
            if (source.input != null)
                source.input.close();
        } catch (IOException ignored) {
            /* It was read already. */
        }
        if (source.connection != null)
            source.connection.disconnect();
    }
    /** Ends every wait, so that the threads can end. */
    public void stop() {
        stopped = true;
        for (Source source : sources.values())
            if (source.connection != null)
                source.connection.disconnect();
    }
}
