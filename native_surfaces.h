/* Native Back and desktop Escape reach the focused ZX path after built-in
 * dialogs have been offered dismissal. Process a bubbling packet only once. */
static zx_value back_listeners, last_back;

static zx_value back_run(zx_value event) {
  zx_value listeners = back_listeners;
  for (size_t i = u_length(listeners); i > 0; i--) {
    if (zxv_truth(zxv_call1(u_at(listeners, i - 1), event))) {
      return zxv_boolean(1);
    }
  }
  return zxv_boolean(0);
}

static zx_value back_key(zx_value event) {
  if (!u_is(u_get(event, "key"), "Escape") || zxv_equal(last_back, event)) {
    return zxv_boolean(0);
  }
  last_back = event;
  return back_run(event);
}

/* The platform's own Back event. An application that ignores it closes. */
static zx_value back_event(zx_value event) {
  if (!zxv_truth(back_run(event)) && zxv_truth(android_host)) {
    host_sync(zxv_string("exitApp"), zxv_array());
  }
  return zxv_undefined();
}

static zx_value remove_back(zx_value fn, zx_value args) {
  (void)args;
  zx_value keep = zxv_array();
  for (size_t i = 0; i < u_length(back_listeners); i++) {
    if (!zxv_equal(fn, u_at(back_listeners, i))) {
      u_push(keep, u_at(back_listeners, i));
    }
  }
  back_listeners = keep;
  return zxv_undefined();
}

static zx_value add_back(zx_value name, zx_value listener) {
  if (!u_is(name, "hardwareBackPress") || !u_is_function(listener)) {
    zxv_throw(zxv_error(zxv_string("Expected a hardwareBackPress listener")));
  }
  if (u_value_number(zxv_method1(back_listeners, "indexOf", listener)) < 0) {
    u_push(back_listeners, listener);
  }
  return zxv_record("remove", zxv_bind(remove_back, listener));
}

static zx_value modal_show(zx_value props, zx_value ignored) {
  (void)ignored;
  zx_value fn = u_get(props, "onShow");
  if (u_is_function(fn) && !zxv_equal(u_get(props, "visible"), zxv_boolean(0))) {
    zxv_call0(fn);
  }
  return zxv_undefined();
}

/* React Native's Android dialogs move for config_shortAnimTime: a fade follows the
 * accelerating curve, a slide accelerates and slows down over the whole height. */
#define MODAL_TIME 200

static zx_value animated_dialog;

static double slide_curve(double t) {
  return .5 - cos(t * 3.141592653589793) / 2;
}

/* React Native's Modal is no view: it hands on what it names and drops the rest. The
 * name for a screen reader stays here, where React Native loses it. */
static zx_value modal_input(zx_value props, int open) {
  static const char *const names[] = {
      "transparent", "backdropColor",      "onRequestClose", "testID", "children",
      "className",   "accessibilityLabel", "aria-label",     "ref"};
  zx_value input = zxv_object();
  for (size_t i = 0; i < u_count(names); i++) {
    zx_value value = u_get(props, names[i]);
    if (!u_is_undefined(value)) {
      u_set(input, names[i], value);
    }
  }
  if (!open) {
    u_set(input, "pointerEvents", zxv_string("none"));
  }
  /* The dialog itself only moves. The style belongs to the box in it. */
  u_set(input, "boxStyle", u_read(props, "style"));
  return input;
}

/* How many open dialogs reach under the status bar, and how many of them under the
 * navigation bar too. */
static int under_status, under_navigation;

static void under_bars(int navigation, int more) {
  const int status = under_status > 0, below = under_navigation > 0;
  under_status += more;
  under_navigation += navigation ? more : 0;
  if (status != (under_status > 0) || below != (under_navigation > 0)) {
    host_sync(zxv_string("drawUnderBars"), zxv_list(zxv_boolean(under_status > 0),
                                                    zxv_boolean(under_navigation > 0)));
  }
}

static zx_value modal_returns(zx_value navigation, zx_value ignored) {
  (void)ignored;
  under_bars(zxv_truth(navigation), -1);
  return zxv_undefined();
}

