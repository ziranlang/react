/* Keep callbacks, promises and subscription lifetimes inside the C99 module.
 * Providers receive only the serializable arguments of the requested operation. */
static zx_value layout_api;

/* The device emitter carries what the platform reports, under React Native's names. */
static zx_value system_events;

/* Desktops and browsers have no vibration motor or on-screen keyboard, take the reading
 * direction from the language, and a color scheme that the application chose lasts as
 * long as the application. */
static zx_value chosen_scheme;

static zx_value desktop_reply(zx_value op, zx_value args) {
  if (u_is(op, "vibrate") || u_is(op, "cancel") || u_is(op, "dismiss") ||
      u_is(op, "allowRTL") || u_is(op, "forceRTL") ||
      u_is(op, "swapLeftAndRightInRTL")) {
    return zxv_object();
  }
  /* No link opened a desktop program. */
  if (u_is(op, "keyboard") || u_is(op, "getInitialURL")) {
    return zxv_record("value", zxv_null());
  }
  if (u_is(op, "getRecommendedTimeoutMillis")) {
    return zxv_record("value", u_at(args, 0));
  }
  const char *settings[] = {
      "isScreenReaderEnabled",     "isReduceMotionEnabled",
      "isGrayscaleEnabled",        "isInvertColorsEnabled",
      "isHighTextContrastEnabled", "isAccessibilityServiceEnabled"};
  for (size_t i = 0; i < u_count(settings); i++) {
    if (u_is(op, settings[i])) {
      return zxv_record("value", zxv_boolean(0));
    }
  }
  if (u_is(op, "setColorScheme")) {
    zx_value scheme = u_at(args, 0);
    chosen_scheme =
        u_is(scheme, "dark") || u_is(scheme, "light") ? scheme : zxv_undefined();
    return zxv_object();
  }
  if (u_is(op, "getColorScheme") && zxv_is_string(chosen_scheme)) {
    return zxv_record("value", chosen_scheme);
  }
  return zxv_undefined();
}

/* The provider's answer as text, or undefined when this host has none. */
static zx_value host_answer(zx_value request) {
  zx_value answer = zxv_call1(zxv_service("react"), request);
  return zxv_is_string(answer) ? answer : zxv_undefined();
}

static zx_value host_reply(zx_value op, zx_value args) {
  if (!zxv_truth(android_host)) {
    zx_value reply = desktop_reply(op, args);
    if (u_is_object(reply)) {
      return reply;
    }
  }
  if (zxv_truth(android_host) || u_is(op, "networkState") || u_is(op, "safeArea") ||
      u_is(op, "getColorScheme") || u_is(op, "isRTL") || u_is(op, "localeIdentifier") ||
      u_is(op, "doLeftAndRightSwapInRTL")) {
    zx_value result =
        host_answer(zxv_json_stringify(zxv_record("op", op, "args", args)));
    if (!u_is_undefined(result)) {
      zx_value parsed = zxv_json_parse_safe(result);
      if (zxv_truth(u_get(parsed, "ok"))) {
        return u_get(parsed, "value");
      }
    }
  }
  return zxv_record("error",
                    zxv_concat(zxv_string("Platform service unavailable: "), op));
}

static zx_value host_sync(zx_value op, zx_value args) {
  zx_value response = host_reply(op, args), error = u_get(response, "error");
  if (!u_is_undefined(error)) {
    zxv_throw(zxv_error(error));
  }
  return u_get(response, "value");
}

static zx_value host_finish(zx_value state, zx_value reply);

static zx_value host_poll(zx_value state, zx_value ignored) {
  (void)ignored;
  return host_finish(state,
                     host_reply(zxv_string("poll"), zxv_list(u_get(state, "id"))));
}

static zx_value host_finish(zx_value state, zx_value reply) {
  zx_value id = u_get(reply, "pending"), error = u_get(reply, "error");
  if (!u_is_undefined(id)) {
    u_set(state, "id", id);
    after_delay(80, host_poll, state);
  } else if (!u_is_undefined(error)) {
    zxv_awaitable_settle(u_get(state, "result"), zxv_error(error), 1);
  } else {
    zxv_awaitable_settle(u_get(state, "result"), u_get(reply, "value"), 0);
  }
  return zxv_undefined();
}

