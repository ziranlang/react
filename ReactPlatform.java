package com.ziran.modules;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.Fragment;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.content.pm.ApplicationInfo;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.graphics.Rect;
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
import android.view.WindowManager;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeProvider;
import android.view.inputmethod.InputMethodManager;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;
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
    private final ReactPictures pictures;
    public ReactPictures pictureReader() {
        return pictures;
    }
    private final AtomicReference<Activity> window;
    private final AtomicInteger next = new AtomicInteger();
    private final ConcurrentHashMap<Integer, JSONObject> replies =
        new ConcurrentHashMap<>();
    private volatile boolean closed;
    private final SharedPreferences direction;
    /** What the program started with. A new choice counts from the next start. */
    private Boolean rightToLeft;
    private boolean swapSides;
    private final ReactAppearance appearance;
    public ReactPlatform(Context context, AtomicReference<Activity> window) {
        this.context = context;
        this.window = window;
        pictures = new ReactPictures(context.getContentResolver());
        direction =
            context.getSharedPreferences("react-direction", Context.MODE_PRIVATE);
        appearance = new ReactAppearance(context, window);
    }
    private synchronized void readDirection() {
        if (rightToLeft != null)
            return;
        rightToLeft = direction.getBoolean("forceRTL", false)
            || direction.getBoolean("allowRTL", true)
                && context.getResources().getConfiguration().getLayoutDirection()
                    == View.LAYOUT_DIRECTION_RTL;
        swapSides = direction.getBoolean("swapLeftAndRightInRTL", true);
    }
    private boolean debuggable() {
        return (context.getApplicationInfo().flags & ApplicationInfo.FLAG_DEBUGGABLE)
            != 0;
    }
    /** Asks the scene inside VIEW to tell the screen reader of an event. */
    private static boolean tellReader(View view, Bundle event) {
        AccessibilityNodeProvider nodes = view.getAccessibilityNodeProvider();
        if (nodes != null
            && nodes.performAction(AccessibilityNodeProvider.HOST_VIEW_ID, 0, event))
            return true;
        if (view instanceof ViewGroup)
            for (int i = 0; i < ((ViewGroup) view).getChildCount(); i++)
                if (tellReader(((ViewGroup) view).getChildAt(i), event))
                    return true;
        return false;
    }
    private LinearLayout logBanners;
    /**
     * Shows the newest warning and the newest error at the lower end, and OPENED in
     * full.
     */
    private void updateLog(Activity current, JSONArray notices, JSONObject opened)
        throws JSONException {
        if (logBanners != null && logBanners.getParent() instanceof ViewGroup)
            ((ViewGroup) logBanners.getParent()).removeView(logBanners);
        logBanners = null;
        if (closed || !debuggable())
            return;
        if (opened != null)
            openLog(current, opened);
        if (notices.length() == 0)
            return;
        LinearLayout banners = new LinearLayout(current);
        banners.setOrientation(LinearLayout.VERTICAL);
        int inset = Math.round(14 * current.getResources().getDisplayMetrics().density);
        for (int i = 0; i < notices.length(); i++) {
            JSONObject notice = notices.getJSONObject(i);
            int total = notice.getInt("total");
            TextView banner = new TextView(current);
            banner.setPadding(inset, inset, inset, inset);
            banner.setTextColor(0xffffffff);
            banner.setBackgroundColor(
                notice.getString("level").equals("error") ? 0xffa61d33 : 0xff714600);
            banner.setText((total > 1 ? total + "  " : "!  ")
                + notice.getString("text").replace('\n', ' '));
            banner.setSingleLine(true);
            banner.setEllipsize(android.text.TextUtils.TruncateAt.END);
            banner.setOnClickListener(v -> openLog(current, notice));
            banners.addView(banner,
                new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                    ViewGroup.LayoutParams.WRAP_CONTENT));
        }
        current.addContentView(banners,
            new FrameLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT, Gravity.BOTTOM));
        logBanners = banners;
    }
    private static void openLog(Activity current, JSONObject log) {
        StringBuilder text = new StringBuilder(log.optString("text"));
        String[][] traces = {
            {"stack", "Call Stack:"}, {"componentStack", "Component Stack:"}};
        for (String[] trace : traces) {
            JSONArray lines = log.optJSONArray(trace[0]);
            if (lines == null || lines.length() == 0)
                continue;
            text.append("\n\n").append(trace[1]);
            for (int i = 0; i < lines.length(); i++)
                text.append('\n').append(lines.optString(i));
        }
        new AlertDialog.Builder(current)
            .setTitle(log.optString("title"))
            .setMessage(text)
            .setPositiveButton(android.R.string.ok, null)
            .show();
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
    // What the bars cover of the app, from the left on. The activity moves its contents
    // out of the way of the same insets, before or after somebody asks here, so their
    // place on the screen says nothing yet.
    private static int[] covered(android.view.WindowInsets insets) {
        return new int[] {
            Math.max(
                0, insets.getStableInsetLeft() - insets.getSystemWindowInsetLeft()),
            Math.max(0, insets.getStableInsetTop() - insets.getSystemWindowInsetTop()),
            Math.max(
                0, insets.getStableInsetRight() - insets.getSystemWindowInsetRight()),
            Math.max(0,
                insets.getStableInsetBottom() - insets.getSystemWindowInsetBottom())};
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
            case "setColorScheme":
                appearance.choose(args.optString(0, ""));
                return null;
            case "platformColor": {
                Activity a = activity();
                Resources resources = a.getResources();
                for (int i = 0; i < args.length(); i++) {
                    String name = args.getString(i);
                    boolean attr = name.startsWith("?");
                    if (!attr && !name.startsWith("@"))
                        continue;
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
                return null;
            }
            case "logBox": {
                Activity current = activity();
                current.runOnUiThread(() -> {
                    try {
                        updateLog(current, args.getJSONArray(0), args.optJSONObject(1));
                    } catch (JSONException error) {
                        android.util.Log.e("ReactPlatform", "log notices", error);
                    }
                });
                return null;
            }
            case "decodeText":
                return new String(android.util.Base64.decode(
                                      args.getString(0), android.util.Base64.DEFAULT),
                    java.nio.charset.Charset.forName(args.getString(1)));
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
                // The bar is black in every app, so its icons stay light.
                current.runOnUiThread(() -> {
                    android.view.Window bar = current.getWindow();
                    if (Build.VERSION.SDK_INT >= 30
                        && bar.getInsetsController() != null) {
                        int bars = android.view.WindowInsets.Type.statusBars();
                        if (hidden)
                            bar.getInsetsController().hide(bars);
                        else
                            bar.getInsetsController().show(bars);
                    } else if (hidden)
                        bar.addFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
                    else
                        bar.clearFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN);
                });
                return null;
            }
            case "drawable": {
                Resources r = context.getResources();
                String name = args.getString(0)
                                  .toLowerCase(java.util.Locale.ROOT)
                                  .replace("-", "_");
                int id = r.getIdentifier(name, "drawable", context.getPackageName());
                if (id == 0)
                    return null;
                android.graphics.drawable.Drawable picture = context.getDrawable(id);
                int width = picture.getIntrinsicWidth(),
                    height = picture.getIntrinsicHeight();
                if (width <= 0 || height <= 0)
                    return null;
                android.graphics.Bitmap bitmap = android.graphics.Bitmap.createBitmap(
                    width, height, android.graphics.Bitmap.Config.ARGB_8888);
                picture.setBounds(0, 0, width, height);
                picture.draw(new android.graphics.Canvas(bitmap));
                java.io.ByteArrayOutputStream bytes =
                    new java.io.ByteArrayOutputStream();
                bitmap.compress(android.graphics.Bitmap.CompressFormat.PNG, 100, bytes);
                bitmap.recycle();
                float density = r.getDisplayMetrics().density;
                return new JSONObject()
                    .put("width", width / density)
                    .put("height", height / density)
                    .put("uri",
                        "data:image/png;base64,"
                            + android.util.Base64.encodeToString(
                                bytes.toByteArray(), android.util.Base64.NO_WRAP));
            }
            case "barHeights": {
                Activity current = window.get();
                int[] bars = current instanceof com.ziran.app.ZxActivity
                    ? ((com.ziran.app.ZxActivity) current)
                          .barHeights(args.getBoolean(0), args.getBoolean(1))
                    : new int[2];
                float density = context.getResources().getDisplayMetrics().density;
                return new JSONObject()
                    .put("above", bars[0] / density)
                    .put("below", bars[1] / density);
            }
            case "drawUnderBars": {
                Activity current = window.get();
                if (current instanceof com.ziran.app.ZxActivity)
                    ((com.ziran.app.ZxActivity) current)
                        .drawUnderBars(args.getBoolean(0), args.getBoolean(1));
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
                View root = current.getWindow().getDecorView();
                android.view.WindowInsets insets =
                    Build.VERSION.SDK_INT >= 23 ? root.getRootWindowInsets() : null;
                if (insets == null)
                    return new JSONObject();
                int[] covered = covered(insets);
                float density = current.getResources().getDisplayMetrics().density;
                return new JSONObject()
                    .put("paddingLeft", covered[0] / density)
                    .put("paddingTop", covered[1] / density)
                    .put("paddingRight", covered[2] / density)
                    .put("paddingBottom", covered[3] / density);
            }
            case "forceRTL":
            case "allowRTL":
            case "swapLeftAndRightInRTL":
                readDirection();
                direction.edit().putBoolean(op, args.getBoolean(0)).apply();
                return null;
            case "localeIdentifier":
                return context.getResources().getConfiguration().locale.toString();
            case "isRTL":
                readDirection();
                return rightToLeft;
            case "doLeftAndRightSwapInRTL":
                readDirection();
                return swapSides;
            case "check":
                return granted(args.getString(0));
            case "getColorScheme":
                return appearance.scheme();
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
            case "accessibilityEvent": {
                Activity shown = activity();
                Bundle event = new Bundle();
                event.putString("ziran.element", args.getString(0));
                event.putInt("ziran.event", args.getInt(1));
                shown.runOnUiThread(
                    () -> tellReader(shown.getWindow().getDecorView(), event));
                return null;
            }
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
        appearance.close();
        if (profiling)
            android.os.Debug.stopMethodTracing();
        if (networking != null)
            networking.close();
        Activity current = window.get();
        if (current != null)
            current.runOnUiThread(() -> {
                if (logBanners != null && logBanners.getParent() instanceof ViewGroup)
                    ((ViewGroup) logBanners.getParent()).removeView(logBanners);
                loadingMessage(current, null, 0, 0);
            });
        replies.clear();
    }
}