static zx_value modal_reaches(zx_value bars, zx_value ignored) {
  (void)ignored;
  if (u_is_undefined(bars)) {
    return zxv_undefined();
  }
  zx_value navigation = u_get(bars, "navigation");
  under_bars(zxv_truth(navigation), 1);
  return zxv_bind(modal_returns, navigation);
}

/* The bars that a dialog covers. The navigation bar is never covered alone. */
static zx_value modal_bars(zx_value props, int open) {
  if (!open || !zxv_truth(android_host) ||
      !zxv_truth(u_get(props, "statusBarTranslucent"))) {
    return zxv_undefined();
  }
  zx_value navigation =
               zxv_boolean(zxv_truth(u_get(props, "navigationBarTranslucent"))),
           bars = host_sync(zxv_string("barHeights"),
                            zxv_list(zxv_boolean(1), navigation));
  u_set(bars, "navigation", navigation);
  return bars;
}

static zx_value modal_box(zx_value props) {
  zx_value attrs = attributes(props, BOX_MODAL), screen = window_size(),
           color = u_read(props, "backdropColor"), set = zxv_undefined(),
           usual = zxv_record("flex", zxv_number(1), "backgroundColor",
                              zxv_string("white"));
  /* The style of the program comes before the usual white. */
  if (zxv_truth(u_get(props, "transparent"))) {
    set = zxv_record("backgroundColor", zxv_string("transparent"));
  } else if (!is_nothing(color)) {
    set = zxv_record("backgroundColor", color);
  }
  zx_value box =
      view(zxv_record("style", zxv_list(usual, u_get(props, "boxStyle"), set),
                      "children", u_get(props, "children")));
  zx_value bars = u_get(props, "bars"), height = u_get(screen, "height");
  double above = 0;
  if (u_is_object(bars)) {
    above = u_num(bars, "above");
    height = zxv_number(u_value_number(height) + above + u_num(bars, "below"));
  }
  /* A native dialog keeps a margin around it unless its limits say otherwise. */
  add_style(attrs, zxv_record("width", u_get(screen, "width"), "maxWidth",
                              u_get(screen, "width"), "height", height, "maxHeight",
                              height, "backgroundColor", zxv_string("transparent")));
  /* Nothing moves it: Android gives it the place and size of the window. */
  add_style(attrs, zxv_record("left", zxv_number(0), "top", zxv_number(-above)));
  u_set(attrs, "width", u_get(screen, "width"));
  u_set(attrs, "open", zxv_boolean(1));
  u_set(attrs, "aria-modal", zxv_boolean(1));
  u_set(attrs, "onCancel", u_get(props, "onRequestClose"));
  return native_box("dialog", attrs, zxv_list(box));
}

static zx_value modal_moved(zx_value state, zx_value args) {
  if (zxv_truth(u_get(u_at(args, 0), "finished"))) {
    u_set(state, "moving", zxv_boolean(0));
    zxv_call1(u_get(state, "set"), zxv_object());
  }
  return zxv_undefined();
}

static zx_value modal_move(zx_value state, zx_value args) {
  (void)args;
  if (zxv_truth(u_get(state, "moving"))) {
    int fades = u_is(u_get(state, "type"), "fade");
    zx_value config = zxv_record(
        "toValue", u_get(state, "open"), "duration", zxv_number(MODAL_TIME), "easing",
        fades ? zxv_callback(easing_quad) : zxv_callback(slide_curve));
    zx_value run =
        anim_driver(zxv_string("timing"), zxv_list(u_get(state, "value"), config));
    zxv_method1(run, "start", zxv_bind(modal_moved, state));
  }
  return zxv_undefined();
}

/* While a dialog leaves, it keeps its last contents and answers nothing. */
static zx_value modal_leaving(zx_value state) {
  zx_value last = zxv_object();
  merge(last, u_get(state, "props"));
  u_set(last, "onRequestClose", zxv_undefined());
  return last;
}

