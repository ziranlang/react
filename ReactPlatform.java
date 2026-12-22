package com.ziran.modules;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Application;
import android.app.Fragment;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.content.res.ColorStateList;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.graphics.Rect;
import android.graphics.drawable.ColorDrawable;
import android.graphics.drawable.RippleDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Trace;
import android.os.Vibrator;
import android.provider.Settings;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewTreeObserver;
import android.view.WindowManager;
import android.view.accessibility.AccessibilityManager;
import android.view.inputmethod.InputMethodManager;
import android.widget.FrameLayout;
import android.widget.TextView;
import android.widget.Toast;
import java.util.HashMap;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

/** Android operations for the C99 React Native entry. Never wait on the UI thread. */
public final class ReactPlatform {
    private final Context context;
    private ReactNetworking networking;
    private ReactImages images;
    private ReactImages images() {
        if (images == null)
            images = new ReactImages(context.getContentResolver());
        return images;
    }
    private final HashMap<String, RippleDrawable> ripples = new HashMap<>();
    private final AtomicReference<Activity> window;
    private final AtomicInteger next = new AtomicInteger();
    private final ConcurrentHashMap<Integer, JSONObject> replies =
        new ConcurrentHashMap<>();
    private volatile boolean closed;
    private volatile String appState = "active";
    private final Application application;
    private final SharedPreferences direction;
    private final JSONArray events = new JSONArray();
    private boolean listening;
    private synchronized void emit(String name, Object value) {
        if (!listening)
            return;
        if (events.length() == 64)
            events.remove(0);
        events.put(reply(name, value));
    }
    private synchronized JSONArray drainEvents() {
        JSONArray changes = new JSONArray();
        while (events.length() > 0)
            changes.put(events.remove(0));
        return changes;
    }
    private final ViewTreeObserver.OnWindowFocusChangeListener focus =
        focused -> emit(focused ? "focus" : "blur", null);
    private final Application.ActivityLifecycleCallbacks lifecycle =
        new Application.ActivityLifecycleCallbacks() {
            private void change(Activity a, String state) {
                if (window.get() == a && !state.equals(appState)) {
                    appState = state;
                    emit("change", state);
                }
            }
            public void onActivityResumed(Activity a) {
                change(a, "active");
            }
            public void onActivityPaused(Activity a) {
                change(a, "background");
            }
            public void onActivityCreated(Activity a, Bundle data) {
            }
            public void onActivityStarted(Activity a) {
            }
            public void onActivityStopped(Activity a) {
            }
            public void onActivityDestroyed(Activity a) {
            }
            public void onActivitySaveInstanceState(Activity a, Bundle data) {
            }
        };
    private synchronized void listen(boolean enabled) {
        if (listening == enabled)
            return;
        listening = enabled;
        if (!enabled)
            drainEvents();
        Activity a = window.get();
        if (a != null)
            a.runOnUiThread(() -> {
                ViewTreeObserver tree =
                    a.getWindow().getDecorView().getViewTreeObserver();
                if (enabled && !closed)
                    tree.addOnWindowFocusChangeListener(focus);
                else
                    tree.removeOnWindowFocusChangeListener(focus);
            });
    }
    public ReactPlatform(Context context, AtomicReference<Activity> window) {
        this.context = context;
        this.window = window;
        application = (Application) context.getApplicationContext();
        application.registerActivityLifecycleCallbacks(lifecycle);
        direction =
            context.getSharedPreferences("react-direction", Context.MODE_PRIVATE);
    }
    private boolean debuggable() {
        return (context.getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE)
            != 0;
    }
    private TextView logBanner;
    private void updateLog(Activity current, String text, boolean error) {
        if (logBanner != null && logBanner.getParent() instanceof ViewGroup) {
            ((ViewGroup) logBanner.getParent()).removeView(logBanner);
        }
        logBanner = null;
        if (text == null || closed || !debuggable())
            return;
        TextView banner = new TextView(current);
        int inset = Math.round(14 * current.getResources().getDisplayMetrics().density);
        banner.setPadding(inset, inset, inset, inset);
        banner.setTextColor(0xffffffff);
        banner.setBackgroundColor(error ? 0xffa61d33 : 0xff714600);
        banner.setText(text);
        banner.setMaxLines(2);
        banner.setOnClickListener(v
            -> new AlertDialog.Builder(current)
                .setTitle(error ? "Error" : "Warning")
                .setMessage(text)
                .setPositiveButton(android.R.string.ok, null)
                .show());
        current.addContentView(banner,
            new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM));
        logBanner = banner;
    }
    private void developerMenu(Activity a, int id, JSONArray args)
        throws JSONException {
        if (!debuggable())
            throw new IllegalStateException("Developer menu unavailable");
        String[] titles = new String[args.length() + 1];
        titles[0] = "Reload";
        for (int i = 0; i < args.length(); i++)
            titles[i + 1] = args.getString(i);
        new AlertDialog.Builder(a)
            .setTitle("Developer menu")
            .setItems(titles, (dialog, index) -> complete(id, index))
            .setOnCancelListener(dialog -> complete(id, -1))
            .show();
    }
    private boolean profiling;
    private TextView loading;
    private void loadingMessage(Activity a, String text, int color, int background) {
        if (loading != null && loading.getParent() instanceof ViewGroup)
            ((ViewGroup) loading.getParent()).removeView(loading);
        loading = null;
        if (closed || text == null || !debuggable())
            return;
        loading = new TextView(a);
        loading.setText(text);
        loading.setTextColor(color);
        loading.setBackgroundColor(background);
        loading.setGravity(Gravity.CENTER);
        int inset = Math.round(10 * context.getResources().getDisplayMetrics().density);
        loading.setPadding(inset, inset, inset, inset);
        a.addContentView(loading,
            new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.TOP));
    }

    private void nativeAlert(Activity a, int id, JSONObject config)
        throws JSONException {
        AlertDialog.Builder dialog =
            new AlertDialog.Builder(a)
                .setCancelable(config.optBoolean("cancelable", true))
                .setOnCancelListener(d -> complete(id, null));
        if (!config.isNull("title"))
            dialog.setTitle(config.getString("title"));
        if (!config.isNull("message"))
            dialog.setMessage(config.getString("message"));
        if (!config.isNull("buttonPositive"))
            dialog.setPositiveButton(
                config.getString("buttonPositive"), (d, key) -> complete(id, key));
        if (!config.isNull("buttonNegative"))
            dialog.setNegativeButton(
                config.getString("buttonNegative"), (d, key) -> complete(id, key));
        if (!config.isNull("buttonNeutral"))
            dialog.setNeutralButton(
                config.getString("buttonNeutral"), (d, key) -> complete(id, key));
        JSONArray items = config.optJSONArray("items");
        if (items != null) {
            String[] labels = new String[items.length()];
            for (int i = 0; i < labels.length; i++)
                labels[i] = items.getString(i);
            dialog.setItems(labels, (d, key) -> complete(id, key));
        }
        dialog.show();
    }

    private JSONObject metrics() throws JSONException {
        Resources resources = context.getResources();
        DisplayMetrics screen = new DisplayMetrics();
        WindowManager windows =
            (WindowManager) context.getSystemService(Context.WINDOW_SERVICE);
        windows.getDefaultDisplay().getRealMetrics(screen);
        DisplayMetrics app = resources.getDisplayMetrics();
        Activity current = window.get();
        View content =
            current == null ? null : current.findViewById(android.R.id.content);
        int width = app.widthPixels, height = app.heightPixels;
        if (content != null && content.getWidth() > 0 && content.getHeight() > 0) {
            Rect area = appArea(content);
            width = area.width();
            height = area.height();
        }
        return new JSONObject()
            .put("os", "android")
            .put("window",
                reply("width", width / app.density).put("height", height / app.density))
            .put("debuggable", debuggable())
            .put("version", Build.VERSION.SDK_INT)
            .put("width", screen.widthPixels / screen.density)
            .put("height", screen.heightPixels / screen.density)
            .put("scale", screen.density)
            .put("fontScale", resources.getConfiguration().fontScale);
    }
    // The part of the window the app draws in. The activity can already keep it
    // clear of the system bars with padding.
    private static Rect appArea(View content) {
        int[] at = new int[2];
        content.getLocationInWindow(at);
        Rect area = new Rect(
            at[0], at[1], at[0] + content.getWidth(), at[1] + content.getHeight());
        View host = ((ViewGroup) content).getChildAt(0);
        if (host != null) {
            area.left += host.getPaddingLeft();
            area.top += host.getPaddingTop();
            area.right -= host.getPaddingRight();
            area.bottom -= host.getPaddingBottom();
        }
        return area;
    }
    private Activity activity() {
        Activity a = window.get();
        if (a == null || a.isFinishing() || a.isDestroyed())
            throw new IllegalStateException("No active Android window");
        return a;
    }
    private static JSONObject reply(String key, Object value) {
        try {
            return new JSONObject().put(key, value == null ? JSONObject.NULL : value);
        } catch (JSONException error) {
            throw new IllegalArgumentException(error);
        }
    }
    private void complete(int id, Object result) {
        if (!closed)
            replies.put(id, reply("value", result));
    }
    private boolean granted(String permission) {
        return context.checkCallingOrSelfPermission(permission)
            == PackageManager.PERMISSION_GRANTED;
    }
    // A fragment routes each result to the originating request without taking
    // over the Activity's request codes or another module's callback.
    public static final class PermissionRequest extends Fragment {
        private ReactPlatform owner;
        private int id;
        private String[] names;
        private boolean single;
        @Override
        public void onRequestPermissionsResult(
            int code, String[] permissions, int[] grants) {
            if (owner == null)
                return;
            JSONObject result = new JSONObject();
            try {
                for (String name : names) {
                    String status = "denied";
                    if (owner.granted(name))
                        status = "granted";
                    else if (grants.length != 0
                        && !shouldShowRequestPermissionRationale(name))
                        status = "never_ask_again";
                    result.put(name, status);
                }
                owner.complete(id, single ? result.get(names[0]) : result);
            } catch (JSONException error) {
                owner.replies.put(id, reply("error", error.toString()));
            }
            owner = null;
            getFragmentManager()
                .beginTransaction()
                .remove(this)
                .commitAllowingStateLoss();
        }
        @Override
        public void onDestroy() {
            if (owner != null && !owner.closed)
                owner.replies.put(id, reply("error", "Permission window closed"));
            owner = null;
            super.onDestroy();
        }
    }
    private void permissions(Activity a, int id, boolean single, JSONArray args)
        throws JSONException {
        JSONArray requested =
            single ? new JSONArray().put(args.getString(0)) : args.getJSONArray(0);
        String[] names = new String[requested.length()];
        JSONObject result = new JSONObject();
        boolean ask = false;
        for (int i = 0; i < names.length; i++) {
            names[i] = requested.getString(i);
            boolean ok = granted(names[i]);
            result.put(names[i], ok ? "granted" : "denied");
            ask |= !ok;
        }
        if (!ask || Build.VERSION.SDK_INT < 23) {
            complete(id, single ? result.get(names[0]) : result);
            return;
        }
        PermissionRequest f = new PermissionRequest();
        f.owner = this;
        f.id = id;
        f.names = names;
        f.single = single;
        a.getFragmentManager()
            .beginTransaction()
            .add(f, "react-permission-" + id)
            .commit();
        a.getFragmentManager().executePendingTransactions();
        JSONObject why = args.optJSONObject(1);
        if (single && why != null && a.shouldShowRequestPermissionRationale(names[0])) {
            AlertDialog.Builder dialog = new AlertDialog.Builder(a)
                                             .setTitle(why.getString("title"))
                                             .setMessage(why.getString("message"))
                                             .setCancelable(false);
            for (int i = 0; i < 3; i++) {
                String key = new String[] {
                    "buttonPositive", "buttonNegative", "buttonNeutral"}[i];
                if (!why.has(key))
                    continue;
                android.content.DialogInterface.OnClickListener listener =
                    (d, which) -> f.requestPermissions(names, 1);
                if (i == 0)
                    dialog.setPositiveButton(why.getString(key), listener);
                if (i == 1)
                    dialog.setNegativeButton(why.getString(key), listener);
                if (i == 2)
                    dialog.setNeutralButton(why.getString(key), listener);
            }
            dialog.show();
        } else
            f.requestPermissions(names, 1);
    }
    private void alert(Activity a, int id, JSONArray args) throws JSONException {
        AlertDialog.Builder dialog = new AlertDialog.Builder(a)
                                         .setTitle(args.optString(0, ""))
                                         .setMessage(args.optString(1, ""))
                                         .setCancelable(args.optBoolean(3))
                                         .setOnCancelListener(d -> complete(id, -1));
        JSONArray labels = args.getJSONArray(2);
        int n = Math.min(3, labels.length());
        if (n == 0)
            dialog.setPositiveButton(
                android.R.string.ok, (d, which) -> complete(id, 0));
        if (n >= 1)
            dialog.setPositiveButton(
                labels.getString(n - 1), (d, which) -> complete(id, n - 1));
        if (n >= 2)
            dialog.setNegativeButton(
                labels.getString(n - 2), (d, which) -> complete(id, n - 2));
        if (n == 3)
            dialog.setNeutralButton(labels.getString(0), (d, which) -> complete(id, 0));
        dialog.show();
    }
    private Object keyboard(Activity a) throws JSONException {
        View decor = a.getWindow().getDecorView();
        Rect frame = new Rect();
        decor.getWindowVisibleDisplayFrame(frame);
        float density = a.getResources().getDisplayMetrics().density;
        int height = decor.getHeight() - frame.bottom;
        if (Build.VERSION.SDK_INT >= 30 && decor.getRootWindowInsets() != null) {
            height = decor.getRootWindowInsets()
                         .getInsets(android.view.WindowInsets.Type.ime())
                         .bottom;
        } else if (height < 60 * density)
            height = 0;
        if (height <= 0)
            return null;
        return new JSONObject()
            .put("screenX", 0)
            .put("screenY", (decor.getHeight() - height) / density)
            .put("width", decor.getWidth() / density)
            .put("height", height / density);
    }
    private static Intent url(String text) {
        Uri uri = Uri.parse(text).normalizeScheme();
        if (uri.getScheme() == null)
            throw new IllegalArgumentException("Expected an absolute URL");
        return new Intent(Intent.ACTION_VIEW, uri);
    }
    private String uiMode() {
        switch (context.getResources().getConfiguration().uiMode
            & Configuration.UI_MODE_TYPE_MASK) {
            case Configuration.UI_MODE_TYPE_CAR:
                return "car";
            case Configuration.UI_MODE_TYPE_TELEVISION:
                return "tv";
            case Configuration.UI_MODE_TYPE_WATCH:
                return "watch";
            case Configuration.UI_MODE_TYPE_DESK:
                return "desk";
            case Configuration.UI_MODE_TYPE_VR_HEADSET:
                return "vrheadset";
            default:
                return "normal";
        }
    }
    private JSONObject networkState() throws JSONException {
        android.net.ConnectivityManager manager =
            (android.net.ConnectivityManager) context.getSystemService(
                Context.CONNECTIVITY_SERVICE);
        android.net.NetworkInfo info = manager.getActiveNetworkInfo();
        boolean online = info != null && info.isConnected();
        String type = "none";
        Object reachable = false;
        if (online) {
            switch (info.getType()) {
                case android.net.ConnectivityManager.TYPE_WIFI:
                    type = "wifi";
                    break;
                case android.net.ConnectivityManager.TYPE_MOBILE:
                    type = "cellular";
                    break;
                case android.net.ConnectivityManager.TYPE_ETHERNET:
                    type = "ethernet";
                    break;
                case android.net.ConnectivityManager.TYPE_BLUETOOTH:
                    type = "bluetooth";
                    break;
                case android.net.ConnectivityManager.TYPE_VPN:
                    type = "vpn";
                    break;
                default:
                    type = "other";
            }
            reachable = JSONObject.NULL;
            if (Build.VERSION.SDK_INT >= 23) {
                android.net.NetworkCapabilities caps =
                    manager.getNetworkCapabilities(manager.getActiveNetwork());
                if (caps != null)
                    reachable = caps.hasCapability(
                        android.net.NetworkCapabilities.NET_CAPABILITY_VALIDATED);
            }
        }
        return reply("type", type)
            .put("isConnected", online)
            .put("isInternetReachable", reachable)
            .put("details",
                online
                    ? reply("isConnectionExpensive", manager.isActiveNetworkMetered())
                    : JSONObject.NULL);
    }
    private Object storage(String op, JSONArray args) throws JSONException {
        SharedPreferences store =
            context.getSharedPreferences("react.async-storage", Context.MODE_PRIVATE);
        if (op.equals("storageKeys"))
            return new JSONArray(store.getAll().keySet());
        if (op.equals("storageRead")) {
            JSONArray result = new JSONArray();
            for (int i = 0; i < args.length(); i++) {
                String key = args.getString(i);
                result.put(new JSONArray().put(key).put(store.getString(key, null)));
            }
            return result;
        }
        SharedPreferences.Editor editor = store.edit();
        if (op.equals("storageClear"))
            editor.clear();
        else
            for (int i = 0; i < args.length(); i++) {
                JSONArray item = args.getJSONArray(i);
                if (item.isNull(1))
                    editor.remove(item.getString(0));
                else
                    editor.putString(item.getString(0), item.getString(1));
            }
        editor.apply();
        return null;
    }
    private Object invoke(String op, JSONArray args) throws JSONException {
        switch (op) {
            case "networkState":
                return networkState();
            case "storageKeys":
            case "storageRead":
            case "storageWrite":
            case "storageClear":
                return storage(op, args);
            case "platformConstants":
                return new JSONObject()
                    .put("Version", Build.VERSION.SDK_INT)
                    .put("Release", Build.VERSION.RELEASE)
                    .put("Serial", Build.UNKNOWN)
                    .put("Fingerprint", Build.FINGERPRINT)
                    .put("Model", Build.MODEL)
                    .put("Brand", Build.BRAND)
                    .put("Manufacturer", Build.MANUFACTURER)
                    .put("uiMode", uiMode());
            case "androidID":
                return Settings.Secure.getString(
                    context.getContentResolver(), Settings.Secure.ANDROID_ID);
            case "barColor":
                return String.format(java.util.Locale.ROOT, "#%08X",
                    activity().getWindow().getStatusBarColor());
            case "sourceCode":
                return reply("scriptURL",
                    Uri.fromFile(
                           new java.io.File(context.getApplicationInfo().sourceDir))
                        .toString());
            case "touchSound": {
                Activity a = activity();
                a.runOnUiThread(()
                                    -> a.getWindow().getDecorView().playSoundEffect(
                                        android.view.SoundEffectConstants.CLICK));
                return null;
            }
            case "rationale":
                return Build.VERSION.SDK_INT >= 23
                    && activity().shouldShowRequestPermissionRationale(
                        args.getString(0));
            case "loading":
            case "loadingHide": {
                Activity a = activity();
                String message = op.equals("loading") ? args.getString(0) : null;
                a.runOnUiThread(
                    ()
                        -> loadingMessage(a, message, args.optInt(1, 0xffffffff),
                            args.optInt(2, 0xff323232)));
                return null;
            }
            case "profiling":
                if (!debuggable())
                    throw new IllegalStateException("Profiling requires a debug build");
                if (profiling != args.getBoolean(0)) {
                    if (profiling)
                        android.os.Debug.stopMethodTracing();
                    else
                        android.os.Debug.startMethodTracingSampling(
                            new java.io.File(context.getCacheDir(), "zx-profile.trace")
                                .getAbsolutePath(),
                            4194304, 1000);
                    profiling = !profiling;
                }
                return null;
            case "reportException":
                android.util.Log.e("ZXReact",
                    args.optString(0) + ": " + args.optString(1) + " "
                        + args.optString(2, ""));
                return null;
            case "devGet":
            case "devSet": {
                SharedPreferences prefs = context.getSharedPreferences(
                    "react-devtools", Context.MODE_PRIVATE);
                String key = args.getString(0);
                if (op.equals("devSet")) {
                    prefs.edit()
                        .putString(key, new JSONArray().put(args.get(1)).toString())
                        .apply();
                    return null;
                }
                String stored = prefs.getString(key, null);
                return stored == null ? null : new JSONArray(stored).get(0);
            }
            case "isGrayscaleEnabled":
                return Settings.Secure.getInt(context.getContentResolver(),
                           "accessibility_display_daltonizer_enabled", 0)
                    == 1
                    && Settings.Secure.getInt(context.getContentResolver(),
                           "accessibility_display_daltonizer", -1)
                    == 0;
            case "isInvertColorsEnabled":
                return Settings.Secure.getInt(context.getContentResolver(),
                           "accessibility_display_inversion_enabled", 0)
                    == 1;
            case "isHighTextContrastEnabled":
                return Settings.Secure.getInt(context.getContentResolver(),
                           "high_text_contrast_enabled", 0)
                    == 1;
            case "setColorScheme": {
                if (Build.VERSION.SDK_INT < 31)
                    throw new UnsupportedOperationException(
                        "Application night mode requires Android 12");
                String scheme = args.optString(0, "");
                android.app.UiModeManager ui =
                    (android.app.UiModeManager) context.getSystemService(
                        Context.UI_MODE_SERVICE);
                ui.setApplicationNightMode(scheme.equals("dark")
                        ? android.app.UiModeManager.MODE_NIGHT_YES
                        : scheme.equals("light")
                        ? android.app.UiModeManager.MODE_NIGHT_NO
                        : android.app.UiModeManager.MODE_NIGHT_AUTO);
                return null;
            }
            case "platformColor": {
                Activity a = activity();
                Resources resources = a.getResources();
                for (int i = 0; i < args.length(); i++) {
                    String name = args.getString(i);
                    boolean attr = name.startsWith("?");
                    if (attr || name.startsWith("@"))
                        name = name.substring(1);
                    int id = resources.getIdentifier(
                        name, attr ? "attr" : "color", a.getPackageName());
                    if (id == 0)
                        continue;
                    if (attr) {
                        android.util.TypedValue resolved =
                            new android.util.TypedValue();
                        if (!a.getTheme().resolveAttribute(id, resolved, true))
                            continue;
                        if (resolved.type
                                >= android.util.TypedValue.TYPE_FIRST_COLOR_INT
                            && resolved.type
                                <= android.util.TypedValue.TYPE_LAST_COLOR_INT)
                            return resolved.data;
                        id = resolved.resourceId;
                    }
                    if (id != 0 && "color".equals(resources.getResourceTypeName(id)))
                        return Build.VERSION.SDK_INT >= 23 ? a.getColor(id)
                                                           : resources.getColor(id);
                }
                throw new IllegalArgumentException("Unknown platform color");
            }
            case "logBox": {
                Activity current = activity();
                String text = args.isNull(0) ? null : args.getString(0);
                current.runOnUiThread(
                    () -> updateLog(current, text, args.optBoolean(1)));
                return null;
            }
            case "decodeText":
                return new String(android.util.Base64.decode(
                                      args.getString(0), android.util.Base64.DEFAULT),
                    java.nio.charset.Charset.forName(args.getString(1)));
            case "imageCache":
                return images().query(args.getJSONArray(0));
            case "imageAbort":
                images().abort(args.getInt(0));
                return null;
            case "imageClear":
                images().clear();
                return null;
            case "networkStart":
                if (networking == null)
                    networking = new ReactNetworking(context.getContentResolver());
                return networking.start(args);
            case "networkPoll":
                return networking == null ? null : networking.poll(args.getInt(0));
            case "networkAbort":
                if (networking != null)
                    networking.abort(args.getInt(0));
                return null;
            case "networkClear":
                return networking != null && networking.clearCookies();
            case "reload": {
                if (!debuggable())
                    throw new IllegalStateException("Developer reload unavailable");
                Activity current = activity();
                current.getWindow().getDecorView().post(current::recreate);
                return null;
            }
            case "startRipple":
            case "releaseRipple": {
                Activity current = activity();
                View content = current.findViewById(android.R.id.content);
                String id = args.getString(0);
                JSONObject box = args.optJSONObject(1);
                float scale = current.getResources().getDisplayMetrics().density;
                boolean start = op.equals("startRipple");
                current.runOnUiThread(() -> {
                    RippleDrawable old = ripples.remove(id);
                    if (old != null) {
                        old.setState(new int[0]);
                        content.postDelayed(
                            () -> content.getOverlay().remove(old), 450);
                    }
                    if (!start || closed || box == null)
                        return;
                    int x = Math.round((float) box.optDouble("x") * scale),
                        y = Math.round((float) box.optDouble("y") * scale);
                    int width = Math.round((float) box.optDouble("width") * scale),
                        height = Math.round((float) box.optDouble("height") * scale);
                    android.util.TypedValue highlight = new android.util.TypedValue();
                    current.getTheme().resolveAttribute(
                        android.R.attr.colorControlHighlight, highlight, true);
                    int color = args.optInt(4, highlight.data);
                    RippleDrawable ripple =
                        new RippleDrawable(ColorStateList.valueOf(color), null,
                            args.optBoolean(5) ? null : new ColorDrawable(0xffffffff));
                    ripple.setBounds(x, y, x + width, y + height);
                    if (Build.VERSION.SDK_INT >= 23 && !args.isNull(6))
                        ripple.setRadius(Math.round((float) args.optDouble(6) * scale));
                    content.getOverlay().add(ripple);
                    ripple.setHotspot((float) args.optDouble(2) * scale,
                        (float) args.optDouble(3) * scale);
                    ripple.setState(new int[] {
                        android.R.attr.state_enabled, android.R.attr.state_pressed});
                    ripples.put(id, ripple);
                });
                return null;
            }
            case "traceEnabled":
                return Build.VERSION.SDK_INT >= 29 && Trace.isEnabled();
            case "beginEvent":
                Trace.beginSection(args.getString(0));
                return null;
            case "endEvent":
                Trace.endSection();
                return null;
            case "beginAsyncEvent":
            case "endAsyncEvent":
            case "counterEvent": {
                if (Build.VERSION.SDK_INT < 29)
                    throw new IllegalStateException(
                        "Asynchronous tracing needs Android 10");
                String label = args.getString(0);
                if (op.equals("counterEvent"))
                    Trace.setCounter(label, args.getLong(1));
                else if (op.equals("beginAsyncEvent"))
                    Trace.beginAsyncSection(label, args.getInt(1));
                else
                    Trace.endAsyncSection(label, args.getInt(1));
                return null;
            }
            case "barHeight": {
                Resources r = context.getResources();
                int id = r.getIdentifier("status_bar_height", "dimen", "android");
                return id == 0
                    ? null
                    : r.getDimensionPixelSize(id) / r.getDisplayMetrics().density;
            }
            case "statusBar": {
                Activity current = activity();
                JSONObject props = args.getJSONObject(0);
                boolean hidden = props.optBoolean("hidden");
                String style = props.optString("barStyle", "default");
                current.runOnUiThread(() -> {
                    android.view.Window bar = current.getWindow();
                    boolean dark = style.equals("dark-content")
                        || (style.equals("default")
                            && (current.getResources().getConfiguration().uiMode
                                   & Configuration.UI_MODE_NIGHT_MASK)
                                != Configuration.UI_MODE_NIGHT_YES);
                    if (Build.VERSION.SDK_INT >= 30
                        && bar.getInsetsController() != null) {
                        android.view.WindowInsetsController controller =
                            bar.getInsetsController();
                        int light = android.view.WindowInsetsController
                                        .APPEARANCE_LIGHT_STATUS_BARS;
                        controller.setSystemBarsAppearance(dark ? light : 0, light);
                        if (hidden)
                            controller.hide(
                                android.view.WindowInsets.Type.statusBars());
                        else
                            controller.show(
                                android.view.WindowInsets.Type.statusBars());
                    } else {
                        if (hidden)
                            bar.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
                        else
                            bar.clearFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
                        if (Build.VERSION.SDK_INT >= 23) {
                            View decor = bar.getDecorView();
                            int flags = decor.getSystemUiVisibility();
                            decor.setSystemUiVisibility(dark
                                    ? flags | View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR
                                    : flags & ~View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);
                        }
                    }
                });
                return null;
            }
            case "exitApp": {
                Activity current = activity();
                current.runOnUiThread(current::finish);
                return null;
            }
            case "safeArea": {
                Activity current = window.get();
                if (current == null)
                    return new JSONObject();
                View content = current.findViewById(android.R.id.content);
                View root = current.getWindow().getDecorView();
                android.view.WindowInsets insets =
                    Build.VERSION.SDK_INT >= 23 ? root.getRootWindowInsets() : null;
                if (insets == null || content == null)
                    return new JSONObject();
                // Only the part of a bar that covers the app counts.
                Rect area = appArea(content);
                float density = current.getResources().getDisplayMetrics().density;
                return new JSONObject()
                    .put("paddingTop",
                        Math.max(0, insets.getStableInsetTop() - area.top) / density)
                    .put("paddingLeft",
                        Math.max(0, insets.getStableInsetLeft() - area.left) / density)
                    .put("paddingBottom",
                        Math.max(0,
                            insets.getStableInsetBottom() + area.bottom
                                - root.getHeight())
                            / density)
                    .put("paddingRight",
                        Math.max(0,
                            insets.getStableInsetRight() + area.right
                                - root.getWidth())
                            / density);
            }
            case "currentState":
                return appState;
            case "stateEvents":
                return drainEvents();
            case "listenState":
                listen(args.getBoolean(0));
                return null;
            case "forceRTL":
            case "allowRTL":
            case "swapLeftAndRightInRTL":
                direction.edit().putBoolean(op, args.getBoolean(0)).apply();
                return null;
            case "localeIdentifier":
                return context.getResources().getConfiguration().locale.toString();
            case "isRTL":
                return direction.getBoolean("allowRTL", true)
                    && (direction.getBoolean("forceRTL", false)
                        || context.getResources()
                                .getConfiguration()
                                .getLayoutDirection()
                            == View.LAYOUT_DIRECTION_RTL);
            case "doLeftAndRightSwapInRTL":
                return direction.getBoolean("swapLeftAndRightInRTL", true);
            case "check":
                return granted(args.getString(0));
            case "getColorScheme":
                int mode = context.getResources().getConfiguration().uiMode
                    & Configuration.UI_MODE_NIGHT_MASK;
                return mode == Configuration.UI_MODE_NIGHT_YES ? "dark" : "light";
            case "getInitialURL":
                Intent initial = activity().getIntent();
                return Intent.ACTION_VIEW.equals(initial.getAction())
                        || android.nfc.NfcAdapter.ACTION_NDEF_DISCOVERED.equals(
                            initial.getAction())
                    ? initial.getDataString()
                    : null;
            case "canOpenURL":
                return url(args.getString(0))
                           .resolveActivity(context.getPackageManager())
                    != null;
            case "openURL":
                activity().startActivity(url(args.getString(0)));
                return true;
            case "openSettings":
                activity().startActivity(
                    new Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS,
                        Uri.parse("package:" + context.getPackageName())));
                return true;
            case "sendIntent":
                Intent intent = new Intent(args.getString(0));
                JSONArray extras = args.optJSONArray(1);
                for (int i = 0; extras != null && i < extras.length(); i++) {
                    JSONObject extra = extras.getJSONObject(i);
                    String key = extra.getString("key");
                    Object value = extra.get("value");
                    if (value instanceof Boolean)
                        intent.putExtra(key, (boolean) value);
                    else if (value instanceof Number)
                        intent.putExtra(key, ((Number) value).doubleValue());
                    else
                        intent.putExtra(key, extra.getString("value"));
                }
                activity().startActivity(intent);
                return true;
            case "share":
                JSONObject content = args.getJSONObject(0),
                           options = args.optJSONObject(1);
                Intent send = new Intent(Intent.ACTION_SEND).setType("text/plain");
                if (content.has("title"))
                    send.putExtra(Intent.EXTRA_SUBJECT, content.getString("title"));
                send.putExtra(Intent.EXTRA_TEXT,
                    content.has("message") ? content.getString("message")
                                           : content.getString("url"));
                activity().startActivity(Intent.createChooser(send,
                    options == null ? null : options.optString("dialogTitle", null)));
                return reply("action", "sharedAction");
            case "setString":
            case "getString":
                ClipboardManager clipboard =
                    (ClipboardManager) context.getSystemService(
                        Context.CLIPBOARD_SERVICE);
                if (op.equals("setString")) {
                    clipboard.setPrimaryClip(
                        ClipData.newPlainText(null, args.getString(0)));
                    return null;
                }
                ClipData data = clipboard.getPrimaryClip();
                return data == null || data.getItemCount() == 0
                    ? ""
                    : data.getItemAt(0).coerceToText(context).toString();
            case "vibrate":
            case "cancel":
                Vibrator motor =
                    (Vibrator) context.getSystemService(Context.VIBRATOR_SERVICE);
                if (op.equals("cancel"))
                    motor.cancel();
                else if (args.optJSONArray(0) != null) {
                    JSONArray pattern = args.getJSONArray(0);
                    long[] times = new long[pattern.length()];
                    for (int i = 0; i < times.length; i++)
                        times[i] = pattern.getLong(i);
                    motor.vibrate(times,
                        args.opt(1) instanceof Number ? args.getInt(1)
                            : args.optBoolean(1)      ? 0
                                                      : -1);
                } else
                    motor.vibrate(args.optLong(0, 400));
                return null;
            case "show":
            case "showWithGravity":
            case "showWithGravityAndOffset":
                String text = args.getString(0);
                int duration = args.getInt(1), gravity = args.optInt(2),
                    x = args.optInt(3), y = args.optInt(4);
                activity().runOnUiThread(() -> {
                    Toast toast = Toast.makeText(context, text, duration);
                    if (gravity != 0)
                        toast.setGravity(gravity, x, y);
                    toast.show();
                });
                return null;
            case "isTouchExplorationEnabled":
            case "isScreenReaderEnabled":
            case "isAccessibilityServiceEnabled":
            case "getRecommendedTimeoutMillis":
                AccessibilityManager access =
                    (AccessibilityManager) context.getSystemService(
                        Context.ACCESSIBILITY_SERVICE);
                if (op.equals("isScreenReaderEnabled")
                    || op.equals("isTouchExplorationEnabled"))
                    return access.isTouchExplorationEnabled();
                if (op.equals("isAccessibilityServiceEnabled"))
                    return access.isEnabled();
                int timeout = args.getInt(0);
                return Build.VERSION.SDK_INT >= 29
                    ? access.getRecommendedTimeoutMillis(
                          timeout, AccessibilityManager.FLAG_CONTENT_CONTROLS)
                    : timeout;
            case "isReduceMotionEnabled":
                return Settings.Global.getFloat(context.getContentResolver(),
                           Settings.Global.TRANSITION_ANIMATION_SCALE, 1)
                    == 0;
            case "announceForAccessibility":
                String announcement = args.getString(0);
                Activity target = activity();
                target.runOnUiThread(
                    ()
                        -> target.getWindow().getDecorView().announceForAccessibility(
                            announcement));
                return null;
            case "dismiss":
                Activity a = activity();
                a.runOnUiThread(
                    ()
                        -> ((InputMethodManager) context.getSystemService(
                                Context.INPUT_METHOD_SERVICE))
                            .hideSoftInputFromWindow(
                                a.getWindow().getDecorView().getWindowToken(), 0));
                return null;
            case "keyboard":
                return keyboard(activity());
            default:
                throw new IllegalArgumentException(
                    "Unsupported React Native operation: " + op);
        }
    }
    public String call(String request) {
        try {
            if ("metrics".equals(request))
                return metrics().toString();
            JSONObject call = new JSONObject(request);
            String op = call.getString("op");
            JSONArray args = call.getJSONArray("args");
            if (op.equals("imageSize") || op.equals("imagePrefetch")
                || op.equals("imageBase64")) {
                int id = next.incrementAndGet();
                images().start(op, args, (value, error) -> {
                    if (!closed)
                        replies.put(id,
                            error == null ? reply("value", value)
                                          : reply("error", error.toString()));
                });
                return reply("pending", id).toString();
            }
            if (op.equals("poll")) {
                int id = args.getInt(0);
                JSONObject result = replies.remove(id);
                return (result == null ? reply("pending", id) : result).toString();
            }
            if (op.equals("request") || op.equals("requestMultiple")
                || op.equals("dialog") || op.equals("alert") || op.equals("devMenu")) {
                Activity a = activity();
                int id = next.incrementAndGet();
                a.runOnUiThread(() -> {
                    try {
                        if (op.equals("dialog"))
                            nativeAlert(a, id, args.getJSONObject(0));
                        else if (op.equals("alert"))
                            alert(a, id, args);
                        else if (op.equals("devMenu"))
                            developerMenu(a, id, args);
                        else
                            permissions(a, id, op.equals("request"), args);
                    } catch (Exception error) {
                        replies.put(id, reply("error", error.toString()));
                    }
                });
                return reply("pending", id).toString();
            }
            return reply("value", invoke(op, args)).toString();
        } catch (Exception error) {
            return reply("error", error.toString()).toString();
        }
    }
    public void close() {
        closed = true;
        if (images != null)
            images.close();
        if (profiling)
            android.os.Debug.stopMethodTracing();
        if (networking != null)
            networking.close();
        listen(false);
        application.unregisterActivityLifecycleCallbacks(lifecycle);
        Activity current = window.get();
        if (current != null)
            current.runOnUiThread(() -> {
                View content = current.findViewById(android.R.id.content);
                updateLog(current, null, false);
                loadingMessage(current, null, 0, 0);
                for (RippleDrawable ripple : ripples.values())
                    content.getOverlay().remove(ripple);
                ripples.clear();
            });
        replies.clear();
    }
}
