/* Pull to refresh looks and moves as in Android's SwipeRefreshLayout, which React
 * Native uses: a disc with an arc comes down over the list, and the list stays. */

enum { REFRESH_REACH = 64, REFRESH_MOVES = 200, REFRESH_SHRINKS = 150 };

/* Without the scroll view that it belongs to the control shows only its children. */
static zx_value refresh_control(zx_value props) {
  zx_value children = content(props);
  return u_element(
      zxv_string("div"),
      zxv_record("refreshOptions", props, "style",
                 u_length(children) ? zxv_undefined() : zxv_string("display:none;")),
      children);
}

static int refresh_is(zx_value state, const char *mode) {
  return u_is(u_get(state, "mode"), mode);
}

static void refresh_goes(zx_value state, const char *mode) {
  zx_value set = u_get(state, "set");
  double turn = u_num(state, "turn") + 1;
  u_set(state, "mode", zxv_string(mode));
  u_number(state, "turn", turn);
  if (u_is_function(set)) {
    zxv_call1(set, zxv_number(turn));
  }
}

static zx_value refresh_hidden(zx_value state, zx_value args) {
  (void)args;
  if (refresh_is(state, "back") || refresh_is(state, "shrinks")) {
    refresh_goes(state, "");
  }
  return zxv_undefined();
}

static void refresh_ends(zx_value state) {
  refresh_goes(state, "shrinks");
  after_delay(REFRESH_SHRINKS, refresh_hidden, state);
}

static int refresh_runs(zx_value state) {
  return zxv_truth(u_read(u_get(state, "config"), "refreshing"));
}

/* An app that doesn't say that it refreshes gets its list back. */
static zx_value refresh_answered(zx_value state, zx_value args) {
  (void)args;
  if (refresh_is(state, "asks") && !refresh_runs(state)) {
    refresh_ends(state);
  } else if (refresh_is(state, "asks")) {
    refresh_goes(state, "runs");
  }
  return zxv_undefined();
}

static zx_value refresh_asks(zx_value state, zx_value args) {
  (void)args;
  zx_value handler = u_get(u_get(state, "config"), "onRefresh");
  if (u_is_function(handler)) {
    zxv_call0(handler);
  }
  after_delay(0, refresh_answered, state);
  return zxv_undefined();
}

/* The disc comes half as far as the finger. */
static void refresh_pulled(zx_value state, double distance, int released) {
  u_number(state, "distance", distance / 2);
  if (!released) {
    refresh_goes(state, "pulled");
  } else if (distance / 2 > REFRESH_REACH) {
    refresh_goes(state, "asks");
    after_delay(REFRESH_MOVES, refresh_asks, state);
  } else {
    refresh_goes(state, "back");
    after_delay(REFRESH_MOVES, refresh_hidden, state);
  }
}

static int refresh_ready(zx_value state) {
  return !refresh_runs(state) && !refresh_is(state, "asks") &&
         !zxv_equal(u_read(u_get(state, "config"), "enabled"), zxv_boolean(0));
}

static zx_value refresh_phase(zx_value props, zx_value args) {
  zx_value event = u_at(args, 0), phase = u_get(event, "phase"),
           state = u_get(props, "refreshState");
  int released = u_is(phase, "pulled");
  if (!released && !u_is(phase, "pull")) {
    return scroll_phase(props, args);
  }
  refresh_pulled(state, u_num(event, "distance"), released);
  return zxv_boolean(1);
}

/* Off Android a mouse pulls, which scrolls nothing itself. */
static zx_value refresh_pointer(zx_value binding, zx_value args) {
  zx_value state = u_get(binding, "state"), op = u_get(binding, "op"),
           from = u_get(state, "from");
  double y = u_num(u_at(args, 0), "clientY");
  if (u_is(op, "down")) {
    int top =
        refresh_ready(state) && u_num(zxv_bounds(u_get(binding, "id")), "scrollY") <= 0;
    u_set(state, "from", top ? zxv_number(y) : zxv_undefined());
    return zxv_undefined();
  }
  double distance = zxv_is_number(from) ? y - u_value_number(from) - 8 : 0;
  int pulled = refresh_is(state, "pulled");
  if (u_is(op, "move")) {
    if (distance <= 0 && !pulled) {
      return zxv_boolean(0);
    }
    refresh_pulled(state, u_max(0, distance), 0);
    return zxv_undefined();
  }
  u_set(state, "from", zxv_undefined());
  if (pulled) {
    refresh_pulled(state, u_is(op, "up") ? u_max(0, distance) : 0, 1);
  }
  return zxv_undefined();
}

