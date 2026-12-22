/* Android and desktop pointer packets use logical viewport coordinates. Keep
 * the responder lock across React refreshes until release or cancellation. */
static zx_value gesture_ref;

static zx_value responder_event(zx_value source, int finished) {
  zx_value touches = u_get(source, "touches"),
           changed = u_get(source, "changedTouches");
  if (zxv_is_array(touches) && u_length(changed)) {
    zx_value event = zxv_object(), now = zxv_number(zxv_now());
    for (size_t i = 0; i < u_length(touches); i++) {
      u_set(u_at(touches, i), "timestamp", now);
    }
    for (size_t i = 0; i < u_length(changed); i++) {
      u_set(u_at(changed, i), "timestamp", now);
    }
    merge(event, u_at(changed, 0));
    u_set(event, "touches", touches);
    u_set(event, "changedTouches", changed);
    return zxv_record("nativeEvent", event);
  }
  zx_value point =
      zxv_record("pageX", u_get(source, "clientX"), "pageY", u_get(source, "clientY"),
                 "timestamp", zxv_number(zxv_now()), "identifier", zxv_number(0));
  zx_value event = zxv_object();
  merge(event, point);
  u_set(event, "touches", finished ? zxv_array() : zxv_list(point));
  u_set(event, "changedTouches", zxv_list(point));
  return zxv_record("nativeEvent", event);
}

static zx_value call_responder(zx_value props, const char *name, zx_value event) {
  zx_value fn = u_get(props, name);
  return u_is_function(fn) ? zxv_call1(fn, event) : zxv_undefined();
}

static zx_value gesture_packet(zx_value binding, zx_value args) {
  zx_value props = u_get(binding, "props"), phase = u_get(binding, "phase"),
           lock = u_get(binding, "lock");
  int start = u_is(phase, "down"), move = u_is(phase, "move"),
      cancel = u_is(phase, "cancel");
  zx_value event = responder_event(u_at(args, 0), !start && !move);
  if (start) {
    u_set(lock, "down", zxv_boolean(1));
    u_set(lock, "granted", zxv_boolean(0));
  }
  if (!zxv_truth(u_get(lock, "down"))) {
    return zxv_undefined();
  }
  if ((start || move) && !zxv_truth(u_get(lock, "granted"))) {
    zx_value wants = call_responder(props,
                                    start ? "onStartShouldSetResponderCapture"
                                          : "onMoveShouldSetResponderCapture",
                                    event);
    if (!zxv_truth(wants)) {
      wants = call_responder(
          props, start ? "onStartShouldSetResponder" : "onMoveShouldSetResponder",
          event);
    }
    if (zxv_truth(wants)) {
      u_set(lock, "granted", zxv_boolean(1));
      call_responder(props, "onResponderGrant", event);
    }
  }
  if (!start && !move) {
    u_set(lock, "down", zxv_boolean(0));
  }
  if (!zxv_truth(u_get(lock, "granted"))) {
    return zxv_undefined();
  }
  zx_value touch_phase = u_get(u_at(args, 0), "touchPhase");
  if (move && zxv_is_number(touch_phase) && u_value_number(touch_phase) != 1) {
    return call_responder(
        props, u_value_number(touch_phase) == 0 ? "onResponderStart" : "onResponderEnd",
        event);
  }
  if (start || move) {
    return call_responder(props, start ? "onResponderStart" : "onResponderMove", event);
  }
  u_set(lock, "granted", zxv_boolean(0));
  call_responder(props, "onResponderEnd", event);
  return call_responder(props, cancel ? "onResponderTerminate" : "onResponderRelease",
                        event);
}

static zx_value responder_view(zx_value props) {
  zx_value lock = zxv_call1(gesture_ref, zxv_null()), out = attributes(props, BOX_VIEW);
  const char *names[] = {"onPointerDown", "onPointerMove", "onPointerUp",
                         "onPointerCancel"};
  const char *phases[] = {"down", "move", "up", "cancel"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(out, names[i],
          zxv_bind(gesture_packet, zxv_record("phase", zxv_string(phases[i]), "lock",
                                              lock, "props", props)));
  }
  return u_element(zxv_string("div"), out, content(props));
}

static zx_value gesture_view;

static zx_value native_view(zx_value props) {
  if (u_is_function(u_get(props, "onStartShouldSetResponder")) ||
      u_is_function(u_get(props, "onMoveShouldSetResponder")) ||
      u_is_function(u_get(props, "onStartShouldSetResponderCapture")) ||
      u_is_function(u_get(props, "onMoveShouldSetResponderCapture"))) {
    return zxv_call1(gesture_view, props);
  }
  return view(props);
}

