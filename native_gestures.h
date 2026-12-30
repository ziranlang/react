/* Android and desktop pointer packets use logical viewport coordinates. */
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
    return zxv_record("nativeEvent", event, "source", source);
  }
  zx_value point = zxv_record(
      "pageX", u_get(source, "clientX"), "pageY", u_get(source, "clientY"), "locationX",
      u_get(source, "offsetX"), "locationY", u_get(source, "offsetY"), "timestamp",
      zxv_number(zxv_now()), "identifier", zxv_number(0));
  zx_value event = zxv_object();
  merge(event, point);
  press_modifiers(event, source);
  u_set(event, "touches", finished ? zxv_array() : zxv_list(point));
  u_set(event, "changedTouches", zxv_list(point));
  return zxv_record("nativeEvent", event, "source", source);
}

#include "native_responder_event.h"

static zx_value call_responder(zx_value props, const char *name, zx_value event) {
  zx_value fn = u_get(props, name);
  return u_is_function(fn) ? zxv_call1(fn, event) : zxv_undefined();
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
  int seen = zxv_equal(u_get(owner, "moved"), u_get(event, "nativeEvent")),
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
    u_set(owner, "moved", u_get(event, "nativeEvent"));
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

/* Only mounted touchables have a visual state setter. Deliver feedback at
 * the same instant as the callback, including delayed releases. */
static void notify_look(zx_value owner, zx_value config, int down) {
  zx_value setter = u_get(owner, "setPressed");
  if (!u_is_function(setter)) {
    return;
  }
  if (!zxv_truth(u_get(owner, "highlight"))) {
    zxv_call1(setter, zxv_boolean(down));
    return;
  }
  const char *handlers[] = {"onPress", "onPressIn", "onPressOut", "onLongPress"};
  int presses = 0;
  for (size_t i = 0; i < u_count(handlers); i++) {
    presses |= u_is_function(u_get(config, handlers[i]));
  }
  if (!presses || (!down && zxv_truth(u_get(config, "testOnly_pressed")))) {
    return;
  }
  zxv_call1(setter, zxv_boolean(down));
  zx_value notify = u_get(config, down ? "onShowUnderlay" : "onHideUnderlay");
  if (u_is_function(notify)) {
    zxv_call0(notify);
  }
}

static zx_value end_highlight(zx_value token, zx_value ignored) {
  (void)ignored;
  zx_value owner = u_get(token, "owner");
  if (zxv_equal(u_get(owner, "flash"), token) && u_is_object(u_get(owner, "current"))) {
    u_set(owner, "flash", zxv_undefined());
    notify_look(owner, u_get(token, "config"), 0);
  }
  return zxv_undefined();
}

/* The press itself shows a highlight once more, so a quick tap is seen, too. */
static void flash_highlight(zx_value owner, zx_value config) {
  if (!zxv_truth(u_get(owner, "highlight"))) {
    return;
  }
  zx_value token = zxv_record("owner", owner, "config", config);
  u_set(owner, "flash", token);
  notify_look(owner, config, 1);
  after_delay(press_delay(config, "delayPressOut", 0, 0), end_highlight, token);
}

static void notify_press(zx_value owner, zx_value config, zx_value event, int down) {
  if (down) {
    u_set(owner, "flash", zxv_undefined());
  }
  if (down || !u_is_object(u_get(owner, "flash"))) {
    notify_look(owner, config, down);
  }
  call_responder(config, down ? "onPressIn" : "onPressOut", event);
}

/* A short press stays visible for a moment, so its end can arrive after onPress. */
static zx_value press_out(zx_value token, zx_value ignored) {
  (void)ignored;
  zx_value owner = u_get(token, "owner");
  /* As in React Native, a finger that comes back doesn't take the release back. */
  if (!zxv_truth(u_get(token, "dropped")) && u_is_object(u_get(owner, "current"))) {
    notify_press(owner, u_get(token, "config"), u_get(token, "event"), 0);
  }
  return zxv_undefined();
}

static void press_forgets(zx_value owner) {
  zx_value leaving = u_get(owner, "leaving");
  if (u_is_object(leaving)) {
    u_set(leaving, "dropped", zxv_boolean(1));
    u_set(owner, "leaving", zxv_undefined());
  }
}

static void press_enter(zx_value token, zx_value event) {
  zx_value owner = u_get(token, "owner");
  if (zxv_truth(u_get(token, "shown"))) {
    return;
  }
  u_set(token, "shown", zxv_boolean(1));
  u_number(token, "time", zxv_now());
  notify_press(owner, u_get(owner, "current"), event, 1);
}

/* The delay before a press shows is over. A finger that left shows it on its return. */
static zx_value press_in(zx_value token, zx_value ignored) {
  (void)ignored;
  if (zxv_equal(u_get(u_get(token, "owner"), "active"), token)) {
    u_set(token, "ready", zxv_boolean(1));
    if (!zxv_truth(u_get(token, "outside"))) {
      press_enter(token, u_get(token, "event"));
    }
  }
  return zxv_undefined();
}

static void press_leave(zx_value token, zx_value event) {
  zx_value owner = u_get(token, "owner"), config = u_get(owner, "current");
  double shown = zxv_now() - u_num(token, "time"),
         delay = fmax(press_delay(config, "minPressDuration", 0, 130) - shown,
                      press_delay(config, "delayPressOut", 0, 0));
  zx_value leaving = zxv_record("owner", owner, "config", config, "event", event);
  u_set(token, "shown", zxv_boolean(0));
  u_set(owner, "leaving", leaving);
  if (delay > 0) {
    after_delay(delay, press_out, leaving);
  } else {
    press_out(leaving, zxv_undefined());
  }
}

/* The box of the view that hears of a new contact. */
static zx_value press_box;

static double press_side(zx_value rect, const char *side, double usual) {
  zx_value value = u_is_object(rect) ? u_get(rect, side) : rect;
  return zxv_is_number(value) ? u_value_number(value) : usual;
}

/* How far the finger may go. React Native adds the slop of the view and a margin that
 * the program can choose. Without a known box a press never leaves. */
static int press_holds(zx_value owner, zx_value config, zx_value data) {
  zx_value box = u_get(owner, "box"), slop = u_read(config, "hitSlop"),
           margin = u_read(config, "pressRetentionOffset"),
           touches = u_get(data, "touches"), point = data;
  if (!u_is_object(box)) {
    return 1;
  }
  if (is_nothing(margin)) {
    margin = u_read(config, "pressRectOffset");
  }
  if (u_length(touches)) {
    point = u_at(touches, 0);
  }
  double x = u_num(point, "pageX") - u_num(box, "x"),
         y = u_num(point, "pageY") - u_num(box, "y");
  return x > -press_side(slop, "left", 0) - press_side(margin, "left", 20) &&
         y > -press_side(slop, "top", 0) - press_side(margin, "top", 20) &&
         x < u_num(box, "width") + press_side(slop, "right", 0) +
                 press_side(margin, "right", 20) &&
         y < u_num(box, "height") + press_side(slop, "bottom", 0) +
                 press_side(margin, "bottom", 30);
}

static void press_moves(zx_value token, zx_value config, zx_value event) {
  zx_value owner = u_get(token, "owner"),
           from = u_get(u_get(token, "event"), "nativeEvent"),
           to = u_get(event, "nativeEvent");
  if (!u_is_object(from) || !u_is_object(to)) {
    return;
  }
  int outside = !press_holds(owner, config, to);
  if (outside || hypot(u_num(to, "pageX") - u_num(from, "pageX"),
                       u_num(to, "pageY") - u_num(from, "pageY")) > 10) {
    /* It can't become a long press any more. */
    u_set(token, "moved", zxv_boolean(1));
  }
  u_set(token, "outside", zxv_boolean(outside));
  if (outside && zxv_truth(u_get(token, "shown"))) {
    press_leave(token, event);
  } else if (!outside && zxv_truth(u_get(token, "ready"))) {
    press_enter(token, event);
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

static zx_value no_sound(zx_value unused, zx_value args) {
  (void)unused;
  (void)args;
  return zxv_undefined();
}

static void touch_sound(zx_value config) {
  zx_value play = u_get(u_get(native_modules, "SoundManager"), "playTouchSound"),
           off = zxv_boolean(1);
  if (u_is_function(play) && u_is_function(u_get(config, "onPress")) &&
      !zxv_equal(u_get(config, "android_disableSound"), off) &&
      !zxv_equal(u_get(config, "touchSoundDisabled"), off)) {
    zxv_call0(play);
  }
}

static zx_value press_event(zx_value owner, zx_value kind, zx_value event) {
  zx_value config = u_get(owner, "current");
  if (!u_is_object(config)) {
    return zxv_boolean(0);
  }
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
    u_set(owner, "box", press_box);
    press_forgets(owner);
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
      press_moves(token, config, event);
    }
  } else if (u_is_object(token)) {
    int release =
        u_is(kind, "onResponderRelease") && !zxv_truth(u_get(token, "outside"));
    if (release) {
      press_enter(token, event);
    }
    u_set(owner, "active", zxv_undefined());
    if (zxv_truth(u_get(token, "shown"))) {
      press_leave(token, event);
    }
    if (release && !zxv_truth(u_get(owner, "long")) &&
        !zxv_truth(u_get(config, "disabled"))) {
      flash_highlight(owner, config);
      touch_sound(config);
      call_responder(config, "onPress", event);
    }
  }
  return zxv_undefined();
}

static int responder_walks;

static zx_value press_measured(zx_value owner, zx_value args) {
  double sum = 0;
  for (size_t i = 0; i < 6; i++) {
    sum += fabs(u_at_number(args, i));
  }
  /* Nothing but zeros comes from a view that is not laid out. */
  if (sum) {
    u_set(owner, "box",
          zxv_record("x", u_at(args, 4), "y", u_at(args, 5), "width", u_at(args, 2),
                     "height", u_at(args, 3)));
  }
  return zxv_undefined();
}

static zx_value pressability_packet(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), kind = u_get(binding, "kind"),
           result = press_event(owner, kind, u_at(args, 0));
  if (!responder_walks && u_is(kind, "onResponderGrant")) {
    /* A program passes its own event on, so the box is that of its view. */
    zx_value view = u_get(u_at(args, 0), "currentTarget");
    u_set(owner, "box", zxv_undefined());
    if (u_is_object(view) && u_is_function(u_get(view, "measure"))) {
      zxv_method1(view, "measure", zxv_bind(press_measured, owner));
    }
  }
  return result;
}

