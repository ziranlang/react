/* React Native's JavaScript entry and Android TurboModules have different
 * calling conventions. Keep those conversions in the portable ZX image. */
static zx_value android_events;

static zx_value constant_value(zx_value value, zx_value args) {
  (void)args;
  return value;
}

static zx_value constants(zx_value values) {
  return zxv_bind(constant_value, values);
}

static zx_value state_constants(void) {
  return zxv_record("initialAppState", current_state());
}

static zx_value state_read(zx_value success, zx_value failure) {
  (void)failure;
  return zxv_call1(success, zxv_record("app_state", current_state()));
}

static zx_value forward_android_event(zx_value event, zx_value args) {
  zx_value value = u_at(args, 0);
  return zxv_method2(android_events, "emit", event, value);
}

static zx_value subscribe_android(zx_value owner, zx_value args) {
  zx_value name = u_at(args, 0), subscriptions = u_get(owner, "subscriptions"),
           entry = zxv_array();
  if (!u_length(subscriptions)) {
    if (u_is(u_get(owner, "name"), "AppState")) {
      /* AppState already sends its events to this emitter. */
      current_state();
    } else if (u_is(u_get(owner, "name"), "Appearance")) {
      u_push(entry,
             observe_system(zxv_string("getColorScheme"),
                            zxv_list(zxv_bind(forward_android_event,
                                              zxv_string("appearanceChanged")))));
    }
    u_set(owner, "active", entry);
  }
  u_push(subscriptions, name);
  return zxv_undefined();
}

static zx_value unsubscribe_android(zx_value owner, zx_value args) {
  zx_value subscriptions = u_get(owner, "subscriptions");
  int n = u_int(args, 0);
  while (n-- > 0 && u_length(subscriptions)) {
    zxv_method0(subscriptions, "pop");
  }
  zx_value active = u_get(owner, "active");
  if (!u_length(subscriptions) && zxv_is_array(active)) {
    for (size_t i = 0; i < u_length(active); i++) {
      zxv_method0(u_at(active, i), "remove");
    }
    u_set(owner, "active", zxv_undefined());
  }
  return zxv_undefined();
}

static void event_module(const char *name, zx_value api) {
  zx_value owner = zxv_record("name", zxv_string(name), "subscriptions", zxv_array());
  u_set(api, "addListener", zxv_bind(subscribe_android, owner));
  u_set(api, "removeListeners", zxv_bind(unsubscribe_android, owner));
  u_set(native_modules, name, api);
}

static zx_value android_constants(void) {
  zx_value info = host_sync(zxv_string("platformConstants"), zxv_array());
  u_set(info, "reactNativeVersion", rn_version());
  return info;
}

static zx_value android_bar_constants(void) {
  return zxv_record("HEIGHT", host_sync(zxv_string("barHeight"), zxv_array()),
                    "DEFAULT_BACKGROUND_COLOR",
                    host_sync(zxv_string("barColor"), zxv_array()));
}

static zx_value native_dialog_result(zx_value callbacks, zx_value button) {
  zx_value callback = u_get(callbacks, "action");
  if (u_is_null(button)) {
    return zxv_call1(callback, zxv_string("dismissed"));
  }
  return zxv_call2(callback, zxv_string("buttonClicked"), button);
}

static zx_value native_dialog_failed(zx_value callbacks, zx_value error) {
  return zxv_call1(u_get(callbacks, "error"), u_get(error, "message"));
}

static zx_value native_dialog(zx_value config, zx_value error, zx_value action) {
  zx_value result = host_async(zxv_string("dialog"), zxv_list(config));
  zxv_awaitable_react(result, zxv_callback(native_dialog_result),
                      zxv_callback(native_dialog_failed),
                      zxv_record("action", action, "error", error));
  return zxv_undefined();
}

static zx_value android_accessibility(zx_value op, zx_value args) {
  zx_value callback = u_at(args, u_length(args) - 1);
  zx_value values = u_length(args) == 2 ? zxv_list(u_at(args, 0)) : zxv_array();
  zx_value result = host_sync(op, values);
  return zxv_call1(callback, result);
}

static zx_value dimension_sample(zx_value state);

static zx_value logical_size(zx_value pixels) {
  double density = u_num(pixels, "scale");
  return zxv_record("width", zxv_number(u_num(pixels, "width") / density), "height",
                    zxv_number(u_num(pixels, "height") / density), "scale",
                    u_get(pixels, "scale"), "fontScale", u_get(pixels, "fontScale"));
}

