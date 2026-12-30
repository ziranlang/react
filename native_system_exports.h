zx_value permissions = zxv_record(
    "PERMISSIONS", permission_names(), "RESULTS",
    zxv_record("GRANTED", zxv_string("granted"), "DENIED", zxv_string("denied"),
               "NEVER_ASK_AGAIN", zxv_string("never_ask_again")),
    "check", async_method("check"), "checkPermission", async_method("check"), "request",
    async_method("request"), "requestPermission", zxv_callback(permission_asked),
    "requestMultiple", async_method("requestMultiple"));
zxv_export("PermissionsAndroid", permissions);
zxv_export("Alert", zxv_record("alert", zxv_bind(show_alert, zxv_undefined()), "prompt",
                               zxv_callback(alert_prompt)));
zx_value toast =
    zxv_record("SHORT", zxv_number(0), "LONG", zxv_number(1), "TOP", zxv_number(49),
               "BOTTOM", zxv_number(81), "CENTER", zxv_number(17), "show",
               host_method("show"), "showWithGravity", host_method("showWithGravity"),
               "showWithGravityAndOffset", host_method("showWithGravityAndOffset"));
zxv_export("ToastAndroid", toast);
zxv_export("Vibration", zxv_record("vibrate", optional_args(zxv_callback(vibrate)),
                                   "cancel", host_method("cancel")));
zx_value clipboard = zxv_record("getString", async_method("getString"), "setString",
                                host_method("setString"));
zxv_export("Clipboard", clipboard);
desktop_services(toast, clipboard, permissions);
zx_value linking =
    zxv_record("getInitialURL", async_method("getInitialURL"), "canOpenURL",
               zxv_bind(link_url, zxv_string("canOpenURL")), "openURL",
               zxv_bind(link_url, zxv_string("openURL")), "openSettings",
               zxv_callback(open_settings), "sendIntent",
               optional_args(zxv_callback(send_intent)));
merge(linking, events);
u_set(linking, "addEventListener", u_get(events, "addListener"));
zxv_export("Linking", linking);
zxv_export("Share", zxv_record("share", optional_args(zxv_callback(share_content)),
                               "sharedAction", zxv_string("sharedAction"),
                               "dismissedAction", zxv_string("dismissedAction")));
reported_keyboard = zxv_undefined();
zxv_method2(system_events, "addListener", zxv_string("keyboardDidShow"),
            zxv_callback(keyboard_shown));
zxv_method2(system_events, "addListener", zxv_string("keyboardDidHide"),
            zxv_callback(keyboard_hidden));
zx_value keyboard = zxv_record(
    "dismiss", host_method("dismiss"), "metrics", zxv_callback(keyboard_metrics),
    "isVisible", zxv_callback(keyboard_visible), "addListener",
    zxv_bind(observe_system, zxv_string("keyboard")), "removeAllListeners",
    optional_args(zxv_callback(keyboard_remove)), "scheduleLayoutAnimation",
    zxv_callback(keyboard_layout));
zxv_export("Keyboard", keyboard);
zx_value appearance =
    zxv_record("getColorScheme", zxv_callback(color_scheme), "setColorScheme",
               host_method("setColorScheme"), "addChangeListener",
               zxv_bind(observe_system, zxv_string("getColorScheme")));
zxv_export("Appearance", appearance);
zxv_export("useColorScheme", zxv_callback(use_color_scheme));
accessibility_watches = zxv_object();
zx_value accessibility = zxv_record(
    "isScreenReaderEnabled", async_method("isScreenReaderEnabled"),
    "isAccessibilityServiceEnabled", async_method("isAccessibilityServiceEnabled"),
    "isReduceMotionEnabled", async_method("isReduceMotionEnabled"),
    "getRecommendedTimeoutMillis", async_method("getRecommendedTimeoutMillis"),
    "announceForAccessibility", zxv_callback(announce),
    "announceForAccessibilityWithOptions", zxv_callback(announce),
    "setAccessibilityFocus", zxv_callback(accessibility_focus),
    "sendAccessibilityEvent", zxv_callback(accessibility_event), "addEventListener",
    zxv_callback(accessibility_add));
const char *display_settings[] = {"isGrayscaleEnabled", "isInvertColorsEnabled",
                                  "isHighTextContrastEnabled"};
for (size_t i = 0; i < u_count(display_settings); i++) {
  u_set(accessibility, display_settings[i], async_method(display_settings[i]));
}
/* Only iOS has these settings. */
const char *apple_settings[] = {"isBoldTextEnabled", "isReduceTransparencyEnabled",
                                "isDarkerSystemColorsEnabled",
                                "prefersCrossFadeTransitions"};
for (size_t i = 0; i < u_count(apple_settings); i++) {
  u_set(accessibility, apple_settings[i], zxv_callback(setting_off));
}
zxv_export("AccessibilityInfo", accessibility);
if (zxv_truth(android_host)) {
  u_set(native_modules, "PermissionsAndroid", permissions);
  u_set(native_modules, "Clipboard", clipboard);
  u_set(native_modules, "ToastAndroid", toast);
  u_set(native_modules, "Appearance", appearance);
  u_set(native_modules, "AccessibilityInfo", accessibility);
}
zxv_export("AppState", app_state());
zxv_export("I18nManager", direction_manager());