/* A screen reader clicks without a pointer, which is a press. A click of a pointer has
 * been a press already, and one of a control inside belongs to that control. */
static zx_value pressability_click(zx_value owner, zx_value args) {
  zx_value config = u_get(owner, "current"), event = u_at(args, 0);
  if (u_is_object(event) &&
      !u_is_undefined(u_get(u_get(event, "nativeEvent"), "pointerType"))) {
    return zxv_undefined();
  }
  if (u_is_object(event) &&
      !zxv_equal(u_get(event, "currentTarget"), u_get(event, "target"))) {
    zxv_method0(event, "stopPropagation");
    return zxv_undefined();
  }
  return u_is_object(config) && !zxv_truth(u_get(config, "disabled"))
             ? call_responder(config, "onPress", event)
             : zxv_undefined();
}

static zx_value pressability_told(zx_value binding, zx_value args) {
  zx_value fn =
      zxv_get(u_get(u_get(binding, "owner"), "current"), u_get(binding, "kind"));
  return u_is_function(fn) ? zxv_call(fn, args) : zxv_undefined();
}

static zx_value pressing;

static void end_capture(zx_value owner) {
  if (zxv_equal(pressing, owner)) {
    pressing = zxv_undefined();
  }
  u_set(owner, "start", zxv_undefined());
}