static void refresh_mouse(zx_value props, zx_value state) {
  static const char *const events[][2] = {{"onPointerDown", "down"},
                                          {"onPointerMove", "move"},
                                          {"onPointerUp", "up"},
                                          {"onPointerCancel", "cancel"}};
  zx_value id = view_id(props);
  id = u_is_undefined(id) ? u_read(props, "testID") : id;
  if (!zxv_is_string(id)) {
    id = u_get(state, "id");
    if (!zxv_is_string(id)) {
      last_handle = zxv_number(u_value_number(last_handle) + 1);
      id = zxv_concat(zxv_string("rn-scroll-"), zxv_to_string(last_handle));
      u_set(state, "id", id);
    }
    u_set(props, "id", id);
  }
  zx_value extra = zxv_object();
  for (size_t i = 0; i < u_count(events); i++) {
    u_set(extra, events[i][0],
          zxv_bind(refresh_pointer, zxv_record("state", state, "id", id, "op",
                                               zxv_string(events[i][1]))));
  }
  u_set(props, "refreshMouse", extra);
}

static zx_value path_point(zx_value path, const char *op, double x, double y) {
  path = u_number_suffix(u_suffix(path, op), floor(x * 100 + 0.5) / 100, " ");
  return u_number_suffix(path, floor(y * 100 + 0.5) / 100, "");
}

/* The arc of a disc of the size SIZE, from FROM on, and at its end an arrow of the part
 * ARROW. Angles are parts of a turn. */
static zx_value refresh_arc(double size, double from, double length, double arrow,
                            zx_value color) {
  const double turn = 6.283185307179586;
  int large = size > 40;
  double middle = size / 2, radius = large ? 11 : 7.5, line = large ? 3 : 2.5,
         wide = (large ? 6 : 5) * arrow, high = (large ? 6 : 5) * arrow;
  /* A drawing knows few ways to write a color, but takes over that of its style. */
  zx_value path = zxv_string(""), children = zxv_array(),
           paint = zxv_string("currentColor");
  for (int i = 0; i <= 24; i++) {
    double angle = (from + length * i / 24) * turn;
    path = path_point(path, i ? "L" : "M", middle + radius * cos(angle),
                      middle + radius * sin(angle));
  }
  u_push(children,
         u_element(zxv_string("path"),
                   zxv_record("d", path, "stroke", paint, "fill", zxv_string("none"),
                              "stroke-width", zxv_number(line), "stroke-linecap",
                              zxv_string("square")),
                   zxv_array()));
  if (arrow > 0) {
    double angle = (from + length) * turn, across = cos(angle), down = sin(angle);
    const double points[][2] = {{radius - wide, 0}, {radius + wide, 0}, {radius, high}};
    zx_value head = zxv_string("");
    for (int i = 0; i < 3; i++) {
      double x = points[i][0], y = points[i][1] + line / 2;
      head = path_point(head, i ? "L" : "M", middle + x * across - y * down,
                        middle + x * down + y * across);
    }
    u_push(children,
           u_element(zxv_string("path"),
                     zxv_record("d", u_suffix(head, "Z"), "fill", paint), zxv_array()));
  }
  zx_value box = u_number_suffix(zxv_string("0 0 "), size, " ");
  return u_element(zxv_string("svg"),
                   zxv_record("width", zxv_number(size), "height", zxv_number(size),
                              "viewBox", u_number_suffix(box, size, ""), "style",
                              u_suffix(zxv_concat(zxv_string("color:"), color), ";")),
                   children);
}

/* The arc grows from its end, then shrinks from its start, while it turns: the way of
 * Android's CircularProgressDrawable. */
enum { REFRESH_ROUND = 1332 };

static zx_value refresh_color(zx_value colors, double index) {
  size_t count = u_length(colors);
  zx_value color = count ? color_rgba(u_at(colors, (size_t)fmod(index, (double)count)))
                         : zxv_undefined();
  return zxv_is_number(color) ? color : zxv_number(255);
}