static zx_value android_read_dimensions(void) {
  return zxv_record("window", window_size(), "screen",
                    dimensions(zxv_string("screen")));
}

/* DIMS replaces the measured sizes until the platform reports a new size. */
static zx_value set_dimensions(zx_value dims) {
  zx_value window = u_get(dims, "window"), screen = u_get(dims, "screen"),
           physical = u_get(dims, "windowPhysicalPixels");
  if (u_is_object(physical)) {
    window = logical_size(physical);
  }
  physical = u_get(dims, "screenPhysicalPixels");
  if (u_is_object(physical)) {
    screen = logical_size(physical);
  } else if (!u_is_object(screen)) {
    screen = window;
  }
  fixed_dimensions = zxv_undefined();
  zx_value host = zxv_json_stringify(android_read_dimensions());
  fixed_dimensions = zxv_record("window", window, "screen", screen, "host", host);
  zx_value entries = observers;
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value state = u_at(entries, i);
    if (zxv_truth(u_get(state, "dimensions"))) {
      dimension_sample(state);
    }
  }
  return zxv_undefined();
}

/* Android restarts the activity for a new font size or density. Every other change
 * of the window reaches the viewport first, which costs no call into Java. */
static zx_value dimension_watch(zx_value state) {
  if (zxv_truth(android_host)) {
    zx_value size = zxv_viewport(), width = u_get(size, "width"),
             height = u_get(size, "height");
    if (zxv_equal(width, u_get(state, "width")) &&
        zxv_equal(height, u_get(state, "height"))) {
      return zxv_undefined();
    }
    u_set(state, "width", width);
    u_set(state, "height", height);
  }
  return dimension_sample(state);
}

static zx_value dimension_sample(zx_value state) {
  zx_value next = android_read_dimensions(), serialized = zxv_json_stringify(next);
  if (!zxv_equal(serialized, u_get(state, "previous"))) {
    u_set(state, "previous", serialized);
    zxv_call1(u_get(state, "listener"), next);
  }
  return zxv_undefined();
}

static zx_value subscribe_dimensions(zx_value event, zx_value listener) {
  if (!u_is(event, "change") || !u_is_function(listener)) {
    zxv_throw(zxv_type_error(zxv_string("Expected Dimensions change listener")));
    return zxv_undefined();
  }
  zx_value state = zxv_record("listener", listener, "previous",
                              zxv_json_stringify(android_read_dimensions()),
                              "dimensions", zxv_boolean(1));
  return observe(state, zxv_callback(dimension_watch), 150);
}

static zx_value size_changed(zx_value setter, zx_value args) {
  return zxv_call1(setter, u_get(u_at(args, 0), "window"));
}

/* The window can open or change between the render and its effect. */
static zx_value watch_size(zx_value state, zx_value ignored) {
  (void)ignored;
  zx_value setter = u_get(state, "set"), next = window_size();
  if (!zxv_equal(zxv_json_stringify(next), zxv_json_stringify(u_get(state, "size")))) {
    zxv_call1(setter, next);
  }
  return u_get(
      subscribe_dimensions(zxv_string("change"), zxv_bind(size_changed, setter)),
      "remove");
}

static zx_value use_window_size(void) {
  zx_value state = zxv_call1(state_hook, zxv_callback(window_size));
  zx_value size = u_at(state, 0);
  zxv_call2(system_effect,
            zxv_bind(watch_size, zxv_record("set", u_at(state, 1), "size", size)),
            zxv_array());
  return size;
}

static zx_value android_dev_action(zx_value action, zx_value args) {
  return zxv_method2(android_events, "emit", action, u_at(args, 0));
}

static zx_value android_menu_press(zx_value title, zx_value args) {
  (void)args;
  return zxv_method2(android_events, "emit", zxv_string("didPressMenuItem"),
                     zxv_record("title", title));
}

static zx_value android_menu_item(zx_value title) {
  return developer_item(title, zxv_bind(android_menu_press, title));
}

static zx_value android_error(zx_value kind, zx_value args) {
  zx_value first = u_at(args, 0),
           message = u_is_object(first) ? u_get(first, "message") : first;
  host_sync(zxv_string("reportException"), zxv_list(kind, message, u_at(args, 1)));
  return log_show(zxv_string("error"), message);
}

static zx_value show_log(void) {
  zx_value logs = u_get(log_state, "logs");
  size_t count = u_length(logs);
  return log_draw(count ? u_at(logs, count - 1) : zxv_null());
}

static zx_value hide_log(void) {
  return host_sync(zxv_string("logBox"), zxv_list(zxv_array(), zxv_null()));
}