static zx_value pan_packet(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), state = u_get(owner, "gesture"),
           kind = u_get(binding, "kind"), event = u_at(args, 0),
           point = u_get(event, "nativeEvent");
  double x = u_num(point, "pageX"), y = u_num(point, "pageY"),
         t = u_num(point, "timestamp");
  int start = u_is(kind, "onStartShouldSetPanResponderCapture") ||
              u_is(kind, "onStartShouldSetPanResponder");
  int move = u_is(kind, "onMoveShouldSetPanResponderCapture") ||
             u_is(kind, "onMoveShouldSetPanResponder") ||
             u_is(kind, "onPanResponderMove");
  if (start || u_is(kind, "onPanResponderGrant")) {
    u_number(state, "x0", x);
    u_number(state, "y0", y);
    u_number(state, "dx", 0);
    u_number(state, "dy", 0);
    u_number(state, "vx", 0);
    u_number(state, "vy", 0);
    u_number(state, "moveX", x);
    u_number(state, "moveY", y);
    u_number(owner, "time", t);
  } else if (move && (x != u_num(state, "moveX") || y != u_num(state, "moveY"))) {
    double elapsed = t - u_num(owner, "time");
    u_number(state, "vx", elapsed > 0 ? (x - u_num(state, "moveX")) / elapsed : 0);
    u_number(state, "vy", elapsed > 0 ? (y - u_num(state, "moveY")) / elapsed : 0);
    u_number(state, "dx", x - u_num(state, "x0"));
    u_number(state, "dy", y - u_num(state, "y0"));
    u_number(state, "moveX", x);
    u_number(state, "moveY", y);
    u_number(owner, "time", t);
  }
  u_number(state, "numberActiveTouches", u_length(u_get(point, "touches")));
  zx_value fn = zxv_get(u_get(owner, "config"), kind);
  if (u_is_function(fn)) {
    return zxv_call2(fn, event, state);
  }
  return zxv_boolean(u_is(kind, "onPanResponderTerminationRequest") ||
                     u_is(kind, "onShouldBlockNativeResponder"));
}

static zx_value next_pan;

static zx_value pan_create(zx_value config) {
  next_pan = zxv_number(u_value_number(next_pan) + 1);
  zx_value owner =
               zxv_record("config", config, "gesture", zxv_record("stateID", next_pan)),
           handlers = zxv_object();
  const char *events[] = {"onStartShouldSetResponderCapture",
                          "onStartShouldSetResponder",
                          "onMoveShouldSetResponderCapture",
                          "onMoveShouldSetResponder",
                          "onResponderStart",
                          "onResponderMove",
                          "onResponderGrant",
                          "onResponderEnd",
                          "onResponderRelease",
                          "onResponderReject",
                          "onResponderTerminate",
                          "onResponderTerminationRequest",
                          "onShouldBlockNativeResponder"};
  const char *names[] = {"onStartShouldSetPanResponderCapture",
                         "onStartShouldSetPanResponder",
                         "onMoveShouldSetPanResponderCapture",
                         "onMoveShouldSetPanResponder",
                         "onPanResponderStart",
                         "onPanResponderMove",
                         "onPanResponderGrant",
                         "onPanResponderEnd",
                         "onPanResponderRelease",
                         "onPanResponderReject",
                         "onPanResponderTerminate",
                         "onPanResponderTerminationRequest",
                         "onShouldBlockNativeResponder"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(
        handlers, events[i],
        zxv_bind(pan_packet, zxv_record("owner", owner, "kind", zxv_string(names[i]))));
  }
  return zxv_record("panHandlers", handlers);
}

static zx_value long_press(zx_value binding, zx_value ignored) {
  (void)ignored;
  zx_value owner = u_get(binding, "owner");
  if (zxv_equal(u_get(owner, "active"), binding)) {
    u_set(owner, "long", zxv_boolean(1));
    call_responder(u_get(owner, "current"), "onLongPress", u_get(binding, "event"));
  }
  return zxv_undefined();
}

