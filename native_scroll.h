/* How a scroll view moves and what it tells about it, by React Native's rules for
 * Android. The host does the motion. */

/* Returns whether the handler changed a component. Otherwise the page stays, however
 * often the program hears of a scroll. */
static zx_value tell_program(zx_value handler, zx_value event) {
  zx_value updates = zxv_call0(react_updates);
  zxv_call1(handler, zxv_record("nativeEvent", event));
  return zxv_boolean(!zxv_equal(updates, zxv_call0(react_updates)));
}

static zx_value scroll_event(zx_value node) {
  zx_value x = u_get(node, "scrollLeft"), y = u_get(node, "scrollTop"),
           width = u_get(node, "scrollWidth"), height = u_get(node, "scrollHeight"),
           across = u_get(node, "clientWidth"), down = u_get(node, "clientHeight");
  zx_value event =
      zxv_record("contentOffset", zxv_record("x", x, "y", y), "contentSize",
                 zxv_record("width", width, "height", height), "layoutMeasurement",
                 zxv_record("width", across, "height", down));
  /* Android has no inset, and a scroll never takes the touch from a view in it. */
  u_set(event, "contentInset",
        zxv_record("top", zxv_number(0), "bottom", zxv_number(0), "left", zxv_number(0),
                   "right", zxv_number(0)));
  u_set(event, "responderIgnoreScroll", zxv_boolean(1));
  return event;
}

static zx_value field_current(void);
static zx_value field_leave(zx_value handle);

/* The field with the focus gives it up, which closes the keyboard. */
static void leave_field(void) {
  field_leave(field_current());
  zxv_focus(zxv_string(""));
}

/* The velocity at the end of a drag is the finger's, against the offset's. */
static zx_value scroll_phase(zx_value props, zx_value args) {
  zx_value event = u_at(args, 0), phase = u_get(event, "phase"),
           report = scroll_event(u_get(event, "currentTarget"));
  int released = u_is(phase, "release");
  const char *name = u_is(phase, "drag")    ? "onScrollBeginDrag"
                     : released             ? "onScrollEndDrag"
                     : u_is(phase, "glide") ? "onMomentumScrollBegin"
                                            : "onMomentumScrollEnd";
  int dismissed =
      u_is(phase, "drag") && u_is(u_read(props, "keyboardDismissMode"), "on-drag");
  if (dismissed) {
    leave_field();
  }
  zx_value handler = u_get(props, name);
  if (!u_is_function(handler)) {
    return zxv_boolean(dismissed);
  }
  double x = u_num(event, "velocityX"), y = u_num(event, "velocityY");
  u_set(report, "velocity",
        zxv_record("x", zxv_number(released ? -x : x), "y",
                   zxv_number(released ? -y : y)));
  zx_value told = target_event(zxv_string(name), report, EVENT_DIRECT);
  return zxv_boolean(notify_target(handler, event_from(told, event)) || dismissed);
}

/* The app hears of the size of its contents as two numbers. */
static zx_value content_resized(zx_value handler, zx_value args) {
  zx_value size = u_get(u_get(u_at(args, 0), "nativeEvent"), "layout");
  return zxv_call2(handler, u_get(size, "width"), u_get(size, "height"));
}

static zx_value refresh_phase(zx_value props, zx_value args);
static int refresh_ready(zx_value state);