static zx_value dev_preference(zx_value key, zx_value args) {
  if (u_length(args)) {
    return host_sync(zxv_string("devSet"), zxv_list(key, u_at(args, 0)));
  }
  return host_sync(zxv_string("devGet"), zxv_list(key));
}

static zx_value dev_profile(void) {
  zx_value value = dev_preference(zxv_string("profile"), zxv_array());
  return u_is_object(value) ? value
                            : zxv_record("shouldReloadAndProfile", zxv_boolean(0),
                                         "recordChangeDescriptions", zxv_boolean(0));
}

static zx_value task_finished(zx_value id) {
  zx_value key = zxv_to_string(id);
  if (!u_is_undefined(zxv_get(running_tasks, key))) {
    zxv_set(running_tasks, key, zxv_undefined());
    zxv_method2(android_events, "emit", zxv_string("headlessTaskFinished"), id);
  }
  return zxv_undefined();
}

static zx_value task_retry(zx_value id) {
  /* AppRegistry tasks have no retry policy unless a scheduler accepts them. */
  zx_value result = zxv_record("taskId", id, "accepted", zxv_boolean(0));
  if (!u_is_undefined(zxv_get(running_tasks, zxv_to_string(id)))) {
    zxv_method2(android_events, "emit", zxv_string("headlessTaskRetry"), result);
  }
  return settled(u_get(result, "accepted"));
}

static zx_value accessibility_focus(zx_value tag) {
  zx_value handle = mounted_handle(tag);
  return u_is_object(handle) ? ref_focus(zxv_undefined(), zxv_list(handle))
                             : zxv_undefined();
}

/* The events that a program can send for a view, with their numbers in Android. */
static const struct {
  const char *name;
  int code;
} reader_events[] = {
    {"click", 1}, {"focus", 8}, {"windowStateChange", 32}, {"viewHoverEnter", 128}};

static zx_value accessibility_event(zx_value ref, zx_value kind) {
  zx_value handle = mounted_handle(ref);
  return u_is_object(handle) ? ask_module("AccessibilityInfo", "sendAccessibilityEvent",
                                          zxv_list(u_get(handle, "_id"), kind))
                             : zxv_undefined();
}

/* UIManager takes the numbers. */
static zx_value accessibility_code(zx_value tag, zx_value code) {
  for (size_t i = 0; i < u_count(reader_events); i++) {
    if (u_value_number(code) == reader_events[i].code) {
      return accessibility_event(tag, zxv_string(reader_events[i].name));
    }
  }
  return zxv_undefined();
}

/* Android tells its screen reader. Elsewhere a reader follows the focus. */
static zx_value reader_event(zx_value id, zx_value kind) {
  if (!zxv_truth(android_host)) {
    return u_is(kind, "focus")
               ? ref_focus(zxv_undefined(), zxv_list(zxv_get(mounted_ids, id)))
               : zxv_undefined();
  }
  for (size_t i = 0; i < u_count(reader_events); i++) {
    if (u_is(kind, reader_events[i].name)) {
      return host_sync(zxv_string("accessibilityEvent"),
                       zxv_list(id, zxv_number(reader_events[i].code)));
    }
  }
  return zxv_undefined();
}

/* Only Android has a screen reader to tell. Without one React Native is silent, too. */
static zx_value announce(zx_value text) {
  return ask_module("AccessibilityInfo", "announceForAccessibility", zxv_list(text));
}

static zx_value setting_off(void) {
  return settled(zxv_boolean(0));
}

/* What a program asks of the developer menu. */
static zx_value reload_program(zx_value reason) {
  return ask_module(
      "DevSettings", "reloadWithReason",
      zxv_list(is_nothing(reason) ? zxv_string("Uncategorized from JS") : reason));
}

static zx_value refreshed_program(void) {
  return ask_module("DevSettings", "onFastRefresh", zxv_array());
}

static zx_value show_menu(void) {
  return ask_module("DevMenu", "show", zxv_array());
}

static zx_value menu_listeners;

static zx_value menu_pressed(zx_value binding, zx_value args) {
  if (zxv_equal(u_get(u_at(args, 0), "title"), u_get(binding, "title"))) {
    zxv_call0(u_get(binding, "handler"));
  }
  return zxv_undefined();
}