static zx_value refresh_spins(zx_value state, double size, zx_value colors) {
  /* The first frame precedes the effect that starts the animation clock. */
  zx_value began = u_get(state, "began");
  double elapsed = zxv_is_number(began) ? zxv_now() - u_value_number(began) : 0;
  double rounds = elapsed / REFRESH_ROUND, round = floor(rounds), part = rounds - round,
         from = 0, length = 0;
  if (part < 0.5) {
    length = 0.79 * easing_curve(2 * part, 0.4, 0, 0.2, 1) + 0.01;
  } else {
    length = 0.79 * (1 - easing_curve(2 * part - 1, 0.4, 0, 0.2, 1)) + 0.01;
    from = 0.79 - length;
  }
  from += round * 0.78 + rounds * (0.21 + 0.6);
  zx_value color = refresh_color(colors, round),
           next = refresh_color(colors, round + 1);
  double value = u_value_number(color), other = u_value_number(next),
         mixed = u_max(0, part - 0.75) * 4, bytes[4], unit = 16777216;
  for (int i = 0; i < 4; i++, unit /= 256) {
    bytes[i] = color_byte(value, unit) +
               (color_byte(other, unit) - color_byte(value, unit)) * mixed;
  }
  return refresh_arc(size, from - floor(from), length, 0,
                     rgba_text(bytes[0], bytes[1], bytes[2], bytes[3] / 255));
}

static int refresh_turning(zx_value state) {
  return refresh_is(state, "asks") || refresh_is(state, "runs") ||
         refresh_is(state, "grows") || refresh_is(state, "shrinks");
}

static zx_value refresh_turns(zx_value state, zx_value args) {
  (void)args;
  zx_value set = u_get(state, "set");
  if (!refresh_turning(state) || !u_is_function(set) ||
      zxv_truth(u_get(state, "gone"))) {
    u_set(state, "began", zxv_undefined());
    return zxv_undefined();
  }
  double turn = u_num(state, "turn") + 1;
  u_number(state, "turn", turn);
  zxv_call1(set, zxv_number(turn));
  after_delay(16, refresh_turns, state);
  return zxv_undefined();
}

static zx_value refresh_gone(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "gone", zxv_boolean(1));
  return zxv_undefined();
}

static zx_value refresh_there(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "gone", zxv_boolean(0));
  if (refresh_turning(state) && !zxv_is_number(u_get(state, "began"))) {
    u_number(state, "began", zxv_now());
    after_delay(16, refresh_turns, state);
  }
  return zxv_bind(refresh_gone, state);
}

static zx_value refresh_disc(zx_value props) {
  zx_value state = u_get(props, "state"), config = u_get(state, "config");
  u_set(state, "set", u_at(zxv_call1(state_hook, zxv_number(0)), 1));
  zxv_call2(system_effect, zxv_bind(refresh_there, state),
            zxv_list(zxv_boolean(refresh_turning(state))));
  if (refresh_is(state, "") || u_is_undefined(u_get(state, "mode"))) {
    return zxv_null();
  }
  zx_value colors = u_read(config, "colors"),
           ground = color_css(u_read(config, "progressBackgroundColor"));
  if (!zxv_is_string(ground)) {
    ground = zxv_string("#fafafa");
  }
  zx_value size = u_read(config, "size");
  double large = u_is(size, "large") || zxv_equal(size, zxv_number(0)) ? 56 : 40,
         start = u_num(config, "progressViewOffset") - large,
         distance = u_num(state, "distance"), part = u_min(1, distance / REFRESH_REACH),
         far = u_min(u_max(0, distance - REFRESH_REACH), 2 * REFRESH_REACH) /
               REFRESH_REACH / 4,
         tension = (far - far * far) * 2, shown = u_max(part - 0.4, 0) * 5 / 3;
  int pulled = refresh_is(state, "pulled"), back = refresh_is(state, "back"),
      spins = !pulled && !back;
  double top = start;
  if (pulled) {
    top += floor(REFRESH_REACH * (part + tension * 2));
  } else if (spins) {
    top += REFRESH_REACH;
  }
  zx_value arc =
      spins ? refresh_spins(state, large, colors)
            : refresh_arc(large, (-0.25 + 0.4 * shown + tension * 2) / 2, 0.8 * shown,
                          shown, color_css(refresh_color(colors, 0)));
  zx_value look =
      zxv_record("width", zxv_number(large), "height", zxv_number(large),
                 "borderRadius", zxv_number(large / 2), "backgroundColor", ground);
  u_set(look, "boxShadow", zxv_string("0px 2px 4px rgba(0, 0, 0, 0.3)"));
  zx_value disc = view(
      zxv_record("style", look, "children",
                 view(zxv_record("style",
                                 zxv_record("flex", zxv_number(1), "opacity",
                                            zxv_number(!spins && part < 1 ? 0.3 : 1)),
                                 "children", arc)),
                 "className",
                 refresh_is(state, "shrinks") ? zxv_string("rn-view rn-shrinks")
                 : refresh_is(state, "grows") ? zxv_string("rn-view rn-grows")
                                              : zxv_undefined()));
  zx_value place =
      zxv_record("position", zxv_string("absolute"), "top", zxv_number(0), "left",
                 zxv_string("50%"), "marginLeft", zxv_number(-large / 2));
  u_set(place, "transform", u_number_suffix(zxv_string("translateY("), top, "px)"));
  return view(zxv_record(
      "style", place, "pointerEvents", zxv_string("none"), "className",
      pulled ? zxv_undefined() : zxv_string("rn-view rn-settles"), "children", disc));
}