static zx_value modal(zx_value props) {
  int open = !zxv_equal(u_get(props, "visible"), zxv_boolean(0));
  zx_value state = u_get(zxv_call1(gesture_ref, zxv_object()), "current"),
           type = u_get(props, "animationType");
  u_set(state, "set", u_at(zxv_call1(state_hook, zxv_null()), 1));
  if (!u_is_object(u_get(state, "value"))) {
    u_set(state, "value", anim_value(zxv_number(0)));
    u_number(state, "open", 0);
  }
  if (open != (u_num(state, "open") > 0)) {
    int moves = (u_is(type, "slide") || u_is(type, "fade")) &&
                !zxv_truth(host_sync(zxv_string("isReduceMotionEnabled"), zxv_array()));
    u_number(state, "open", open);
    u_set(state, "type", type);
    u_set(state, "moving", zxv_boolean(moves));
  }
  zxv_call2(manager_layout, zxv_bind(modal_move, state), zxv_list(zxv_boolean(open)));
  zxv_call2(system_effect, zxv_bind(modal_show, props), zxv_list(zxv_boolean(open)));
  int moving = zxv_truth(u_get(state, "moving"));
  zx_value shown = open ? props : u_get(state, "props"),
           bars = modal_bars(shown, (open || moving) && u_is_object(shown));
  zxv_call2(system_effect, zxv_bind(modal_reaches, bars),
            zxv_list(zxv_json_stringify(bars)));
  if (!open && !moving) {
    u_set(state, "props", zxv_undefined());
    return zxv_null();
  }
  if (open) {
    u_set(state, "props", props);
  } else {
    props = modal_leaving(state);
  }
  zx_value input = modal_input(props, open);
  u_set(input, "bars", bars);
  if (moving) {
    zx_value value = u_get(state, "value"), style = zxv_object();
    if (u_is(u_get(state, "type"), "fade")) {
      u_set(style, "opacity", value);
    } else {
      zx_value away = zxv_method1(
          value, "interpolate",
          zxv_record("inputRange", zxv_list(zxv_number(0), zxv_number(1)),
                     "outputRange",
                     zxv_list(u_get(window_size(), "height"), zxv_number(0))));
      u_set(style, "transform", zxv_list(zxv_record("translateY", away)));
    }
    u_set(input, "style", style);
  }
  return u_element(animated_dialog, input, zxv_array());
}

static zx_value safe_area(zx_value props) {
  if (!zxv_truth(android_host)) {
    return view(props);
  }
  zx_value inset = host_sync(zxv_string("safeArea"), zxv_array()), input = zxv_object(),
           style = zxv_object();
  merge(input, props);
  merge(style, u_read(props, "style"));
  const char *sides[] = {"paddingTop", "paddingBottom", "paddingLeft", "paddingRight"};
  for (size_t i = 0; i < 4; i++) {
    double n = u_num(inset, sides[i]);
    if (n > 0) {
      u_number(
          style, sides[i],
          n + anim_num(style, sides[i],
                       anim_num(style, i < 2 ? "paddingVertical" : "paddingHorizontal",
                                anim_num(style, "padding", 0))));
    }
  }
  u_set(input, "style", style);
  return view(input);
}

static zx_value keyboard_changed(zx_value setter, zx_value args) {
  return zxv_call1(setter, u_get(u_at(args, 0), "endCoordinates"));
}

static zx_value keyboard_unwatch(zx_value subscriptions, zx_value args) {
  (void)args;
  for (size_t i = 0; i < u_length(subscriptions); i++) {
    zxv_call0(u_get(u_at(subscriptions, i), "remove"));
  }
  return zxv_undefined();
}

static zx_value scroll_entry(zx_value props);

static const char *const keyboard_callbacks[][2] = {
    {"onKeyboardWillShow", "keyboardWillShow"},
    {"onKeyboardWillHide", "keyboardWillHide"},
    {"onKeyboardDidShow", "keyboardDidShow"},
    {"onKeyboardDidHide", "keyboardDidHide"}};

static zx_value scroll_subscribe(zx_value handlers, zx_value args) {
  (void)args;
  zx_value subscriptions = zxv_array();
  for (size_t i = 0; i < u_count(keyboard_callbacks); i++) {
    zx_value listener = u_at(handlers, i);
    if (u_is_function(listener)) {
      zx_value event = zxv_string(keyboard_callbacks[i][1]);
      u_push(subscriptions,
             observe_system(zxv_string("keyboard"), zxv_list(event, listener)));
    }
  }
  return zxv_bind(keyboard_unwatch, subscriptions);
}