static zx_value host_async(zx_value op, zx_value args) {
  zx_value result = zxv_awaitable_new();
  host_finish(zxv_record("result", result), host_reply(op, args));
  return result;
}

static zx_value host_method(const char *name) {
  return zxv_bind(host_sync, zxv_string(name));
}

static zx_value async_method(const char *name) {
  return zxv_bind(host_async, zxv_string(name));
}

static zx_value alert_selected(zx_value original, zx_value choice) {
  int index = (int)u_value_number(choice);
  zx_value buttons = u_at(original, 2);
  zx_value source = index < 0             ? u_at(original, 3)
                    : is_nothing(buttons) ? buttons
                                          : u_at(buttons, index),
           callback = u_is_object(source)
                          ? u_get(source, index < 0 ? "onDismiss" : "onPress")
                          : zxv_undefined();
  if (u_is_function(callback)) {
    zxv_call0(callback);
  }
  return zxv_undefined();
}

static zx_value permission_ask(const char *name, zx_value args) {
  return ask_module("PermissionsAndroid", name, args);
}

static zx_value permission_check(zx_value permission) {
  return permission_ask("checkPermission", zxv_list(permission));
}

static zx_value permission_list(zx_value permissions) {
  return permission_ask("requestMultiplePermissions", zxv_list(permissions));
}

static zx_value permission_settled(zx_value answer, zx_value status) {
  zxv_awaitable_settle(answer, status, 0);
  return zxv_undefined();
}

/* The user has read why the app asks, and now decides. */
static zx_value permission_read(zx_value state, zx_value args) {
  (void)args;
  on_value(permission_ask("requestPermission", zxv_list(u_get(state, "permission"))),
           permission_settled, u_get(state, "answer"));
  return zxv_undefined();
}

static zx_value permission_unread(zx_value state, zx_value args) {
  (void)args;
  zxv_awaitable_settle(u_get(state, "answer"),
                       zxv_error(zxv_string("Error showing rationale")), 1);
  return zxv_undefined();
}

static zx_value permission_explain(zx_value state, zx_value shows) {
  if (!zxv_truth(shows)) {
    return permission_read(state, zxv_undefined());
  }
  zx_value options = zxv_object();
  merge(options, u_get(state, "why"));
  ask_module("DialogManagerAndroid", "showAlert",
             zxv_list(options, zxv_bind(permission_unread, state),
                      zxv_bind(permission_read, state)));
  return zxv_undefined();
}

/* Android says whether the user should first read WHY. */
static zx_value permission_request(zx_value permission, zx_value why) {
  zx_value asked = zxv_list(permission);
  if (!zxv_truth(why)) {
    return permission_ask("requestPermission", asked);
  }
  zx_value answer = zxv_awaitable_new();
  on_value(permission_ask("shouldShowRequestPermissionRationale", asked),
           permission_explain,
           zxv_record("answer", answer, "permission", permission, "why", why));
  return answer;
}

static zx_value permission_told(zx_value answer, zx_value status) {
  return permission_settled(answer, zxv_boolean(u_is(status, "granted")));
}

static zx_value permission_failed(zx_value answer, zx_value error) {
  zxv_awaitable_settle(answer, error, 1);
  return zxv_undefined();
}

/* The old name only tells whether the user agreed. */
static zx_value permission_asked(zx_value permission, zx_value why) {
  zx_value answer = zxv_awaitable_new();
  zxv_awaitable_react(permission_request(permission, why),
                      zxv_callback(permission_told), zxv_callback(permission_failed),
                      answer);
  return answer;
}

static zx_value open_alert(zx_value title, zx_value message, zx_value labels,
                           int cancelable, zx_value args);