static zx_value refresh_disc_view;

/* The control takes the place of the scroll view in the layout, as on Android. */
static zx_value refresh_view(zx_value props) {
  static const char *const outside[] = {"margin",
                                        "marginHorizontal",
                                        "marginVertical",
                                        "marginBottom",
                                        "marginTop",
                                        "marginLeft",
                                        "marginRight",
                                        "flex",
                                        "flexGrow",
                                        "flexShrink",
                                        "flexBasis",
                                        "alignSelf",
                                        "height",
                                        "minHeight",
                                        "maxHeight",
                                        "width",
                                        "minWidth",
                                        "maxWidth",
                                        "position",
                                        "left",
                                        "right",
                                        "bottom",
                                        "top",
                                        "transform",
                                        "rowGap",
                                        "columnGap",
                                        "gap",
                                        "transformOrigin"};
  zx_value state = zxv_call1(gesture_ref, zxv_null()),
           control = u_read(props, "refreshControl"), input = zxv_object(),
           outer = zxv_object(), inner = zxv_object(), config = u_get(control, "props"),
           drawn = u_get(config, "refreshOptions");
  int ran = zxv_truth(u_get(state, "ran"));
  /* A control that an element of its own draws has them one level deeper. */
  u_set(state, "config", u_is_undefined(drawn) ? config : drawn);
  class_reference(u_get(state, "config"));
  int runs = refresh_runs(state);
  u_set(state, "ran", zxv_boolean(runs));
  if (runs && !ran && !refresh_is(state, "asks")) {
    refresh_goes(state, "grows");
  } else if (!runs && ran) {
    refresh_ends(state);
  }
  merge(inner, u_read(props, "style"));
  for (size_t i = 0; i < u_count(outside); i++) {
    zx_value name = zxv_string(outside[i]), value = zxv_get(inner, name);
    if (!u_is_undefined(value)) {
      zxv_set(outer, name, value);
      zxv_delete_property(inner, name);
    }
  }
  u_set(outer, "overflow", zxv_string("hidden"));
  merge(input, props);
  u_set(input, "style", inner);
  u_set(input, "refreshState", state);
  if (!zxv_truth(android_host)) {
    refresh_mouse(input, state);
  }
  /* The outer view is the control, with all that it has of a view. */
  zx_value whole = zxv_object();
  merge(whole, u_get(state, "config"));
  if (u_is_function(u_get(whole, "onLayout"))) {
    if (!zxv_is_number(u_get(state, "_nativeTag"))) {
      last_handle = zxv_number(u_value_number(last_handle) + 1);
      u_set(state, "_nativeTag", last_handle);
    }
    watch_layout(whole, state);
  }
  u_set(whole, "ref", zxv_undefined());
  u_set(whole, "style", outer);
  u_set(whole, "className", zxv_string("rn-view rn-refreshes"));
  u_set(
      whole, "children",
      zxv_list(scroll_view(input),
               u_element(refresh_disc_view, zxv_record("state", state), zxv_array())));
  return view(whole);
}

static zx_value refreshing_scroll;

static zx_value managed_scroll(zx_value props) {
  if (zxv_truth(u_get(props, "refreshControl")) &&
      !zxv_truth(u_get(props, "horizontal"))) {
    return zxv_call1(refreshing_scroll, props);
  }
  return scroll_view(props);
}
