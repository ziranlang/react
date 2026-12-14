package com.ziran.modules;

import android.content.Context;
import android.content.res.Resources;
import android.os.Build;
import android.util.DisplayMetrics;
import android.view.WindowManager;
import org.json.JSONException;
import org.json.JSONObject;

/** The Activity viewport is reported separately by the ZX view runner. */
public final class ReactPlatform {
    private final Context context;
    public ReactPlatform(Context context) {
        this.context = context;
    }
    public String call(String request) {
        if (!"metrics".equals(request))
            return null;
        Resources resources = context.getResources();
        DisplayMetrics screen = new DisplayMetrics();
        WindowManager windows =
            (WindowManager) context.getSystemService(Context.WINDOW_SERVICE);
        windows.getDefaultDisplay().getRealMetrics(screen);
        try {
            return new JSONObject()
                .put("os", "android")
                .put("version", Build.VERSION.SDK_INT)
                .put("width", screen.widthPixels / screen.density)
                .put("height", screen.heightPixels / screen.density)
                .put("scale", screen.density)
                .put("fontScale", resources.getConfiguration().fontScale)
                .toString();
        } catch (JSONException error) {
            return null;
        }
    }
    public void close() {
    }
}