static zx_value show_alert(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value buttons = u_at(args, 2), labels = zxv_array();
  for (size_t i = 0; i < u_length(buttons) && i < 3; i++) {
    zx_value label = u_get(u_at(buttons, i), "text");
    int last = i == 2 || i + 1 == u_length(buttons);
    u_push(labels, zxv_truth(label) ? label : zxv_string(last ? "OK" : ""));
  }
  if (is_nothing(buttons)) {
    u_push(labels, zxv_string("OK"));
  }
  zx_value title = u_at(args, 0), message = u_at(args, 1), options = u_at(args, 3);
  title = zxv_is_string(title) ? title : zxv_string("");
  message = zxv_is_string(message) ? message : zxv_string("");
  int cancelable = u_is_object(options) && zxv_truth(u_get(options, "cancelable"));
  if (!zxv_truth(android_host)) {
    return open_alert(title, message, labels, cancelable, args);
  }
  zx_value payload = zxv_list(title, message, labels, zxv_boolean(cancelable));
  zx_value result = host_async(zxv_string("alert"), payload);
  on_value(result, alert_selected, args);
  return zxv_undefined();
}

/* Only iOS has a text prompt. React Native ignores the call elsewhere. */
static zx_value alert_prompt(void) {
  return zxv_undefined();
}

/* Device notifications carry the last reported keyboard position. The
 * Android host also supplies a synchronous position before the first event. */
static zx_value reported_keyboard;

static zx_value keyboard_shown(zx_value event) {
  reported_keyboard = u_get(event, "endCoordinates");
  return zxv_undefined();
}

static zx_value keyboard_hidden(zx_value event) {
  (void)event;
  reported_keyboard = zxv_undefined();
  return zxv_undefined();
}

static zx_value keyboard_metrics(void) {
  if (u_is_object(reported_keyboard)) {
    return reported_keyboard;
  }
  zx_value metrics = host_sync(zxv_string("keyboard"), zxv_array());
  return u_is_null(metrics) ? zxv_undefined() : metrics;
}

static zx_value keyboard_visible(void) {
  return zxv_boolean(!u_is_undefined(keyboard_metrics()));
}

static zx_value color_scheme(void) {
  return host_sync(zxv_string("getColorScheme"), zxv_array());
}

/* The platform reports this state only on request. While something listens, the
 * frames of the mounted root sample it. Subscribers to the same state share one
 * request, and a sample without a change never renders. */
static zx_value observers, observed, watch_system;

static zx_value observe_frame(zx_value time) {
  double now = u_value_number(time), next = 9007199254740991.0;
  zx_value entries = observers;
  observed = zxv_object();
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value state = u_at(entries, i);
    if (!u_is_function(u_get(state, "listener"))) {
      continue;
    }
    if (u_num(state, "due") <= now) {
      u_number(state, "due", now + u_num(state, "period"));
      zxv_call1(u_get(state, "sample"), state);
    }
    next = u_min(next, u_num(state, "due"));
  }
  return zxv_number(next);
}

static zx_value end_observation(zx_value state, zx_value ignored) {
  (void)ignored;
  zx_value keep = zxv_array();
  zx_value registration = u_get(state, "keyboardRegistration");
  if (u_is_object(registration)) {
    zxv_method0(registration, "remove");
    u_set(state, "keyboardRegistration", zxv_undefined());
  }
  u_set(state, "listener", zxv_undefined());
  for (size_t i = 0; i < u_length(observers); i++) {
    if (!zxv_equal(u_at(observers, i), state)) {
      u_push(keep, u_at(observers, i));
    }
  }
  observers = keep;
  if (!u_length(keep)) {
    zxv_call1(watch_system, zxv_undefined());
  }
  return zxv_undefined();
}

/* STATE holds the listener until its observation ends. */
static zx_value observe(zx_value state, zx_value sample, double period) {
  u_set(state, "sample", sample);
  u_number(state, "period", period);
  u_number(state, "due", 0);
  u_push(observers, state);
  zxv_call1(watch_system, zxv_callback(observe_frame));
  return zxv_record("remove", zxv_bind(end_observation, state));
}

/* An observed state rarely changes, so compare Android's answer before reading it. */
static int same_answer(zx_value state) {
  if (!zxv_truth(android_host)) {
    return 0;
  }
  zx_value request = u_get(state, "request"), answer = zxv_get(observed, request);
  if (u_is_undefined(answer)) {
    answer = host_answer(request);
    zxv_set(observed, request, answer);
  }
  if (!u_is_undefined(answer) && zxv_equal(answer, u_get(state, "answer"))) {
    return 1;
  }
  u_set(state, "answer", answer);
  return 0;
}