static void scroll_motion(zx_value out, zx_value props) {
  const char *const phases[] = {"onScrollBeginDrag", "onScrollEndDrag",
                                "onMomentumScrollBegin", "onMomentumScrollEnd"};
  zx_value rate = u_read(props, "decelerationRate"),
           interval = u_read(props, "snapToInterval"),
           offsets = u_read(props, "snapToOffsets"),
           align = u_read(props, "snapToAlignment"),
           over = u_read(props, "overScrollMode");
  int told = u_is(u_read(props, "keyboardDismissMode"), "on-drag");
  for (size_t i = 0; i < u_count(phases); i++) {
    told |= u_is_function(u_get(props, phases[i]));
  }
  zx_value refresh = u_get(props, "refreshState");
  if (u_is_object(refresh)) {
    u_set(out, "onScrollPhase", zxv_bind(refresh_phase, props));
  } else if (told) {
    u_set(out, "onScrollPhase", zxv_bind(scroll_phase, props));
  }
  zx_value rules = zxv_object(), taps = u_read(props, "keyboardShouldPersistTaps");
  if (zxv_equal(taps, zxv_boolean(1))) {
    taps = zxv_string("always");
  }
  /* Without its own responder a scroll view leaves every tap to what lies under it. */
  if (zxv_equal(u_read(props, "disableScrollViewPanResponder"), zxv_boolean(1))) {
    taps = zxv_string("always");
  }
  u_set(rules, "persistTaps",
        u_is(taps, "always") || u_is(taps, "handled") ? taps : zxv_string("never"));
  if (u_is_object(refresh) && refresh_ready(refresh)) {
    u_set(rules, "scrollPulls", zxv_boolean(1));
  }
  if (u_is(rate, "fast")) {
    rate = zxv_number(0.9);
  }
  if (zxv_is_number(rate)) {
    u_number(rules, "glideFriction", 1 - u_value_number(rate));
  }
  /* Snapping is a kind of paging on Android. */
  if (zxv_truth(u_read(props, "pagingEnabled")) || zxv_is_number(interval) ||
      zxv_is_array(offsets)) {
    u_set(rules, "scrollPaging", zxv_boolean(1));
  }
  if (zxv_is_number(interval)) {
    u_set(rules, "snapInterval", interval);
  }
  if (zxv_is_array(offsets)) {
    u_set(rules, "snapOffsets", offsets);
  }
  if (zxv_is_string(align)) {
    u_set(rules, "snapAlign", align);
  }
  if (zxv_is_string(over)) {
    u_set(rules, "overScroll", over);
  }
  if (zxv_equal(u_read(props, "snapToStart"), zxv_boolean(0))) {
    u_set(rules, "snapStart", zxv_boolean(0));
  }
  if (zxv_equal(u_read(props, "snapToEnd"), zxv_boolean(0))) {
    u_set(rules, "snapEnd", zxv_boolean(0));
  }
  if (zxv_truth(u_read(props, "disableIntervalMomentum"))) {
    u_set(rules, "snapOne", zxv_boolean(1));
  }
  zx_value fading = u_read(props, "fadingEdgeLength");
  if (zxv_is_number(fading)) {
    u_set(rules, "fadeStart", fading);
    u_set(rules, "fadeEnd", fading);
  } else if (u_is_object(fading)) {
    u_set(rules, "fadeStart", u_get(fading, "start"));
    u_set(rules, "fadeEnd", u_get(fading, "end"));
  }
  if (zxv_truth(u_read(props, "persistentScrollbar"))) {
    u_set(rules, "barStays", zxv_boolean(1));
  }
  if (zxv_equal(u_read(props, "scrollsChildToFocus"), zxv_boolean(0))) {
    u_set(rules, "focusRests", zxv_boolean(1));
  }
  if (zxv_equal(u_read(props, "scrollEnabled"), zxv_boolean(0))) {
    u_set(rules, "scrollLocked", zxv_boolean(1));
  }
  /* The outermost of two lists that move the same way gets the finger, unless the inner
   * one asks for it. */
  if (!zxv_truth(u_read(props, "nestedScrollEnabled"))) {
    u_set(rules, "scrollYields", zxv_boolean(1));
  }
  zx_value offset = u_read(props, "contentOffset"),
           hold = u_read(props, "maintainVisibleContentPosition");
  if (u_is_object(offset)) {
    u_set(rules, "contentOffset", offset);
  }
  if (u_is_object(hold)) {
    u_set(rules, "holdVisible",
          zxv_record("first", u_get(hold, "minIndexForVisible"), "top",
                     u_get(hold, "autoscrollToTopThreshold"), "across",
                     u_read(props, "horizontal")));
  }
  u_set(rules, "eventThrottle", u_read(props, "scrollEventThrottle"));
  u_set(out, "scrollRules", rules);
}