static zx_value pressability_packet(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), config = u_get(owner, "current"),
           kind = u_get(binding, "kind"), event = u_at(args, 0);
  if (u_is(kind, "onResponderTerminationRequest")) {
    return zxv_boolean(!zxv_equal(u_get(config, "cancelable"), zxv_boolean(0)));
  }
  if (u_is(kind, "onStartShouldSetResponder")) {
    return zxv_boolean(!zxv_truth(u_get(config, "disabled")));
  }
  if (u_is(kind, "onResponderGrant")) {
    zx_value token = zxv_record("event", event, "owner", owner);
    u_set(owner, "active", token);
    u_set(owner, "long", zxv_boolean(0));
    call_responder(config, "onPressIn", event);
    if (u_is_function(u_get(config, "onLongPress"))) {
      zx_value delay = u_get(config, "delayLongPress");
      zxv_method1(zxv_delay(zxv_is_number(delay) ? delay : zxv_number(500)), "then",
                  zxv_bind(long_press, token));
    }
  } else if (u_is(kind, "onResponderMove")) {
    call_responder(config, "onPressMove", event);
  } else if (u_is_object(u_get(owner, "active"))) {
    u_set(owner, "active", zxv_undefined());
    call_responder(config, "onPressOut", event);
    if (u_is(kind, "onResponderRelease") && !zxv_truth(u_get(owner, "long")) &&
        !zxv_truth(u_get(config, "disabled"))) {
      call_responder(config, "onPress", event);
    }
  }
  return zxv_undefined();
}

static zx_value clear_press(zx_value owner, zx_value ignored) {
  (void)ignored;
  u_set(owner, "active", zxv_undefined());
  return zxv_undefined();
}

static zx_value mount_press(zx_value owner, zx_value ignored) {
  (void)ignored;
  return zxv_bind(clear_press, owner);
}

static zx_value use_pressability(zx_value config) {
  zx_value owner = zxv_call1(gesture_ref, config);
  u_set(owner, "current", config);
  zxv_call2(system_effect, zxv_bind(mount_press, owner), zxv_array());
  if (!u_is_object(config)) {
    u_set(owner, "active", zxv_undefined());
    return zxv_null();
  }
  if (!u_is_object(u_get(owner, "handlers"))) {
    zx_value handlers = zxv_object();
    const char *events[] = {
        "onStartShouldSetResponder", "onResponderGrant",
        "onResponderMove",           "onResponderRelease",
        "onResponderTerminate",      "onResponderTerminationRequest"};
    for (size_t i = 0; i < u_count(events); i++) {
      u_set(handlers, events[i],
            zxv_bind(pressability_packet,
                     zxv_record("owner", owner, "kind", zxv_string(events[i]))));
    }
    u_set(owner, "handlers", handlers);
  }
  return u_get(owner, "handlers");
}

/* Captured Android touches receive release/cancel instead of a separate click.
 * Reuse pressability for those packets. Keep onClick for keyboard activation. */
static zx_value captured_packet(zx_value binding, zx_value args) {
  zx_value state = u_get(binding, "state"), event = u_at(args, 0),
           phase = u_get(binding, "phase"), handlers = u_get(state, "handlers");
  int start = u_is(phase, "down"), move = u_is(phase, "move");
  if (start) {
    u_set(state, "start", event);
  }
  zx_value origin = u_get(state, "start");
  if (!u_is_object(origin)) {
    return zxv_boolean(0);
  }
  int cancel = u_is(phase, "cancel") ||
               fabs(u_num(event, "clientY") - u_num(origin, "clientY")) > 8 ||
               fabs(u_num(event, "clientX") - u_num(origin, "clientX")) > 8;
  if (cancel || (!start && !move)) {
    u_set(state, "start", zxv_undefined());
  }
  return call_responder(handlers,
                        cancel  ? "onResponderTerminate"
                        : start ? "onResponderGrant"
                        : move  ? "onResponderMove"
                                : "onResponderRelease",
                        responder_event(event, cancel || (!start && !move)));
}

static void capture_press(zx_value attrs, zx_value config) {
  zx_value state = zxv_call1(gesture_ref, zxv_null());
  int disabled = zxv_truth(u_get(config, "disabled"));
  u_set(state, "handlers", use_pressability(disabled ? zxv_null() : config));
  if (disabled || !zxv_truth(android_host)) {
    return;
  }
  const char *names[] = {"onPointerDown", "onPointerMove", "onPointerUp",
                         "onPointerCancel"};
  const char *phases[] = {"down", "move", "up", "cancel"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(attrs, names[i],
          zxv_bind(captured_packet,
                   zxv_record("state", state, "phase", zxv_string(phases[i]))));
  }
}