static zx_value sample_system(zx_value state) {
  if (same_answer(state)) {
    return zxv_undefined();
  }
  zx_value listener = u_get(state, "listener"), op = u_get(state, "op"),
           value = zxv_get(observed, op);
  if (u_is_undefined(value)) {
    value = host_sync(op, zxv_array());
    zxv_set(observed, op, value);
  }
  zx_value previous = u_get(state, "previous");
  u_set(state, "previous", value);
  if (u_is(op, "keyboard")) {
    int hide = u_is_null(value);
    if (hide != u_is_null(previous) &&
        u_is(u_get(state, "event"), hide ? "keyboardDidHide" : "keyboardDidShow")) {
      zx_value end = value;
      if (hide) {
        end = zxv_record("screenX", zxv_number(0), "screenY",
                         u_get(window_size(), "height"), "width",
                         u_get(previous, "width"), "height", zxv_number(0));
      }
      zxv_call1(listener, zxv_record("endCoordinates", end, "duration", zxv_number(0),
                                     "easing", zxv_string("keyboard")));
    }
  } else if (!zxv_equal(value, previous)) {
    zxv_call1(listener,
              u_is(op, "getColorScheme") ? zxv_record("colorScheme", value) : value);
  }
  return zxv_undefined();
}

static zx_value observe_system(zx_value op, zx_value args) {
  zx_value event = u_at(args, 0), listener = u_at(args, 1);
  if (u_is(op, "getColorScheme")) {
    listener = event;
  }
  zx_value state =
      zxv_record("op", op, "event", event, "listener", listener, "previous",
                 host_sync(op, zxv_array()), "request",
                 zxv_json_stringify(zxv_record("op", op, "args", zxv_array())));
  if (u_is(op, "keyboard")) {
    u_set(state, "keyboardRegistration",
          zxv_method2(system_events, "addListener", event, listener));
  }
  return observe(state, zxv_callback(sample_system), u_is(op, "keyboard") ? 120 : 500);
}

static zx_value nothing(void) {
  return zxv_undefined();
}

static zx_value accessibility_changed(zx_value event, zx_value args) {
  return zxv_method2(system_events, "emit", event, u_at(args, 0));
}

static zx_value accessibility_remove(zx_value binding, zx_value ignored) {
  (void)ignored;
  zx_value subscription = u_get(binding, "subscription"),
           watch = u_get(binding, "watch");
  if (u_is_object(subscription)) {
    u_set(binding, "subscription", zxv_undefined());
    zxv_method0(subscription, "remove");
    u_number(watch, "listeners", u_num(watch, "listeners") - 1);
    if (!u_num(watch, "listeners")) {
      zxv_method0(u_get(watch, "observation"), "remove");
    }
  }
  return zxv_undefined();
}

/* Listeners for one setting share one observation, which reports each change once. */
static zx_value accessibility_watches;

static zx_value accessibility_add(zx_value name, zx_value handler) {
  static const char *const events[][3] = {
      {"change", "touchExplorationDidChange", "isScreenReaderEnabled"},
      {"screenReaderChanged", "touchExplorationDidChange", "isScreenReaderEnabled"},
      {"reduceMotionChanged", "reduceMotionDidChange", "isReduceMotionEnabled"},
      {"highTextContrastChanged", "highTextContrastDidChange",
       "isHighTextContrastEnabled"},
      {"accessibilityServiceChanged", "accessibilityServiceDidChange",
       "isAccessibilityServiceEnabled"},
      {"invertColorsChanged", "invertColorDidChange", "isInvertColorsEnabled"},
      {"grayscaleChanged", "grayscaleModeDidChange", "isGrayscaleEnabled"}};
  for (size_t i = 0; i < u_count(events); i++) {
    if (!u_is(name, events[i][0])) {
      continue;
    }
    zx_value event = zxv_string(events[i][1]);
    zx_value subscription = zxv_method2(system_events, "addListener", event, handler);
    zx_value watch = zxv_get(accessibility_watches, event);
    if (u_is_undefined(watch)) {
      watch = zxv_record("listeners", zxv_number(0));
      zxv_set(accessibility_watches, event, watch);
    }
    if (!u_num(watch, "listeners")) {
      zx_value changed = zxv_bind(accessibility_changed, event);
      u_set(watch, "observation",
            observe_system(zxv_string(events[i][2]), zxv_list(event, changed)));
    }
    u_number(watch, "listeners", u_num(watch, "listeners") + 1);
    return zxv_record(
        "remove", zxv_bind(accessibility_remove,
                           zxv_record("subscription", subscription, "watch", watch)));
  }
  /* React Native ignores the events that this platform does not have. */
  return zxv_record("remove", zxv_callback(nothing));
}

