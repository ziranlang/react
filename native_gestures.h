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
  zx_value point = zxv_record(
      "pageX", u_get(source, "clientX"), "pageY", u_get(source, "clientY"), "locationX",
      u_get(source, "offsetX"), "locationY", u_get(source, "offsetY"), "timestamp",
      zxv_number(zxv_now()), "identifier", zxv_number(0));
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
    u_set(lock, "blocks", zxv_boolean(0));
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
      u_set(lock, "blocks",
            zxv_boolean(zxv_equal(call_responder(props, "onResponderGrant", event),
                                  zxv_boolean(1))));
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

/* A list may take the finger from a responder unless its onResponderGrant returned
 * true, as PanResponder's does. */
static zx_value responder_yields(zx_value lock, zx_value args) {
  (void)args;
  return zxv_boolean(!zxv_truth(u_get(lock, "blocks")));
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
  u_set(out, "pointerYields", zxv_bind(responder_yields, lock));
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

/* The middle of TOUCHES, or of where the same fingers were before. */
static double pan_center(zx_value owner, zx_value touches, const char *axis,
                         int before) {
  double sum = 0;
  size_t count = u_length(touches);
  for (size_t i = 0; i < count; i++) {
    zx_value touch = u_at(touches, i),
             last = zxv_get(u_get(owner, "points"),
                            zxv_to_string(u_get(touch, "identifier")));
    sum += u_num(before && u_is_object(last) ? last : touch, axis);
  }
  return count ? sum / count : -1;
}

static void pan_clear(zx_value state) {
  const char *fields[] = {"moveX",
                          "moveY",
                          "x0",
                          "y0",
                          "dx",
                          "dy",
                          "vx",
                          "vy",
                          "numberActiveTouches",
                          "_accountsForMovesUpTo"};
  for (size_t i = 0; i < u_count(fields); i++) {
    u_number(state, fields[i], 0);
  }
}

static void pan_move(zx_value owner, zx_value state, zx_value event) {
  zx_value point = u_get(event, "nativeEvent"),
           changed = u_get(point, "changedTouches");
  double time = u_num(point, "timestamp"),
         elapsed = time - u_num(state, "_accountsForMovesUpTo"),
         x = pan_center(owner, changed, "pageX", 0),
         y = pan_center(owner, changed, "pageY", 0),
         mx = x - pan_center(owner, changed, "pageX", 1),
         my = y - pan_center(owner, changed, "pageY", 1);
  u_number(state, "numberActiveTouches", u_length(u_get(point, "touches")));
  u_number(state, "moveX", x);
  u_number(state, "moveY", y);
  if (elapsed > 0) {
    u_number(state, "vx", mx / elapsed);
    u_number(state, "vy", my / elapsed);
  }
  u_number(state, "dx", u_num(state, "dx") + mx);
  u_number(state, "dy", u_num(state, "dy") + my);
  u_number(state, "_accountsForMovesUpTo", time);
}

static void pan_remember(zx_value owner, zx_value event) {
  zx_value changed = u_get(u_get(event, "nativeEvent"), "changedTouches");
  for (size_t i = 0; i < u_length(changed); i++) {
    zx_value touch = u_at(changed, i);
    zxv_set(u_get(owner, "points"), zxv_to_string(u_get(touch, "identifier")),
            zxv_record("pageX", u_get(touch, "pageX"), "pageY", u_get(touch, "pageY")));
  }
}

static zx_value pan_packet(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), state = u_get(owner, "gesture"),
           kind = u_get(binding, "kind"), event = u_at(args, 0),
           config = u_get(owner, "config"), touches = zxv_undefined(),
           result = zxv_undefined();
  int seen = zxv_equal(u_get(owner, "moved"), event),
      capture = u_is(kind, "onMoveShouldSetPanResponderCapture"),
      grant = u_is(kind, "onPanResponderGrant");
  touches = u_get(u_get(event, "nativeEvent"), "touches");
  if (u_is(kind, "onStartShouldSetPanResponderCapture")) {
    if (u_length(touches) == 1) {
      pan_clear(state);
    }
    u_number(state, "numberActiveTouches", u_length(touches));
    pan_remember(owner, event);
  } else if (capture || u_is(kind, "onPanResponderMove")) {
    /* One movement can reach both handlers. Count it once. */
    if (seen) {
      return capture ? zxv_boolean(0) : zxv_undefined();
    }
    u_set(owner, "moved", event);
    pan_move(owner, state, event);
    pan_remember(owner, event);
  } else if (grant) {
    u_number(state, "x0", pan_center(owner, touches, "pageX", 0));
    u_number(state, "y0", pan_center(owner, touches, "pageY", 0));
    u_number(state, "dx", 0);
    u_number(state, "dy", 0);
  } else if (u_is(kind, "onPanResponderStart") || u_is(kind, "onPanResponderEnd")) {
    u_number(state, "numberActiveTouches", u_length(touches));
    pan_remember(owner, event);
  }
  zx_value fn = zxv_get(config, kind);
  if (u_is_function(fn)) {
    result = zxv_call2(fn, event, state);
  }
  if (u_is(kind, "onPanResponderRelease") || u_is(kind, "onPanResponderTerminate")) {
    pan_clear(state);
  }
  if (grant) {
    fn = u_get(config, "onShouldBlockNativeResponder");
    return u_is_function(fn) ? zxv_call2(fn, event, state) : zxv_boolean(1);
  }
  if (u_is(kind, "onPanResponderTerminationRequest")) {
    return u_is_function(fn) ? result : zxv_boolean(1);
  }
  if (capture || u_is(kind, "onMoveShouldSetPanResponder") ||
      u_is(kind, "onStartShouldSetPanResponder") ||
      u_is(kind, "onStartShouldSetPanResponderCapture")) {
    return u_is_function(fn) ? result : zxv_boolean(0);
  }
  return zxv_undefined();
}