/* A second item with the same title replaces the first one. */
static zx_value add_menu_item(zx_value title, zx_value handler) {
  if (!u_is_object(menu_listeners)) {
    menu_listeners = zxv_object();
  }
  zx_value before = zxv_get(menu_listeners, title);
  if (u_is_object(before)) {
    zxv_method0(before, "remove");
  } else {
    ask_module("DevSettings", "addMenuItem", zxv_list(title));
  }
  zxv_set(menu_listeners, title,
          zxv_method2(
              system_events, "addListener", zxv_string("didPressMenuItem"),
              zxv_bind(menu_pressed, zxv_record("title", title, "handler", handler))));
  return zxv_undefined();
}

#include "native_driver.h"
#include "native_images.h"

static zx_value share_native(zx_value content, zx_value title) {
  return host_async(zxv_string("share"),
                    zxv_list(content, zxv_record("dialogTitle", title)));
}

/* No computer asks for Android's permissions, so none is granted. */
static zx_value permission_answer(zx_value answer, zx_value args) {
  (void)args;
  zx_value result = zxv_awaitable_new();
  zxv_awaitable_settle(result, answer, 0);
  return result;
}

static zx_value permissions_refused(zx_value names) {
  zx_value answers = zxv_object();
  for (size_t i = 0; i < u_length(names); i++) {
    zxv_set(answers, u_at(names, i), zxv_string("denied"));
  }
  return permission_answer(answers, zxv_undefined());
}

/* The modules that React Native's own code asks on every host. A computer has no reader
 * for announcements, no status bar and no sound for a press, and refuses to share. */
static void install_modules(void) {
  int phone = zxv_truth(android_host);
  zx_value silent = zxv_callback(no_sound), empty = constants(zxv_object());
  u_set(native_modules, "DeviceEventManager",
        zxv_record("invokeDefaultBackPressHandler", host_method("exitApp")));
  u_set(native_modules, "IntentAndroid",
        zxv_record("getInitialURL", async_method("getInitialURL"), "canOpenURL",
                   async_method("canOpenURL"), "openURL", async_method("openURL"),
                   "openSettings", async_method("openSettings"), "sendIntent",
                   async_method("sendIntent")));
  u_set(native_modules, "ShareModule",
        zxv_record("getConstants", empty, "share", zxv_callback(share_native)));
  u_set(native_modules, "SoundManager",
        zxv_record("playTouchSound", phone ? host_method("touchSound") : silent));
  if (!phone) {
    u_set(native_modules, "DevSettings",
          zxv_record("reloadWithReason", silent, "addMenuItem", silent, "onFastRefresh",
                     silent));
    u_set(native_modules, "DevMenu", zxv_record("show", silent));
    u_set(native_modules, "LogBox", zxv_record("update", silent));
    u_set(native_modules, "Networking",
          zxv_record("sendRequest", zxv_bind(network_send, zxv_undefined()),
                     "abortRequest", zxv_callback(native_network_abort), "clearCookies",
                     zxv_callback(network_clear)));
    u_set(native_modules, "AccessibilityInfo",
          zxv_record("announceForAccessibility", silent, "sendAccessibilityEvent",
                     zxv_callback(reader_event)));
    zx_value no = zxv_bind(permission_answer, zxv_boolean(0));
    u_set(native_modules, "PermissionsAndroid",
          zxv_record("checkPermission", no, "shouldShowRequestPermissionRationale", no,
                     "requestPermission",
                     zxv_bind(permission_answer, zxv_string("denied")),
                     "requestMultiplePermissions", zxv_callback(permissions_refused)));
    u_set(native_modules, "StatusBarManager",
          zxv_record("getConstants", empty, "setStyle", silent, "setHidden", silent));
  }
}