static zx_value clear_press(zx_value owner, zx_value ignored) {
  (void)ignored;
  end_capture(owner);
  u_set(owner, "current", zxv_undefined());
  u_set(owner, "active", zxv_undefined());
  press_forgets(owner);
  return zxv_undefined();
}

static zx_value mount_press(zx_value owner, zx_value ignored) {
  (void)ignored;
  return zxv_bind(clear_press, owner);
}

static zx_value use_press_owner(zx_value config) {
  zx_value owner = zxv_call1(gesture_ref, config);
  zxv_call2(system_effect, zxv_bind(mount_press, owner), zxv_array());
  if (u_is_object(config)) {
    u_set(owner, "current", config);
  } else if (u_is_object(u_get(owner, "current"))) {
    /* Disabling a held button cancels pending timers and its visual state. */
    zx_value setter = u_get(owner, "setPressed");
    clear_press(owner, zxv_undefined());
    if (u_is_function(setter)) {
      zxv_call1(setter, zxv_boolean(0));
    }
  }
  return owner;
}

/* Only the public hook and components forwarding responder props need a
 * handler object. Native capture already knows the owner and event kind. */
static zx_value use_pressability(zx_value config) {
  zx_value owner = use_press_owner(config);
  if (!u_is_object(config)) {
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
    const char *told[] = {"onFocus", "onBlur"};
    for (size_t i = 0; i < u_count(told); i++) {
      u_set(handlers, told[i],
            zxv_bind(pressability_told,
                     zxv_record("owner", owner, "kind", zxv_string(told[i]))));
    }
    u_set(handlers, "onClick", zxv_bind(pressability_click, owner));
    u_set(owner, "handlers", handlers);
  }
  return u_get(owner, "handlers");
}