static zx_value pan_interaction(zx_value ignored, zx_value args) {
  (void)ignored;
  (void)args;
  return zxv_null();
}

static zx_value next_pan;

static zx_value pan_create(zx_value config) {
  next_pan = zxv_number(u_value_number(next_pan) + 1);
  zx_value state = zxv_record("stateID", next_pan), handlers = zxv_object(),
           owner =
               zxv_record("config", config, "gesture", state, "points", zxv_object());
  pan_clear(state);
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
                          "onResponderTerminationRequest"};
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
                         "onPanResponderTerminationRequest"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(
        handlers, events[i],
        zxv_bind(pan_packet, zxv_record("owner", owner, "kind", zxv_string(names[i]))));
  }
  return zxv_record("panHandlers", handlers, "getInteractionHandle",
                    zxv_bind(pan_interaction, zxv_null()));
}

static double press_delay(zx_value config, const char *name, double least,
                          double usual) {
  zx_value delay = u_get(config, name);
  return zxv_is_number(delay) ? fmax(least, u_value_number(delay)) : usual;
}

/* A short press stays visible for a moment, so its end can arrive after onPress. */
static zx_value press_out(zx_value token, zx_value ignored) {
  (void)ignored;
  if (zxv_equal(u_get(u_get(token, "owner"), "leaving"), token)) {
    call_responder(u_get(token, "config"), "onPressOut", u_get(token, "event"));
  }
  return zxv_undefined();
}

static zx_value press_in(zx_value token, zx_value ignored) {
  (void)ignored;
  zx_value owner = u_get(token, "owner");
  if (zxv_equal(u_get(owner, "active"), token) && !zxv_truth(u_get(token, "shown"))) {
    u_set(token, "shown", zxv_boolean(1));
    u_number(token, "time", zxv_now());
    call_responder(u_get(owner, "current"), "onPressIn", u_get(token, "event"));
  }
  return zxv_undefined();
}

static void press_leave(zx_value token, zx_value event) {
  zx_value owner = u_get(token, "owner"), config = u_get(owner, "current");
  double shown = zxv_now() - u_num(token, "time"),
         delay = fmax(press_delay(config, "minPressDuration", 0, 130) - shown,
                      press_delay(config, "delayPressOut", 0, 0));
  u_set(token, "config", config);
  u_set(token, "event", event);
  u_set(owner, "leaving", token);
  if (delay > 0) {
    after_delay(delay, press_out, token);
  } else {
    press_out(token, zxv_undefined());
  }
}