/* Stop every keyboard subscription, or those for EVENT. */
static zx_value keyboard_remove(zx_value event) {
  zx_value entries = observers;
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value state = u_at(entries, i);
    if (u_is(u_get(state, "op"), "keyboard") &&
        (!zxv_is_string(event) || zxv_equal(u_get(state, "event"), event))) {
      end_observation(state, zxv_undefined());
    }
  }
  if (zxv_is_string(event)) {
    zxv_method1(system_events, "removeAllListeners", event);
  }
  return zxv_undefined();
}

static zx_value keyboard_layout(zx_value event) {
  double duration = u_num(event, "duration");
  zx_value easing = u_get(event, "easing");
  if (!zxv_is_string(easing) ||
      u_is_undefined(zxv_get(u_get(layout_api, "Types"), easing))) {
    easing = zxv_string("keyboard");
  }
  if (duration) {
    zx_value phase = zxv_record("duration", zxv_number(duration), "type", easing);
    zxv_call(u_get(layout_api, "configureNext"),
             zxv_list(zxv_record("duration", zxv_number(duration), "update", phase)));
  }
  return zxv_undefined();
}

static void require_true(int valid, const char *message) {
  if (!valid) {
    zxv_throw(zxv_error(zxv_string(message)));
  }
}

static zx_value vibrate(zx_value pattern, zx_value repeat) {
  if (u_is_undefined(pattern)) {
    pattern = zxv_number(400);
  }
  require_true(zxv_is_number(pattern) || zxv_is_array(pattern),
               "Vibration pattern should be a number or array");
  return host_sync(zxv_string("vibrate"),
                   zxv_list(pattern, zxv_boolean(zxv_truth(repeat))));
}

/* Android doesn't tell which application took it. */
static zx_value shared(zx_value answer, zx_value result) {
  zx_value told = zxv_record("activityType", zxv_null());
  merge(told, result);
  zxv_awaitable_settle(answer, told, 0);
  return zxv_undefined();
}

static zx_value unshared(zx_value answer, zx_value error) {
  zxv_awaitable_settle(answer, error, 1);
  return zxv_undefined();
}

static zx_value share_content(zx_value sheet, zx_value options) {
  require_true(u_is_object(sheet), "Content to share must be a valid object");
  require_true(zxv_is_string(u_get(sheet, "url")) ||
                   zxv_is_string(u_get(sheet, "message")),
               "At least one of URL or message is required");
  if (u_is_undefined(options)) {
    options = zxv_object();
  }
  require_true(u_is_object(options), "Options must be a valid object");
  zx_value title = u_get(sheet, "title"), message = u_get(sheet, "message");
  require_true(is_nothing(title) || zxv_is_string(title),
               "Invalid title: title should be a string.");
  zx_value content = zxv_record("title", title, "message",
                                zxv_is_string(message) ? message : zxv_undefined());
  zx_value answer = zxv_awaitable_new();
  zxv_awaitable_react(ask_module("ShareModule", "share",
                                 zxv_list(content, u_get(options, "dialogTitle"))),
                      zxv_callback(shared), zxv_callback(unshared), answer);
  return answer;
}

static zx_value open_settings(void) {
  return ask_module("IntentAndroid", "openSettings", zxv_array());
}

static zx_value send_intent(zx_value action, zx_value extras) {
  return ask_module("IntentAndroid", "sendIntent", zxv_list(action, extras));
}

static zx_value exit_app(void) {
  return ask_module("DeviceEventManager", "invokeDefaultBackPressHandler", zxv_array());
}