static zx_value scroll_with_keyboard(zx_value props) {
  zx_value handlers = zxv_array();
  for (size_t i = 0; i < u_count(keyboard_callbacks); i++) {
    u_push(handlers, u_get(props, keyboard_callbacks[i][0]));
  }
  zxv_call2(system_effect, zxv_bind(scroll_subscribe, handlers), handlers);
  return scroll_entry(props);
}

static zx_value keyboard_scroll;

static int hears_keyboard(zx_value props) {
  for (size_t i = 0; i < u_count(keyboard_callbacks); i++) {
    if (u_is_function(u_get(props, keyboard_callbacks[i][0]))) {
      return 1;
    }
  }
  return 0;
}

static zx_value scroll_control(zx_value props) {
  return hears_keyboard(props) ? zxv_call1(keyboard_scroll, props)
                               : scroll_entry(props);
}

/* A KeyboardAvoidingView knows its own place and what the keyboard last told, and
 * keeps clear of it by the part of itself that the keyboard covers. */
static zx_value avoiding_box;

static zx_value avoid_update(zx_value state) {
  zx_value event = u_get(state, "event"), frame = u_get(state, "frame"),
           props = u_get(state, "props"), set = u_get(state, "set");
  double covered = 0, shown = u_num(state, "bottom");
  if (u_is_object(event) && u_is_object(frame)) {
    double top = u_num(u_get(event, "endCoordinates"), "screenY") -
                 u_num(props, "keyboardVerticalOffset");
    covered = u_max(0, u_num(frame, "y") + u_num(frame, "height") - top +
                           (u_is(u_get(props, "behavior"), "height") ? shown : 0));
  }
  if (covered == shown || !u_is_function(set)) {
    return zxv_undefined();
  }
  u_number(state, "bottom", covered);
  if (!zxv_equal(u_get(props, "enabled"), zxv_boolean(0))) {
    if (u_is_object(event) && u_num(event, "duration") > 0) {
      keyboard_layout(event);
    }
    zxv_call1(set, zxv_number(covered));
  }
  return zxv_undefined();
}

static zx_value avoid_shown(zx_value state, zx_value args) {
  u_set(state, "event", u_at(args, 0));
  return avoid_update(state);
}

static zx_value avoid_hidden(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "event", zxv_undefined());
  return avoid_update(state);
}

static zx_value avoid_placed(zx_value state, zx_value args) {
  zx_value event = u_at(args, 0), old = u_get(state, "frame"),
           frame = u_get(u_get(event, "nativeEvent"), "layout"),
           told = u_get(u_get(state, "props"), "onLayout");
  u_set(state, "frame", frame);
  if (!u_num(state, "whole")) {
    u_number(state, "whole", u_num(frame, "height"));
  }
  if (!u_is_object(old) || u_num(old, "height") != u_num(frame, "height")) {
    avoid_update(state);
  }
  return u_is_function(told) ? zxv_call1(told, event) : zxv_undefined();
}

static zx_value avoid_unwatch(zx_value watches, zx_value ignored) {
  (void)ignored;
  for (size_t i = 0; i < u_length(watches); i++) {
    zxv_method0(u_at(watches, i), "remove");
  }
  return zxv_undefined();
}

/* Only a phone has a keyboard to ask for its place. Elsewhere its events are enough. */
static zx_value avoid_hears(const char *event, zx_value listener) {
  zx_value name = zxv_string(event);
  return zxv_truth(android_host)
             ? observe_system(zxv_string("keyboard"), zxv_list(name, listener))
             : zxv_method2(system_events, "addListener", name, listener);
}

static zx_value avoid_watch(zx_value state, zx_value args) {
  (void)args;
  zx_value shown = keyboard_metrics();
  if (u_is_object(shown)) {
    u_set(state, "event", zxv_record("endCoordinates", shown));
    avoid_update(state);
  }
  return zxv_bind(
      avoid_unwatch,
      zxv_list(avoid_hears("keyboardDidShow", zxv_bind(avoid_shown, state)),
               avoid_hears("keyboardDidHide", zxv_bind(avoid_hidden, state))));
}