static zx_value long_press(zx_value binding, zx_value ignored) {
  (void)ignored;
  zx_value owner = u_get(binding, "owner");
  if (zxv_equal(u_get(owner, "active"), binding) &&
      !zxv_truth(u_get(binding, "moved"))) {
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
    u_set(owner, "leaving", zxv_undefined());
    double in = press_delay(config, "delayPressIn", 0, 0);
    if (in > 0) {
      after_delay(in, press_in, token);
    } else {
      press_in(token, zxv_undefined());
    }
    if (u_is_function(u_get(config, "onLongPress"))) {
      double held = in + press_delay(config, "delayLongPress", 10, 500 - in);
      after_delay(held, long_press, token);
    }
    return zxv_boolean(
        zxv_equal(u_get(config, "blockNativeResponder"), zxv_boolean(1)));
  }
  zx_value token = u_get(owner, "active");
  if (u_is(kind, "onResponderMove")) {
    call_responder(config, "onPressMove", event);
    if (u_is_object(token)) {
      zx_value from = u_get(u_get(token, "event"), "nativeEvent"),
               to = u_get(event, "nativeEvent");
      if (u_is_object(from) && u_is_object(to) &&
          hypot(u_num(to, "pageX") - u_num(from, "pageX"),
                u_num(to, "pageY") - u_num(from, "pageY")) > 10) {
        u_set(token, "moved", zxv_boolean(1));
      }
    }
  } else if (u_is_object(token)) {
    int release = u_is(kind, "onResponderRelease");
    if (release) {
      press_in(token, zxv_undefined());
    }
    u_set(owner, "active", zxv_undefined());
    if (zxv_truth(u_get(token, "shown"))) {
      press_leave(token, event);
    }
    if (release && !zxv_truth(u_get(owner, "long")) &&
        !zxv_truth(u_get(config, "disabled"))) {
      call_responder(config, "onPress", event);
    }
  }
  return zxv_undefined();
}

static zx_value clear_press(zx_value owner, zx_value ignored) {
  (void)ignored;
  u_set(owner, "active", zxv_undefined());
  u_set(owner, "leaving", zxv_undefined());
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

/* A captured finger or mouse receives release/cancel instead of a separate click.
 * Reuse pressability for those packets. Keep onClick for keyboard activation. */
static zx_value captured_packet(zx_value binding, zx_value args) {
  zx_value state = u_get(binding, "state"), event = u_at(args, 0),
           phase = u_get(binding, "phase"), handlers = u_get(state, "handlers");
  int start = u_is(phase, "down"), move = u_is(phase, "move");
  zx_value own = u_get(state, "own");
  if (start) {
    zx_value wants = !u_is_object(own) ? own : u_get(own, "onStartShouldSetResponder");
    int refused =
        u_is_function(wants) && !zxv_truth(zxv_call1(wants, responder_event(event, 0)));
    u_set(state, "start", refused ? zxv_undefined() : event);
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
  const char *name = cancel  ? "onResponderTerminate"
                     : start ? "onResponderGrant"
                     : move  ? "onResponderMove"
                             : "onResponderRelease";
  zx_value packet = responder_event(event, cancel || (!start && !move)),
           answer = call_responder(handlers, name, packet);
  if (u_is_object(own)) {
    call_responder(own, name, packet);
  }
  return answer;
}

static zx_value capture_press(zx_value attrs, zx_value config) {
  zx_value state = zxv_call1(gesture_ref, zxv_null());
  int disabled = zxv_truth(u_get(config, "disabled"));
  u_set(state, "handlers", use_pressability(disabled ? zxv_null() : config));
  if (disabled) {
    return state;
  }
  /* A list takes the finger over as soon as it moves far enough. */
  u_set(attrs, "pointerYields",
        zxv_boolean(!zxv_equal(u_get(config, "blockNativeResponder"), zxv_boolean(1))));
  const char *names[] = {"onPointerDown", "onPointerMove", "onPointerUp",
                         "onPointerCancel"};
  const char *phases[] = {"down", "move", "up", "cancel"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(attrs, names[i],
          zxv_bind(captured_packet,
                   zxv_record("state", state, "phase", zxv_string(phases[i]))));
  }
  return state;
}