/* Check the address before the platform sees it. */
static zx_value link_url(zx_value op, zx_value args) {
  zx_value url = u_at(args, 0);
  if (!zxv_is_string(url)) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Invalid URL: should be a string. Was: "),
                                   zxv_to_string(url))));
  }
  require_true(u_length(url) > 0, "Invalid URL: cannot be empty");
  return zxv_call(zxv_get(u_get(native_modules, "IntentAndroid"), op), args);
}

static zx_value scheme_changed(zx_value setter, zx_value args) {
  return zxv_call1(setter, u_get(u_at(args, 0), "colorScheme"));
}

static zx_value subscribe_scheme(zx_value setter, zx_value ignored) {
  (void)ignored;
  zx_value handler = zxv_bind(scheme_changed, setter);
  zx_value sub = observe_system(zxv_string("getColorScheme"), zxv_list(handler));
  return u_get(sub, "remove");
}

static zx_value use_color_scheme(void) {
  zx_value state = zxv_call1(state_hook, zxv_callback(color_scheme));
  zxv_call2(system_effect, zxv_bind(subscribe_scheme, u_at(state, 1)), zxv_array());
  return u_at(state, 0);
}

static zx_value permission_names(void) {
  zx_value names = zxv_object();
  u_set(names, "READ_CALENDAR", zxv_string("android.permission.READ_CALENDAR"));
  u_set(names, "WRITE_CALENDAR", zxv_string("android.permission.WRITE_CALENDAR"));
  u_set(names, "CAMERA", zxv_string("android.permission.CAMERA"));
  u_set(names, "READ_CONTACTS", zxv_string("android.permission.READ_CONTACTS"));
  u_set(names, "WRITE_CONTACTS", zxv_string("android.permission.WRITE_CONTACTS"));
  u_set(names, "GET_ACCOUNTS", zxv_string("android.permission.GET_ACCOUNTS"));
  u_set(names, "ACCESS_FINE_LOCATION",
        zxv_string("android.permission.ACCESS_FINE_LOCATION"));
  u_set(names, "ACCESS_COARSE_LOCATION",
        zxv_string("android.permission.ACCESS_COARSE_LOCATION"));
  u_set(names, "ACCESS_BACKGROUND_LOCATION",
        zxv_string("android.permission.ACCESS_BACKGROUND_LOCATION"));
  u_set(names, "RECORD_AUDIO", zxv_string("android.permission.RECORD_AUDIO"));
  u_set(names, "READ_PHONE_STATE", zxv_string("android.permission.READ_PHONE_STATE"));
  u_set(names, "CALL_PHONE", zxv_string("android.permission.CALL_PHONE"));
  u_set(names, "READ_CALL_LOG", zxv_string("android.permission.READ_CALL_LOG"));
  u_set(names, "WRITE_CALL_LOG", zxv_string("android.permission.WRITE_CALL_LOG"));
  u_set(names, "ADD_VOICEMAIL",
        zxv_string("com.android.voicemail.permission.ADD_VOICEMAIL"));
  u_set(names, "READ_VOICEMAIL",
        zxv_string("com.android.voicemail.permission.READ_VOICEMAIL"));
  u_set(names, "WRITE_VOICEMAIL",
        zxv_string("com.android.voicemail.permission.WRITE_VOICEMAIL"));
  u_set(names, "USE_SIP", zxv_string("android.permission.USE_SIP"));
  u_set(names, "PROCESS_OUTGOING_CALLS",
        zxv_string("android.permission.PROCESS_OUTGOING_CALLS"));
  u_set(names, "BODY_SENSORS", zxv_string("android.permission.BODY_SENSORS"));
  u_set(names, "BODY_SENSORS_BACKGROUND",
        zxv_string("android.permission.BODY_SENSORS_BACKGROUND"));
  u_set(names, "SEND_SMS", zxv_string("android.permission.SEND_SMS"));
  u_set(names, "RECEIVE_SMS", zxv_string("android.permission.RECEIVE_SMS"));
  u_set(names, "READ_SMS", zxv_string("android.permission.READ_SMS"));
  u_set(names, "RECEIVE_WAP_PUSH", zxv_string("android.permission.RECEIVE_WAP_PUSH"));
  u_set(names, "RECEIVE_MMS", zxv_string("android.permission.RECEIVE_MMS"));
  u_set(names, "READ_EXTERNAL_STORAGE",
        zxv_string("android.permission.READ_EXTERNAL_STORAGE"));
  u_set(names, "READ_MEDIA_IMAGES", zxv_string("android.permission.READ_MEDIA_IMAGES"));
  u_set(names, "READ_MEDIA_VIDEO", zxv_string("android.permission.READ_MEDIA_VIDEO"));
  u_set(names, "READ_MEDIA_AUDIO", zxv_string("android.permission.READ_MEDIA_AUDIO"));
  u_set(names, "READ_MEDIA_VISUAL_USER_SELECTED",
        zxv_string("android.permission.READ_MEDIA_VISUAL_USER_SELECTED"));
  u_set(names, "WRITE_EXTERNAL_STORAGE",
        zxv_string("android.permission.WRITE_EXTERNAL_STORAGE"));
  u_set(names, "BLUETOOTH_CONNECT", zxv_string("android.permission.BLUETOOTH_CONNECT"));
  u_set(names, "BLUETOOTH_SCAN", zxv_string("android.permission.BLUETOOTH_SCAN"));
  u_set(names, "BLUETOOTH_ADVERTISE",
        zxv_string("android.permission.BLUETOOTH_ADVERTISE"));
  u_set(names, "ACCESS_MEDIA_LOCATION",
        zxv_string("android.permission.ACCESS_MEDIA_LOCATION"));
  u_set(names, "ACCEPT_HANDOVER", zxv_string("android.permission.ACCEPT_HANDOVER"));
  u_set(names, "ACTIVITY_RECOGNITION",
        zxv_string("android.permission.ACTIVITY_RECOGNITION"));
  u_set(names, "ANSWER_PHONE_CALLS",
        zxv_string("android.permission.ANSWER_PHONE_CALLS"));
  u_set(names, "READ_PHONE_NUMBERS",
        zxv_string("android.permission.READ_PHONE_NUMBERS"));
  u_set(names, "UWB_RANGING", zxv_string("android.permission.UWB_RANGING"));
  u_set(names, "POST_NOTIFICATIONS",
        zxv_string("android.permission.POST_NOTIFICATIONS"));
  u_set(names, "NEARBY_WIFI_DEVICES",
        zxv_string("android.permission.NEARBY_WIFI_DEVICES"));
  u_set(names, "ACCESS_LOCAL_NETWORK",
        zxv_string("android.permission.ACCESS_LOCAL_NETWORK"));
  return names;
}

