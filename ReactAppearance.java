package com.ziran.modules;

import android.app.Activity;
import android.app.Application;
import android.content.ComponentCallbacks;
import android.content.Context;
import android.content.res.Configuration;
import android.content.res.Resources;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import java.util.concurrent.atomic.AtomicReference;

/**
 * The light or dark look that a program chose for itself. As in React Native, it
 * counts for this process only, on every Android version. The phone's own changes
 * and new activities bring the phone's look back, so it is set again after them.
 */
final class ReactAppearance
    implements ComponentCallbacks, Application.ActivityLifecycleCallbacks {
    private final Application app;
    private final AtomicReference<Activity> window;
    private final Handler ui = new Handler(Looper.getMainLooper());
    private volatile String chosen;
    private boolean watching;

    ReactAppearance(Context context, AtomicReference<Activity> window) {
        app = (Application) context.getApplicationContext();
        this.window = window;
    }

    /** "light" or "dark". */
    String scheme() {
        String own = chosen;
        if (own != null)
            return own;
        Activity current = window.get();
        Resources resources = (current == null ? app : current).getResources();
        return night(resources.getConfiguration()) == Configuration.UI_MODE_NIGHT_YES
            ? "dark"
            : "light";
    }

    void choose(String scheme) {
        boolean own = scheme.equals("dark") || scheme.equals("light");
        chosen = own ? scheme : null;
        ui.post(() -> {
            if (own && !watching) {
                watching = true;
                app.registerComponentCallbacks(this);
                app.registerActivityLifecycleCallbacks(this);
                // An earlier version of the app could have stored a look for good.
                if (Build.VERSION.SDK_INT >= 31)
                    ((android.app.UiModeManager) app.getSystemService(
                         Context.UI_MODE_SERVICE))
                        .setApplicationNightMode(
                            android.app.UiModeManager.MODE_NIGHT_AUTO);
            }
            apply();
        });
    }

    void close() {
        chosen = null;
        ui.post(() -> {
            if (watching) {
                app.unregisterComponentCallbacks(this);
                app.unregisterActivityLifecycleCallbacks(this);
                watching = false;
                apply();
            }
        });
    }

    private static int night(Configuration configuration) {
        return configuration.uiMode & Configuration.UI_MODE_NIGHT_MASK;
    }

    private void apply() {
        String own = chosen;
        int wanted = own == null ? night(Resources.getSystem().getConfiguration())
            : own.equals("dark") ? Configuration.UI_MODE_NIGHT_YES
                                 : Configuration.UI_MODE_NIGHT_NO;
        Configuration changed = look(app.getResources(), wanted);
        if (changed != null)
            app.onConfigurationChanged(changed);
        Activity current = window.get();
        changed = current == null ? null : look(current.getResources(), wanted);
        if (changed != null)
            current.onConfigurationChanged(changed);
    }

    /** Returns the new configuration, or null when RESOURCES already look so. */
    @SuppressWarnings("deprecation")
    private static Configuration look(Resources resources, int wanted) {
        Configuration now = resources.getConfiguration();
        if (night(now) == wanted)
            return null;
        Configuration next = new Configuration(now);
        next.uiMode = now.uiMode & ~Configuration.UI_MODE_NIGHT_MASK | wanted;
        resources.updateConfiguration(next, resources.getDisplayMetrics());
        return next;
    }

    @Override
    public void onConfigurationChanged(Configuration configuration) {
        if (chosen != null)
            ui.post(this::apply);
    }
    @Override
    public void onLowMemory() {
    }
    @Override
    public void onActivityCreated(Activity activity, Bundle state) {
    }
    @Override
    public void onActivityStarted(Activity activity) {
    }
    @Override
    public void onActivityResumed(Activity activity) {
        apply();
    }
    @Override
    public void onActivityPaused(Activity activity) {
    }
    @Override
    public void onActivityStopped(Activity activity) {
    }
    @Override
    public void onActivitySaveInstanceState(Activity activity, Bundle state) {
    }
    @Override
    public void onActivityDestroyed(Activity activity) {
    }
}