static zx_value instance_props(zx_value slot, zx_value args) {
  (void)args;
  return u_get(slot, "props");
}

static zx_value instance_made(zx_value slot, zx_value args) {
  (void)args;
  zx_value handle = zxv_object();
  zxv_define_property(handle, zxv_string("props"),
                      zxv_record("get", zxv_bind(instance_props, slot)));
  return handle;
}

/* What the reference of a component that React Native has as a class gives: an object
 * with its current PROPS. */
static void class_reference(zx_value props) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null());
  u_set(slot, "props", props);
  zxv_call3(list_imperative, u_get(props, "ref"), zxv_bind(instance_made, slot),
            zxv_list(slot));
}

static zx_value avoiding_view(zx_value props) {
  zx_value state = u_get(zxv_call1(gesture_ref, zxv_object()), "current"),
           hook = zxv_call1(state_hook, zxv_number(0)),
           behavior = u_get(props, "behavior");
  u_set(state, "props", props);
  u_set(state, "set", u_at(hook, 1));
  zxv_call2(system_effect, zxv_bind(avoid_watch, state), zxv_array());
  double bottom =
      zxv_equal(u_get(props, "enabled"), zxv_boolean(0)) ? 0 : u_num(state, "bottom");
  zx_value input = zxv_object(), style = zxv_object(), place = zxv_undefined();
  merge(input, props);
  u_set(input, "ref", zxv_undefined());
  class_reference(props);
  if (zxv_is_string(behavior)) {
    place = zxv_bind(avoid_placed, state);
    u_set(input, "onLayout", place);
  }
  if (u_is(behavior, "position")) {
    zx_value inner = zxv_record("style",
                                zxv_list(u_get(props, "contentContainerStyle"),
                                         zxv_record("position", zxv_string("relative"),
                                                    "bottom", zxv_number(bottom))),
                                "children", content(props));
    u_set(input, "children", u_children(view(inner)));
  } else if (u_is(behavior, "height") && u_is_object(u_get(state, "frame")) &&
             bottom > 0) {
    u_number(style, "height", u_max(0, u_num(state, "whole") - bottom));
    u_number(style, "flex", 0);
    u_set(input, "style", zxv_list(u_get(props, "style"), style));
  } else if (u_is(behavior, "padding")) {
    u_number(style, "paddingBottom", bottom);
    u_set(input, "style", zxv_list(u_get(props, "style"), style));
  }
  return zxv_call1(avoiding_box, input);
}

static zx_value progress_frame(zx_value state, zx_value args) {
  (void)args;
  zx_value set = u_get(state, "set");
  if (u_is_function(set)) {
    double time = zxv_now() / 1000;
    zxv_call1(set, zxv_number(time - floor(time)));
    after_delay(50, progress_frame, state);
  }
  return zxv_undefined();
}

static zx_value progress_cancel(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "set", zxv_undefined());
  return zxv_undefined();
}

static zx_value progress_start(zx_value set, zx_value args) {
  (void)args;
  if (!u_is_function(set)) {
    return zxv_undefined();
  }
  zx_value state = zxv_record("set", set);
  after_delay(50, progress_frame, state);
  return zxv_bind(progress_cancel, state);
}

