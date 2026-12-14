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
    private JSONObject metrics() throws JSONException {
        Resources resources = context.getResources();
        DisplayMetrics screen = new DisplayMetrics();
        WindowManager windows =
            (WindowManager) context.getSystemService(Context.WINDOW_SERVICE);
        windows.getDefaultDisplay().getRealMetrics(screen);
        return new JSONObject()
            .put("os", "android")
            .put("debuggable", debuggable())
            .put("version", Build.VERSION.SDK_INT)
            .put("width", screen.widthPixels / screen.density)
            .put("height", screen.heightPixels / screen.density)
            .put("scale", screen.density)
            .put("fontScale", resources.getConfiguration().fontScale);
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
    private Object invoke(String op, JSONArray args) throws JSONException {
        switch (op) {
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
            case "networkStart":
                if (networking == null)
                    networking = new ReactNetworking();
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
                Activity current = activity();
                View content = current.findViewById(android.R.id.content);
                View root = current.getWindow().getDecorView();
                android.view.WindowInsets insets =
                    Build.VERSION.SDK_INT >= 23 ? root.getRootWindowInsets() : null;
                if (insets == null || content == null)
                    return new JSONObject();
                int[] location = new int[2];
                content.getLocationInWindow(location);
                float density = current.getResources().getDisplayMetrics().density;
                return new JSONObject()
                    .put("paddingTop",
                        Math.max(0, insets.getStableInsetTop() - location[1]) / density)
                    .put("paddingLeft",
                        Math.max(0, insets.getStableInsetLeft() - location[0])
                            / density)
                    .put("paddingBottom",
                        Math.max(0,
                            insets.getStableInsetBottom() + location[1]
                                + content.getHeight() - root.getHeight())
                            / density)
                    .put("paddingRight",
                        Math.max(0,
                            insets.getStableInsetRight() + location[0]
                                + content.getWidth() - root.getWidth())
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
                    motor.vibrate(times, args.optBoolean(1) ? 0 : -1);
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
            case "isScreenReaderEnabled":
            case "isAccessibilityServiceEnabled":
            case "getRecommendedTimeoutMillis":
                AccessibilityManager access =
                    (AccessibilityManager) context.getSystemService(
                        Context.ACCESSIBILITY_SERVICE);
                if (op.equals("isScreenReaderEnabled"))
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
            if (op.equals("poll")) {
                int id = args.getInt(0);
                JSONObject result = replies.remove(id);
                return (result == null ? reply("pending", id) : result).toString();
            }
            if (op.equals("request") || op.equals("requestMultiple")
                || op.equals("alert") || op.equals("devMenu")) {
                Activity a = activity();
                int id = next.incrementAndGet();
                a.runOnUiThread(() -> {
                    try {
                        if (op.equals("alert"))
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
        if (networking != null)
            networking.close();
        listen(false);
        application.unregisterActivityLifecycleCallbacks(lifecycle);
        Activity current = window.get();
        if (current != null)
            current.runOnUiThread(() -> {
                View content = current.findViewById(android.R.id.content);
                updateLog(current, null, false);
                for (RippleDrawable ripple : ripples.values())
                    content.getOverlay().remove(ripple);
                ripples.clear();
            });
        replies.clear();
    }
}