static void install_android(zx_value events, zx_value toast, zx_value clipboard,
                            zx_value appearance) {
  android_events = events;
  event_module("Networking",
               zxv_record("sendRequest", zxv_bind(network_send, zxv_undefined()),
                          "abortRequest", zxv_callback(native_network_abort),
                          "clearCookies", zxv_callback(network_clear)));
  install_binary(events);
  install_images();
  install_driver();
  u_set(native_modules, "HeadlessJsTaskSupport",
        zxv_record("notifyTaskFinished", zxv_callback(task_finished), "notifyTaskRetry",
                   zxv_callback(task_retry)));
  zx_value empty = constants(zxv_object());
  u_set(clipboard, "getConstants", empty);
  zx_value toast_values = zxv_object();
  const char *fields[] = {"SHORT", "LONG", "TOP", "BOTTOM", "CENTER"};
  for (size_t i = 0; i < u_count(fields); i++) {
    u_set(toast_values, fields[i], u_get(toast, fields[i]));
  }
  u_set(toast, "getConstants", constants(toast_values));
  u_set(native_modules, "PermissionsAndroid",
        zxv_record("checkPermission", async_method("check"),
                   "shouldShowRequestPermissionRationale", async_method("rationale"),
                   "requestPermission", async_method("request"),
                   "requestMultiplePermissions", async_method("requestMultiple")));
  event_module("AppState", zxv_record("getConstants", zxv_callback(state_constants),
                                      "getCurrentAppState", zxv_callback(state_read)));
  event_module("Appearance", appearance);
  u_set(appearance, "setColorScheme", host_method("setColorScheme"));
  zx_value a11y =
      zxv_record("announceForAccessibility", host_method("announceForAccessibility"),
                 "setAccessibilityFocus", zxv_callback(accessibility_focus),
                 "sendAccessibilityEvent", zxv_callback(reader_event));
  const char *queries[] = {"isReduceMotionEnabled",
                           "isInvertColorsEnabled",
                           "isHighTextContrastEnabled",
                           "isTouchExplorationEnabled",
                           "isAccessibilityServiceEnabled",
                           "getRecommendedTimeoutMillis",
                           "isGrayscaleEnabled"};
  for (size_t i = 0; i < u_count(queries); i++) {
    u_set(a11y, queries[i], zxv_bind(android_accessibility, zxv_string(queries[i])));
  }
  u_set(native_modules, "AccessibilityInfo", a11y);
  u_set(native_modules, "PlatformConstants",
        zxv_record("getConstants", zxv_callback(android_constants), "getAndroidID",
                   host_method("androidID")));
  u_set(native_modules, "SourceCode",
        zxv_record("getConstants", host_method("sourceCode")));
  u_set(native_modules, "StatusBarManager",
        zxv_record("getConstants", zxv_callback(android_bar_constants), "setStyle",
                   zxv_bind(bar_native, zxv_string("barStyle")), "setHidden",
                   zxv_bind(bar_native, zxv_string("hidden"))));
  u_set(native_modules, "I18nManager", direction_manager());
  u_set(native_modules, "Vibration",
        zxv_record("getConstants", empty, "vibrate", host_method("vibrate"),
                   "vibrateByPattern", host_method("vibrate"), "cancel",
                   host_method("cancel")));
  zx_value dialog =
      zxv_record("buttonClicked", zxv_string("buttonClicked"), "dismissed",
                 zxv_string("dismissed"), "buttonPositive", zxv_number(-1),
                 "buttonNegative", zxv_number(-2), "buttonNeutral", zxv_number(-3));
  u_set(native_modules, "DialogManagerAndroid",
        zxv_record("getConstants", constants(dialog), "showAlert",
                   zxv_callback(native_dialog)));
  u_set(native_modules, "LogBox",
        zxv_record("show", zxv_callback(show_log), "hide", zxv_callback(hide_log),
                   "update", host_method("logBox")));
  u_set(native_modules, "ExceptionsManager",
        zxv_record("reportException", zxv_bind(android_error, zxv_string("exception")),
                   "reportFatalException", zxv_bind(android_error, zxv_string("fatal")),
                   "reportSoftException", zxv_bind(android_error, zxv_string("soft")),
                   "dismissRedbox", zxv_callback(log_clear)));
  u_set(native_modules, "DevLoadingView",
        zxv_record("showMessage", host_method("loading"), "hide",
                   host_method("loadingHide")));
  zx_value dev =
      zxv_record("reload", optional_args(zxv_callback(developer_reload)),
                 "reloadWithReason", optional_args(zxv_callback(developer_reload)),
                 "addMenuItem", zxv_callback(android_menu_item), "onFastRefresh",
                 zxv_bind(android_dev_action, zxv_string("fastRefresh")),
                 "setProfilingEnabled", host_method("profiling"));
  event_module("DevSettings", dev);
  u_set(native_modules, "DevMenu",
        zxv_record("show", zxv_callback(developer_menu), "reload",
                   optional_args(zxv_callback(developer_reload)), "setProfilingEnabled",
                   host_method("profiling")));
  zx_value settings = zxv_bind(dev_preference, zxv_string("globalHook"));
  u_set(
      native_modules, "ReactDevToolsSettingsManager",
      zxv_record("getGlobalHookSettings", settings, "setGlobalHookSettings", settings));
  u_set(native_modules, "ReactDevToolsRuntimeSettingsModule",
        zxv_record("getReloadAndProfileConfig", zxv_callback(dev_profile),
                   "setReloadAndProfileConfig",
                   zxv_bind(dev_preference, zxv_string("profile"))));
}
