zx_value permissions = zxv_record(
    "PERMISSIONS", permission_names(), "RESULTS",
    zxv_record("GRANTED", zxv_string("granted"), "DENIED", zxv_string("denied"),
               "NEVER_ASK_AGAIN", zxv_string("never_ask_again")),
    "check", async_method("check"), "request", async_method("request"),
    "requestMultiple", async_method("requestMultiple"));
zxv_export("PermissionsAndroid", permissions,
           "{ PERMISSIONS: Record<string, Permission>; RESULTS: { GRANTED: 'granted'; "
           "DENIED: 'denied'; NEVER_ASK_AGAIN: 'never_ask_again' }; check(permission: "
           "Permission): Promise<boolean>; request(permission: Permission, rationale?: "
           "Rationale): Promise<PermissionStatus>; requestMultiple(permissions: "
           "Permission[]): Promise<Record<Permission, PermissionStatus>> }");
zxv_export("Alert", zxv_record("alert", zxv_bind(show_alert, zxv_undefined())),
           "{ alert(title: string, message?: string, buttons?: AlertButton[], "
           "options?: AlertOptions): void }");
zx_value toast =
    zxv_record("SHORT", zxv_number(0), "LONG", zxv_number(1), "TOP", zxv_number(49),
               "BOTTOM", zxv_number(81), "CENTER", zxv_number(17), "show",
               host_method("show"), "showWithGravity", host_method("showWithGravity"),
               "showWithGravityAndOffset", host_method("showWithGravityAndOffset"));
zxv_export("ToastAndroid", toast,
           "{ SHORT: number; LONG: number; TOP: number; BOTTOM: number; CENTER: "
           "number; show(message: string, duration: number): void; "
           "showWithGravity(message: string, duration: number, gravity: number): void; "
           "showWithGravityAndOffset(message: string, duration: number, gravity: "
           "number, xOffset: number, yOffset: number): void }");
zxv_export("Vibration",
           zxv_record("vibrate", host_method("vibrate"), "cancel",
                      host_method("cancel")),
           "{ vibrate(pattern?: number | readonly number[], repeat?: boolean): void; "
           "cancel(): void }");
zx_value clipboard = zxv_record("getString", async_method("getString"), "setString",
                                host_method("setString"));
zxv_export("Clipboard", clipboard,
           "{ getString(): Promise<string>; setString(content: string): void }");
zx_value linking = zxv_record(
    "getInitialURL", async_method("getInitialURL"), "canOpenURL",
    async_method("canOpenURL"), "openURL", async_method("openURL"), "openSettings",
    async_method("openSettings"), "sendIntent", async_method("sendIntent"));
zxv_export("Linking", linking,
           "{ getInitialURL(): Promise<string | null>; canOpenURL(url: string): "
           "Promise<boolean>; openURL(url: string): Promise<boolean>; openSettings(): "
           "Promise<void>; sendIntent(action: string, extras?: { key: string; value: "
           "string | number | boolean }[]): Promise<void> }");
zxv_export("Share",
           zxv_record("share", async_method("share"), "sharedAction",
                      zxv_string("sharedAction"), "dismissedAction",
                      zxv_string("dismissedAction")),
           "{ sharedAction: 'sharedAction'; dismissedAction: 'dismissedAction'; "
           "share(content: { title?: string; message: string } | { title?: string; "
           "url: string }, options?: { dialogTitle?: string }): Promise<{ action: "
           "'sharedAction' | 'dismissedAction' }> }");
zx_value keyboard = zxv_record("dismiss", host_method("dismiss"), "metrics",
                               zxv_callback(keyboard_metrics), "isVisible",
                               zxv_callback(keyboard_visible), "addListener",
                               zxv_bind(observe_system, zxv_string("keyboard")));
zxv_export("Keyboard", keyboard,
           "{ dismiss(): void; isVisible(): boolean; metrics(): KeyboardMetrics | "
           "undefined; addListener(name: 'keyboardDidShow' | 'keyboardDidHide', "
           "listener: (event: KeyboardEvent) => void): NativeEventSubscription }");
zx_value appearance =
    zxv_record("getColorScheme", zxv_callback(color_scheme), "setColorScheme",
               host_method("setColorScheme"), "addChangeListener",
               zxv_bind(observe_system, zxv_string("getColorScheme")));
zxv_export("Appearance", appearance,
           "{ setColorScheme(scheme:ColorSchemeName):void; getColorScheme(): "
           "ColorSchemeName; addChangeListener(listener: (event: { "
           "colorScheme: ColorSchemeName }) => void): NativeEventSubscription }");
zxv_export("useColorScheme", zxv_callback(use_color_scheme), "() => ColorSchemeName");
zx_value accessibility = zxv_record(
    "isScreenReaderEnabled", async_method("isScreenReaderEnabled"),
    "isAccessibilityServiceEnabled", async_method("isAccessibilityServiceEnabled"),
    "isReduceMotionEnabled", async_method("isReduceMotionEnabled"),
    "getRecommendedTimeoutMillis", async_method("getRecommendedTimeoutMillis"),
    "announceForAccessibility", host_method("announceForAccessibility"),
    "addEventListener", zxv_bind(observe_system, zxv_string("accessibility")));
zxv_export(
    "AccessibilityInfo", accessibility,
    "{ isScreenReaderEnabled(): Promise<boolean>; isAccessibilityServiceEnabled(): "
    "Promise<boolean>; isReduceMotionEnabled(): Promise<boolean>; "
    "getRecommendedTimeoutMillis(originalTimeout: number): Promise<number>; "
    "announceForAccessibility(message: string): void; addEventListener(name: "
    "'screenReaderChanged' | 'accessibilityServiceChanged' | 'reduceMotionChanged', "
    "listener: (value: boolean) => void): NativeEventSubscription }");
if (zxv_truth(android_host)) {
  u_set(native_modules, "PermissionsAndroid", permissions);
  u_set(native_modules, "Clipboard", clipboard);
  u_set(native_modules, "ToastAndroid", toast);
  u_set(native_modules, "Appearance", appearance);
  u_set(native_modules, "AccessibilityInfo", accessibility);
}
zxv_export("AppState", app_state(),
           "{ readonly currentState: AppStateStatus; addEventListener(name: 'change', "
           "handler: (state: AppStateStatus) => void): NativeEventSubscription; "
           "addEventListener(name: 'focus' | 'blur', handler: () => void): "
           "NativeEventSubscription }");
zxv_export("I18nManager", direction_manager(),
           "{ readonly isRTL: boolean; readonly doLeftAndRightSwapInRTL: boolean; "
           "allowRTL(enabled: boolean): void; forceRTL(enabled: boolean): void; "
           "swapLeftAndRightInRTL(enabled: boolean): void; getConstants(): { isRTL: "
           "boolean; doLeftAndRightSwapInRTL: boolean } }");
