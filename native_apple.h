/* Apple-specific data adapters. Native work goes to the embedding host's
 * registered manager. No other platform service can perform those operations. */
static zx_value apple_events, notification_subscriptions, preference_state;

static zx_value sheet_manager(void) {
  zx_value manager = lookup(zxv_string("ActionSheetManager"));
  require_true(u_is_object(manager), "ActionSheetManager doesn't exist");
  return manager;
}

static zx_value action_sheet(zx_value method, zx_value args) {
  if (u_is(method, "dismissActionSheet")) {
    return zxv_method0(sheet_manager(), "dismissActionSheet");
  }
  zx_value input = u_at(args, 0), options = zxv_object();
  int share = u_is(method, "showShareActionSheetWithOptions");
  require_true(u_is_object(input), "Options must be a valid object");
  require_true(u_is_function(u_at(args, 1)),
               share ? "Must provide a valid failureCallback"
                     : "Must provide a valid callback");
  require_true(!share || u_is_function(u_at(args, 2)),
               "Must provide a valid successCallback");
  zx_value manager = sheet_manager();
  zx_value keys = zxv_keys(input);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(input, key);
    if (u_is(key, "destructiveButtonIndex")) {
      continue;
    }
    if (u_is(key, "tintColor") || u_is(key, "cancelButtonTintColor") ||
        u_is(key, "disabledButtonTintColor")) {
      value = process_color(value);
    }
    zxv_set(options, key, value);
  }
  if (!share) {
    zx_value index = u_get(input, "destructiveButtonIndex");
    u_set(options, "destructiveButtonIndices",
          zxv_is_array(index)    ? index
          : zxv_is_number(index) ? zxv_list(index)
                                 : zxv_null());
  }
  return zxv_call(zxv_get(manager, method),
                  share ? zxv_list(options, u_at(args, 1), u_at(args, 2))
                        : zxv_list(options, u_at(args, 1)));
}

static zx_value sheet_api(void) {
  zx_value api = zxv_object();
  const char *methods[] = {"showActionSheetWithOptions",
                           "showShareActionSheetWithOptions", "dismissActionSheet"};
  for (size_t i = 0; i < u_count(methods); i++) {
    u_set(api, methods[i], zxv_bind(action_sheet, zxv_string(methods[i])));
  }
  return api;
}

static zx_value dynamic_color(zx_value tuple) {
  if (!u_is(u_get(system_info(), "os"), "ios")) {
    zxv_throw(
        zxv_error(zxv_string("DynamicColorIOS is not available on this platform.")));
    return zxv_undefined();
  }
  return zxv_record("dynamic",
                    zxv_record("light", u_get(tuple, "light"), "dark",
                               u_get(tuple, "dark"), "highContrastLight",
                               u_get(tuple, "highContrastLight"), "highContrastDark",
                               u_get(tuple, "highContrastDark")));
}

static zx_value input_accessory(zx_value props) {
  zx_value children = content(props);
  if (!u_length(children)) {
    return zxv_null();
  }
  zx_value component = lookup(zxv_string("RCTInputAccessoryView"));
  if (!u_is_function(component)) {
    log_show(zxv_string("warn"),
             zxv_string("<InputAccessoryView> is only supported on iOS."));
    return zxv_null();
  }
  zx_value input = zxv_object();
  merge(input, props);
  u_set(
      input, "style",
      zxv_list(u_read(props, "style"), zxv_record("position", zxv_string("absolute"))));
  zx_value style =
      zxv_record("flex", zxv_number(1), "width", u_get(window_size(), "width"));
  u_set(input, "children",
        u_children(safe_area(zxv_record("style", style, "children", children))));
  return zxv_call1(component, input);
}

static zx_value preferences_updated(zx_value changes) {
  zx_value values = u_get(preference_state, "values"), keys = zxv_keys(changes),
           watchers = u_get(preference_state, "watchers");
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), next = zxv_get(changes, key);
    if (zxv_equal(next, zxv_get(values, key))) {
      continue;
    }
    zxv_set(values, key, next);
    size_t count = u_length(watchers);
    for (size_t j = 0; j < count; j++) {
      zx_value entry = u_at(watchers, j);
      if (u_is_object(entry) &&
          u_value_number(zxv_method1(u_get(entry, "keys"), "indexOf", key)) >= 0) {
        zxv_call0(u_get(entry, "notify"));
      }
    }
  }
  return zxv_undefined();
}