static zx_value progress_indicator(zx_value props) {
  int active = !zxv_equal(u_get(props, "animating"), zxv_boolean(0));
  int spinning = active && !zxv_equal(u_get(props, "indeterminate"), zxv_boolean(0));
  zx_value state = zxv_call1(state_hook, zxv_number(0));
  zxv_call2(system_effect,
            zxv_bind(progress_start, spinning ? u_at(state, 1) : zxv_undefined()),
            zxv_list(zxv_boolean(spinning)));
  zx_value color = u_get(props, "color"), size = u_get(props, "size"),
           kind = u_get(props, "styleAttr");
  color = color_css(color);
  if (!zxv_is_string(color)) {
    color = zxv_string("#1976d2");
  }
  double d = zxv_is_number(size) ? u_value_number(size)
                                 : (u_is(size, "large") || u_is(kind, "Large") ||
                                            u_is(kind, "LargeInverse")
                                        ? 48
                                        : 24);
  int line = u_is(kind, "Horizontal");
  double phase = u_at_number(state, 0),
         value = u_min(1, u_max(0, u_num(props, "progress")));
  zx_value style = zxv_record("height", zxv_number(line ? 4 : d), "width",
                              line ? zxv_string("100%") : zxv_number(d), "overflow",
                              zxv_string("hidden"));
  merge(style, u_read(props, "style"));
  /* Everything else is that of a view. */
  zx_value own = zxv_object();
  merge(own, props);
  u_set(own, "style", style);
  u_set(own, "color", zxv_undefined());
  zx_value attrs = attributes(own, BOX_VIEW);
  if (u_is_undefined(u_get(attrs, "role"))) {
    u_set(attrs, "role", zxv_string("progressbar"));
  }
  u_set(attrs, "_rnLeaf", zxv_boolean(1));
  if (!spinning && u_is_undefined(u_get(attrs, "aria-valuenow"))) {
    u_number(attrs, "aria-valuenow", value * 100);
    u_number(attrs, "aria-valuemin", 0);
    u_number(attrs, "aria-valuemax", 100);
  }
  zx_value children = zxv_array();
  if (active && line) {
    add_style(attrs,
              zxv_record("backgroundColor", zxv_string("rgba(128, 128, 128, 0.22)")));
    zx_value bar =
        zxv_record("backgroundColor", color, "height", zxv_string("100%"), "width",
                   u_suffix(zxv_number(spinning ? 32 : value * 100), "%"), "marginLeft",
                   u_suffix(zxv_number(spinning ? phase * 132 - 32 : 0), "%"));
    u_push(children, view(zxv_record("style", bar)));
  } else if (active) {
    /* Build the arc explicitly. The Android vector backend draws circle
     * outlines continuously even when stroke-dasharray is present. */
    double sweep = spinning ? 0.68 : value;
    zx_value path = zxv_string("");
    for (int i = 0; i <= 24; i++) {
      double angle = (phase + sweep * i / 24 - 0.25) * 6.283185307179586;
      path = u_suffix(path, i == 0 ? "M" : "L");
      path = zxv_concat(path,
                        zxv_to_string(zxv_number(floor(20 + 17 * cos(angle) + 0.5))));
      path = zxv_concat(u_suffix(path, " "),
                        zxv_to_string(zxv_number(floor(20 + 17 * sin(angle) + 0.5))));
    }
    zx_value ring = zxv_record("d", path, "stroke", zxv_string("currentColor"), "fill",
                               zxv_string("none"), "stroke-width", zxv_number(4),
                               "stroke-linecap", zxv_string("round"));
    zx_value svg = zxv_record("width", zxv_number(d), "height", zxv_number(d),
                              "viewBox", zxv_string("0 0 40 40"), "style",
                              u_suffix(zxv_concat(zxv_string("color:"), color), ";"));
    u_push(children,
           u_element(zxv_string("svg"), svg,
                     u_children(u_element(zxv_string("path"), ring, zxv_array()))));
  }
  return native_box("div", attrs, children);
}

/* ActivityIndicator forwards its ref to the progress host, while style and
 * layout notifications belong to the enclosing view. */
static zx_value activity_indicator(zx_value props) {
  zx_value size = u_read(props, "size"), inner = zxv_object();
  zx_value style = zxv_record("alignItems", zxv_string("center"), "justifyContent",
                              zxv_string("center"));
  merge(style, flatten(u_read(props, "style")));
  merge(inner, props);
  u_set(inner, "size",
        zxv_is_number(size) ? size : zxv_number(u_is(size, "large") ? 36 : 20));
  u_set(inner, "style", u_get(props, "spinnerStyle"));
  u_set(inner, "spinnerStyle", zxv_undefined());
  u_set(inner, "placeHandler", zxv_undefined());
  u_set(inner, "indeterminate", zxv_boolean(1));
  return view(zxv_record("style", style, "placeHandler", u_get(props, "placeHandler"),
                         "children", progress_indicator(inner)));
}