typedef enum CapturePhase {
  CAPTURE_DOWN,
  CAPTURE_MOVE,
  CAPTURE_UP,
  CAPTURE_CANCEL
} CapturePhase;

/* A captured pointer receives a release or cancellation. Keep onClick for
 * keyboard activation. A list can take the contact over during a drag. */
static zx_value captured_packet(zx_value owner, zx_value event, CapturePhase phase) {
  int start = phase == CAPTURE_DOWN, move = phase == CAPTURE_MOVE;
  if (start) {
    if (press_lost || !u_is_object(u_get(owner, "current"))) {
      return zxv_boolean(0);
    }
    u_set(owner, "start", event);
    press_box = u_get(event, "box");
    pressing = owner;
  }
  zx_value origin = u_get(owner, "start");
  if (!u_is_object(origin)) {
    return zxv_boolean(0);
  }
  /* The renderer cancels a press whose finger a list takes for scrolling. */
  int cancel = phase == CAPTURE_CANCEL, ended = cancel || phase == CAPTURE_UP;
  if (ended) {
    end_capture(owner);
  }
  const char *name = cancel  ? "onResponderTerminate"
                     : start ? "onResponderGrant"
                     : move  ? "onResponderMove"
                             : "onResponderRelease";
  zx_value packet = responder_event(event, ended);
  /* The walk to the responder has already recorded a contact that it saw. */
  if (!responder_walks) {
    record_touches(packet, start, move && !ended);
  }
  return press_event(owner, zxv_string(name), responder_told(packet, name));
}

/* Bind the owner directly. The callback identifies the phase without a
 * separate object for each event on each mounted control. */
static zx_value capture_down(zx_value owner, zx_value args) {
  return captured_packet(owner, u_at(args, 0), CAPTURE_DOWN);
}

static zx_value capture_move(zx_value owner, zx_value args) {
  return captured_packet(owner, u_at(args, 0), CAPTURE_MOVE);
}

static zx_value capture_up(zx_value owner, zx_value args) {
  return captured_packet(owner, u_at(args, 0), CAPTURE_UP);
}

static zx_value capture_cancel(zx_value owner, zx_value args) {
  return captured_packet(owner, u_at(args, 0), CAPTURE_CANCEL);
}

static void press_cancelled(zx_value event) {
  zx_value owner = pressing;
  if (u_is_object(owner)) {
    zx_value told = responder_told(event, "onResponderTerminate"),
             start = u_get(owner, "start");
    event_views(told, u_get(start, "element"), u_get(start, "listener"));
    end_capture(owner);
    press_event(owner, zxv_string("onResponderTerminate"), told);
  }
}

static zx_value drag_and_move(zx_value handlers, zx_value args) {
  zx_value drag = zxv_call(u_at(handlers, 0), args);
  zx_value move = zxv_call(u_at(handlers, 1), args);
  return u_is_object(drag) || zxv_truth(drag) ? drag : move;
}

static zx_value capture_press(zx_value attrs, zx_value config) {
  int disabled = zxv_truth(u_get(config, "disabled"));
  zx_value owner = use_press_owner(disabled ? zxv_null() : config);
  if (disabled) {
    return owner;
  }
  /* Pointer bindings live as long as the owner and read its latest props. */
  u_set(attrs, "pointerYields",
        zxv_boolean(!zxv_equal(u_get(config, "blockNativeResponder"), zxv_boolean(1))));
  if (!u_is_function(u_get(owner, "onPointerDown"))) {
    u_set(owner, "onPointerDown", zxv_bind(capture_down, owner));
    u_set(owner, "onPointerMove", zxv_bind(capture_move, owner));
    u_set(owner, "onPointerUp", zxv_bind(capture_up, owner));
    u_set(owner, "onPointerCancel", zxv_bind(capture_cancel, owner));
  }
  u_set(attrs, "onPointerDown", u_get(owner, "onPointerDown"));
  zx_value move = u_get(attrs, "onPointerMove"), drag = u_get(owner, "onPointerMove");
  u_set(attrs, "onPointerMove",
        u_is_function(move) ? zxv_bind(drag_and_move, zxv_list(drag, move)) : drag);
  u_set(attrs, "onPointerUp", u_get(owner, "onPointerUp"));
  u_set(attrs, "onPointerCancel", u_get(owner, "onPointerCancel"));
  return owner;
}