static zx_value preference_values(void) {
  if (!u_is_object(u_get(preference_state, "values"))) {
    zx_value manager = require_module(zxv_string("SettingsManager"));
    zx_value values = u_get(zxv_method0(manager, "getConstants"), "settings");
    if (!u_is_object(values)) {
      zxv_throw(zxv_error(zxv_string("SettingsManager did not return settings")));
    }
    u_set(preference_state, "values", values);
    zxv_method2(apple_events, "addListener", zxv_string("settingsUpdated"),
                zxv_callback(preferences_updated));
  }
  return u_get(preference_state, "values");
}

/* Settings are an iOS service. React Native answers with nothing elsewhere. */
static int preferences_exist(void) {
  return u_is_object(lookup(zxv_string("SettingsManager")));
}

static zx_value preference_get(zx_value key) {
  if (!preferences_exist()) {
    return zxv_null();
  }
  return zxv_get(preference_values(), key);
}

static zx_value preference_set(zx_value changes) {
  if (!preferences_exist()) {
    return zxv_undefined();
  }
  zx_value values = preference_values();
  zxv_method1(require_module(zxv_string("SettingsManager")), "setValues", changes);
  merge(values, changes);
  return zxv_undefined();
}

static zx_value preference_watch(zx_value keys, zx_value notify) {
  if (!preferences_exist()) {
    return zxv_number(-1);
  }
  preference_values();
  zx_value watchers = u_get(preference_state, "watchers"),
           id = zxv_number(u_length(watchers));
  if (zxv_is_string(keys)) {
    keys = zxv_list(keys);
  }
  if (!zxv_is_array(keys) || !u_is_function(notify)) {
    zxv_throw(zxv_error(zxv_string("Expected settings keys and a callback")));
  }
  u_push(watchers, zxv_record("keys", keys, "notify", notify));
  return id;
}