/* window-state.c hears of the changes. Here they get React Native's names. */
static zx_value read_window, listen_window;
static int window_heard;

static zx_value window_changed(zx_value state) {
  if (u_is(state, "focus") || u_is(state, "blur")) {
    return zxv_method2(system_events, "emit", zxv_string("appStateFocusChange"),
                       zxv_boolean(u_is(state, "focus")));
  }
  return zxv_method2(system_events, "emit", zxv_string("appStateDidChange"),
                     zxv_record("app_state", state));
}

/* React Native on Android tells of "active" once more, soon after the first use of
 * AppState, if the app is in front then. */
static zx_value window_told(zx_value state, zx_value value) {
  (void)state, (void)value;
  zx_value now = zxv_call0(read_window);
  return u_is(now, "active") ? window_changed(now) : zxv_undefined();
}

static zx_value current_state(void) {
  if (!window_heard) {
    window_heard = 1;
    zxv_call1(listen_window, zxv_callback(window_changed));
    if (zxv_truth(android_host)) {
      after_delay(0, window_told, zxv_null());
    }
  }
  return zxv_call0(read_window);
}

static zx_value lifecycle_remove(zx_value binding, zx_value ignored) {
  (void)ignored;
  zx_value subscription = u_get(binding, "subscription");
  if (u_is_object(subscription)) {
    u_set(binding, "subscription", zxv_undefined());
    zxv_method0(subscription, "remove");
  }
  return zxv_undefined();
}

static zx_value lifecycle_call(zx_value listener, zx_value args) {
  zx_value name = u_get(listener, "name"), handler = u_get(listener, "handler");
  zx_value value = u_at(args, 0);
  if (u_is(name, "change")) {
    zxv_call1(handler, u_get(value, "app_state"));
  } else if (zxv_truth(value) == u_is(name, "focus")) {
    call_listener(handler, zxv_array());
  }
  return zxv_undefined();
}

