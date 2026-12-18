zx_value permissions = zxv_record(
    "PERMISSIONS", permission_names(), "RESULTS",
    zxv_record("GRANTED", zxv_string("granted"), "DENIED", zxv_string("denied"),
               "NEVER_ASK_AGAIN", zxv_string("never_ask_again")),
    "check", async_method("check"), "request", async_method("request"),
    "requestMultiple", async_method("requestMultiple"));
zxv_export("PermissionsAndroid", permissions);
zxv_export("Alert", zxv_record("alert", zxv_bind(show_alert, zxv_undefined())));
zx_value toast =
    zxv_record("SHORT", zxv_number(0), "LONG", zxv_number(1), "TOP", zxv_number(49),
               "BOTTOM", zxv_number(81), "CENTER", zxv_number(17), "show",
               host_method("show"), "showWithGravity", host_method("showWithGravity"),
               "showWithGravityAndOffset", host_method("showWithGravityAndOffset"));
zxv_export("ToastAndroid", toast);
zxv_export("Vibration",
           zxv_record("vibrate", host_method("vibrate"), "cancel",
                      host_method("cancel")));
zx_value clipboard = zxv_record("getString", async_method("getString"), "setString",
                                host_method("setString"));
zxv_export("Clipboard", clipboard);
zx_value linking = zxv_record(
    "getInitialURL", async_method("getInitialURL"), "canOpenURL",
    async_method("canOpenURL"), "openURL", async_method("openURL"), "openSettings",
    async_method("openSettings"), "sendIntent", async_method("sendIntent"));
zxv_export("Linking", linking);
zxv_export("Share",
           zxv_record("share", async_method("share"), "sharedAction",
                      zxv_string("sharedAction"), "dismissedAction",
                      zxv_string("dismissedAction")));
zx_value keyboard = zxv_record("dismiss", host_method("dismiss"), "metrics",
                               zxv_callback(keyboard_metrics), "isVisible",
                               zxv_callback(keyboard_visible), "addListener",
                               zxv_bind(observe_system, zxv_string("keyboard")));
zxv_export("Keyboard", keyboard);
zx_value appearance =
    zxv_record("getColorScheme", zxv_callback(color_scheme), "setColorScheme",
               host_method("setColorScheme"), "addChangeListener",
               zxv_bind(observe_system, zxv_string("getColorScheme")));
zxv_export("Appearance", appearance);
zxv_export("useColorScheme", zxv_callback(use_color_scheme));
zx_value accessibility = zxv_record(
    "isScreenReaderEnabled", async_method("isScreenReaderEnabled"),
    "isAccessibilityServiceEnabled", async_method("isAccessibilityServiceEnabled"),
    "isReduceMotionEnabled", async_method("isReduceMotionEnabled"),
    "getRecommendedTimeoutMillis", async_method("getRecommendedTimeoutMillis"),
    "announceForAccessibility", host_method("announceForAccessibility"),
    "addEventListener", zxv_bind(observe_system, zxv_string("accessibility")));
zxv_export(
    "AccessibilityInfo", accessibility);
if (zxv_truth(android_host)) {
  u_set(native_modules, "PermissionsAndroid", permissions);
  u_set(native_modules, "Clipboard", clipboard);
  u_set(native_modules, "ToastAndroid", toast);
  u_set(native_modules, "Appearance", appearance);
  u_set(native_modules, "AccessibilityInfo", accessibility);
}
zxv_export("AppState", app_state());
zxv_export("I18nManager", direction_manager());