static zx_value preference_clear(zx_value id) {
  zx_value watchers = u_get(preference_state, "watchers");
  double index = u_value_number(id);
  if (index >= 0 && index < u_length(watchers) && floor(index) == index) {
    zxv_set(watchers, id, zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value preference_api(void) {
  preference_state = zxv_record("watchers", zxv_array());
  return zxv_record("get", zxv_callback(preference_get), "set",
                    zxv_callback(preference_set), "watchKeys",
                    zxv_callback(preference_watch), "clearWatch",
                    zxv_callback(preference_clear));
}

static zx_value notification_value(zx_value value, zx_value args) {
  (void)args;
  return value;
}

static zx_value notification_finish(zx_value token, zx_value args) {
  zx_value id = u_get(token, "id");
  if (zxv_truth(id)) {
    zx_value provider = require_module(zxv_string("PushNotificationManager"));
    u_set(token, "id", zxv_undefined());
    zxv_method2(provider, "onFinishRemoteNotification", id, u_at(args, 0));
  }
  return zxv_undefined();
}

static zx_value notification(zx_value payload) {
  if (!u_is_object(payload)) {
    return zxv_null();
  }
  int remote = zxv_truth(u_get(payload, "remote"));
  zx_value info = remote ? u_get(payload, "aps") : payload,
           data = u_get(payload, "userInfo"), result = zxv_object();
  if (remote) {
    data = zxv_object();
    zx_value keys = zxv_keys(payload);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      if (!u_is(key, "aps")) {
        zxv_set(data, key, zxv_get(payload, key));
      }
    }
  }
  const char *methods[] = {"getAlert",      "getMessage",  "getSound",
                           "getBadgeCount", "getCategory", "getContentAvailable",
                           "getThreadID"};
  const char *fields[] = {
      "alert", "alert", "sound", "badge", "category", "content-available", "thread-id"};
  const char *local[] = {"alertBody", "alertBody", "soundName",
                         "applicationIconBadgeNumber", "category"};
  for (size_t i = 0; i < u_count(methods); i++) {
    zx_value value = remote && u_is_object(info)     ? u_get(info, fields[i])
                     : !remote && i < u_count(local) ? u_get(info, local[i])
                                                     : zxv_undefined();
    u_set(result, methods[i], zxv_bind(notification_value, value));
  }
  u_set(result, "getData", zxv_bind(notification_value, data));
  u_set(result, "finish",
        zxv_bind(notification_finish,
                 zxv_record("id", remote ? u_get(payload, "notificationId")
                                         : zxv_undefined())));
  return result;
}

static zx_value notification_event(zx_value entry, zx_value args) {
  zx_value type = u_get(entry, "type"), data = u_at(args, 0);
  if (u_is(type, "register")) {
    data = u_get(data, "deviceToken");
  } else if (!u_is(type, "registrationError")) {
    data = notification(data);
  }
  return zxv_call1(u_get(entry, "handler"), data);
}

static zx_value notification_remove(zx_value type) {
  zx_value subscription = zxv_get(notification_subscriptions, type);
  if (u_is_object(subscription)) {
    zxv_method0(subscription, "remove");
    zxv_set(notification_subscriptions, type, zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value notification_listen(zx_value type, zx_value handler) {
  const char *names[] = {"register", "registrationError", "notification",
                         "localNotification"};
  const char *events[] = {"remoteNotificationsRegistered",
                          "remoteNotificationRegistrationError",
                          "remoteNotificationReceived", "localNotificationReceived"};
  for (size_t i = 0; i < u_count(names); i++) {
    if (!u_is(type, names[i])) {
      continue;
    }
    notification_remove(type);
    zx_value bus = new_native_emitter(
        apple_events, zxv_list(lookup(zxv_string("PushNotificationManager"))));
    zx_value fn =
        zxv_bind(notification_event, zxv_record("type", type, "handler", handler));
    zxv_set(notification_subscriptions, type,
            zxv_method2(bus, "addListener", zxv_string(events[i]), fn));
    return zxv_undefined();
  }
  zxv_throw(zxv_error(zxv_string("Invalid push notification event")));
  return zxv_undefined();
}

static zx_value first_notification(zx_value first, zx_value payload) {
  zxv_awaitable_settle(first, notification(payload), 0);
  return zxv_undefined();
}

static zx_value no_notification(zx_value first, zx_value error) {
  zxv_awaitable_settle(first, error, 1);
  return zxv_undefined();
}

static zx_value notification_call(zx_value method, zx_value args) {
  zx_value manager = require_module(zxv_string("PushNotificationManager"));
  if (u_is(method, "requestPermissions")) {
    zx_value requested = u_at(args, 0), permissions = zxv_object();
    const char *keys[] = {"alert", "badge", "sound"};
    for (size_t i = 0; i < u_count(keys); i++) {
      u_set(
          permissions, keys[i],
          zxv_boolean(!u_is_object(requested) || zxv_truth(u_get(requested, keys[i]))));
    }
    return zxv_method1(manager, "requestPermissions", permissions);
  }
  zx_value result = zxv_call(zxv_get(manager, method), args);
  if (!u_is(method, "getInitialNotification")) {
    return result;
  }
  zx_value first = zxv_awaitable_new();
  wait_for(result, zxv_callback(first_notification), zxv_callback(no_notification),
           first);
  return first;
}

static zx_value notification_api(void) {
  notification_subscriptions = zxv_object();
  zx_value api = zxv_callback(notification);
  u_set(api, "FetchResult",
        zxv_record("NewData", zxv_string("UIBackgroundFetchResultNewData"), "NoData",
                   zxv_string("UIBackgroundFetchResultNoData"), "ResultFailed",
                   zxv_string("UIBackgroundFetchResultFailed")));
  u_set(api, "addEventListener", zxv_callback(notification_listen));
  u_set(api, "removeEventListener", zxv_callback(notification_remove));
  const char *names[] = {"presentLocalNotification",
                         "scheduleLocalNotification",
                         "cancelAllLocalNotifications",
                         "removeAllDeliveredNotifications",
                         "getDeliveredNotifications",
                         "removeDeliveredNotifications",
                         "setApplicationIconBadgeNumber",
                         "getApplicationIconBadgeNumber",
                         "cancelLocalNotifications",
                         "getScheduledLocalNotifications",
                         "requestPermissions",
                         "abandonPermissions",
                         "checkPermissions",
                         "getInitialNotification",
                         "getAuthorizationStatus"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(api, names[i], zxv_bind(notification_call, zxv_string(names[i])));
  }
  return api;
}