static zx_value lifecycle_add(zx_value name, zx_value handler) {
  const char *event = NULL;
  if (u_is(name, "change")) {
    event = "appStateDidChange";
  } else if (u_is(name, "focus") || u_is(name, "blur")) {
    event = "appStateFocusChange";
  } else if (!u_is(name, "memoryWarning")) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Trying to subscribe to unknown event: "),
                                   zxv_to_string(name))));
  }
  if (event) {
    handler = zxv_bind(lifecycle_call, zxv_record("name", name, "handler", handler));
  } else {
    event = "memoryWarning";
  }
  zx_value subscription =
      zxv_method2(system_events, "addListener", zxv_string(event), handler);
  current_state();
  return zxv_record(
      "remove", zxv_bind(lifecycle_remove, zxv_record("subscription", subscription)));
}

static zx_value app_state(void) {
  zx_value api = zxv_record("addEventListener", zxv_callback(lifecycle_add),
                            "isAvailable", zxv_boolean(1));
  zxv_define_property(api, zxv_string("currentState"),
                      zxv_record("get", zxv_callback(current_state)));
  return api;
}

static zx_value direction_constants(void) {
  return zxv_record(
      "isRTL", host_sync(zxv_string("isRTL"), zxv_array()), "doLeftAndRightSwapInRTL",
      host_sync(zxv_string("doLeftAndRightSwapInRTL"), zxv_array()), "localeIdentifier",
      host_sync(zxv_string("localeIdentifier"), zxv_array()));
}

/* The host keeps one direction until the program starts again. */
static void read_direction(void) {
  static int known;
  if (!known) {
    known = 1;
    zx_value none = zxv_array();
    runs_rtl = zxv_truth(host_sync(zxv_string("isRTL"), none));
    swapped_sides =
        runs_rtl && zxv_truth(host_sync(zxv_string("doLeftAndRightSwapInRTL"), none));
  }
}

static zx_value direction_manager(void) {
  zx_value api = zxv_record("allowRTL", host_method("allowRTL"), "forceRTL",
                            host_method("forceRTL"), "swapLeftAndRightInRTL",
                            host_method("swapLeftAndRightInRTL"), "getConstants",
                            zxv_callback(direction_constants));
  zxv_define_property(api, zxv_string("isRTL"),
                      zxv_record("get", host_method("isRTL")));
  zxv_define_property(api, zxv_string("doLeftAndRightSwapInRTL"),
                      zxv_record("get", host_method("doLeftAndRightSwapInRTL")));
  return api;
}

/* A menu owns a snapshot of its callbacks until the native dialog resolves.
 * Re-registering a title replaces its handler for subsequent menus. */
static zx_value developer_items;

static zx_value developer_item(zx_value title, zx_value handler) {
  if (zxv_truth(android_host) && zxv_truth(u_get(system_info(), "debuggable"))) {
    zxv_set(developer_items, title, handler);
  }
  return zxv_undefined();
}

static zx_value developer_reload(zx_value reason) {
  if (zxv_truth(android_host) && zxv_truth(u_get(system_info(), "debuggable"))) {
    host_sync(zxv_string("reload"), zxv_list(reason));
  }
  return zxv_undefined();
}

static zx_value developer_selected(zx_value actions, zx_value choice) {
  int index = (int)u_value_number(choice);
  if (!index) {
    return developer_reload(zxv_undefined());
  }
  if (index > 0 && (size_t)index <= u_length(actions)) {
    zxv_call0(u_at(actions, index - 1));
  }
  return zxv_undefined();
}

static zx_value developer_menu(void) {
  if (zxv_truth(android_host) && zxv_truth(u_get(system_info(), "debuggable"))) {
    zx_value labels = zxv_keys(developer_items), actions = zxv_array();
    for (size_t i = 0; i < u_length(labels); i++) {
      u_push(actions, zxv_get(developer_items, u_at(labels, i)));
    }
    on_value(host_async(zxv_string("devMenu"), labels), developer_selected, actions);
  }
  return zxv_undefined();
}
