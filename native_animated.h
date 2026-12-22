/* Scalar channels are shared by Value, ValueXY and Color. Each running
 * animation owns a token so a stale frame cannot clobber a new animation. */
static zx_value anim_ref;

/* The components a platform view stands for, in the order View, Text, Image and
 * ScrollView, and the number of React state updates so far. */
static zx_value anim_hosts, react_updates;

/* A frame time that never arrives. */
#define ANIM_IDLE 9007199254740991.0

static double anim_num(zx_value record, const char *name, double initial) {
  zx_value v = u_get(record, name);
  return zxv_is_number(v) ? u_value_number(v) : initial;
}

static zx_value anim_read(zx_value v) {
  if (!u_is_object(v)) {
    return v;
  }
  zx_value getter = u_get(v, "__getValue");
  return u_is_function(getter) ? zxv_call0(getter) : v;
}

static zx_value anim_get(zx_value node, zx_value args) {
  (void)args;
  if (u_is_object(u_get(node, "x"))) {
    return zxv_record("x", anim_read(u_get(node, "x")), "y",
                      anim_read(u_get(node, "y")));
  }
  if (u_is_object(u_get(node, "r"))) {
    return rgba_text(u_value_number(anim_read(u_get(node, "r"))),
                     u_value_number(anim_read(u_get(node, "g"))),
                     u_value_number(anim_read(u_get(node, "b"))),
                     u_value_number(anim_read(u_get(node, "a"))));
  }
  return zxv_number(u_num(node, "base") + u_num(node, "offset"));
}

static zx_value anim_channels(zx_value node) {
  if (u_is_object(u_get(node, "x"))) {
    return zxv_list(zxv_string("x"), zxv_string("y"));
  }
  if (u_is_object(u_get(node, "r"))) {
    return zxv_list(zxv_string("r"), zxv_string("g"), zxv_string("b"), zxv_string("a"));
  }
  return zxv_undefined();
}

static zx_value anim_components(zx_value node, zx_value v) {
  v = anim_read(v);
  if (!u_is_object(u_get(node, "r")) || u_is_object(v)) {
    return v;
  }
  zx_value rgba = color_rgba(v);
  if (!zxv_is_number(rgba)) {
    zxv_throw(zxv_error(zxv_string("Invalid Animated.Color")));
  }
  double n = u_value_number(rgba);
  return zxv_record(
      "r", zxv_number(color_byte(n, 16777216)), "g", zxv_number(color_byte(n, 65536)),
      "b", zxv_number(color_byte(n, 256)), "a", zxv_number(color_byte(n, 1) / 255));
}

static void anim_notify(zx_value node) {
  u_number(node, "revision", u_num(node, "revision") + 1);
  zx_value listeners = u_get(node, "listeners");
  size_t count = u_length(listeners);
  if (!count) {
    return;
  }
  zx_value value = anim_read(node);
  if (!u_is_object(u_get(node, "x"))) {
    value = zxv_record("value", value);
  }
  for (size_t i = 0; i < count; i++) {
    zxv_call1(u_get(u_at(listeners, i), "fn"), value);
  }
}

static zx_value anim_listen(zx_value node, zx_value args) {
  zx_value number = zxv_number(u_num(node, "serial") + 1), id = zxv_to_string(number);
  u_set(node, "serial", number);
  u_push(u_get(node, "listeners"), zxv_record("id", id, "fn", u_at(args, 0)));
  return id;
}

static zx_value anim_remove(zx_value node, zx_value args) {
  zx_value keep = zxv_array(), listeners = u_get(node, "listeners");
  for (size_t i = 0; i < u_length(listeners); i++) {
    zx_value entry = u_at(listeners, i);
    if (!zxv_equal(u_get(entry, "id"), u_at(args, 0))) {
      u_push(keep, entry);
    }
  }
  u_set(node, "listeners", keep);
  return zxv_undefined();
}

static zx_value anim_clear(zx_value node, zx_value args) {
  (void)args;
  u_set(node, "listeners", zxv_array());
  return zxv_undefined();
}

static zx_value anim_has(zx_value node, zx_value args) {
  (void)args;
  return zxv_boolean(u_length(u_get(node, "listeners")) > 0);
}

static void anim_finish(zx_value node, int finished) {
  zx_value active = u_get(node, "active");
  if (!u_is_object(active)) {
    return;
  }
  u_set(node, "active", zxv_undefined());
  zx_value fn = u_get(active, "callback");
  if (u_is_function(fn)) {
    zxv_call1(fn, zxv_record("finished", zxv_boolean(finished)));
  }
}

static zx_value anim_change(zx_value binding, zx_value args) {
  zx_value node = u_get(binding, "node"), op = u_get(binding, "op"),
           input = u_at(args, 0);
  int stop = u_is(op, "stopAnimation"), reset = u_is(op, "resetAnimation");
  if (stop || reset || u_is(op, "setValue")) {
    anim_finish(node, 0);
  }
  zx_value keys = anim_channels(node);
  if (u_length(keys)) {
    zx_value parts = (stop || reset || u_is_undefined(input))
                         ? zxv_undefined()
                         : anim_components(node, input);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i), channel = zxv_get(node, key);
      zxv_call1(zxv_get(channel, op),
                u_is_object(parts) ? zxv_get(parts, key) : zxv_undefined());
    }
  } else if (reset) {
    u_set(node, "base", u_get(node, "initial"));
  } else if (u_is(op, "setValue")) {
    u_set(node, "base", input);
  } else if (u_is(op, "setOffset")) {
    u_set(node, "offset", input);
  } else if (!stop) {
    zx_value sum = anim_read(node);
    int flatten_value = u_is(op, "flattenOffset");
    u_set(node, "base", flatten_value ? sum : zxv_number(0));
    u_set(node, "offset", flatten_value ? zxv_number(0) : sum);
  }
  if (!stop) {
    anim_notify(node);
  }
  if ((stop || reset) && u_is_function(input)) {
    zxv_call1(input, anim_read(node));
  }
  return zxv_undefined();
}

static zx_value anim_layout(zx_value node, zx_value args) {
  (void)args;
  return zxv_record("left", u_get(node, "x"), "top", u_get(node, "y"));
}

static zx_value anim_translate(zx_value node, zx_value args) {
  (void)args;
  return zxv_list(zxv_record("translateX", u_get(node, "x")),
                  zxv_record("translateY", u_get(node, "y")));
}

static zx_value anim_range(zx_value state, zx_value args) {
  (void)args;
  zx_value config = u_get(state, "config"), ins = u_get(config, "inputRange"),
           outs = u_get(config, "outputRange");
  double x = u_value_number(anim_read(u_get(state, "parent")));
  size_t i = 0;
  while (i + 2 < u_length(ins) && x > u_at_number(ins, i + 1)) {
    i++;
  }
  double a = u_at_number(ins, i), b = u_at_number(ins, i + 1);
  if (x < a || x > b) {
    zx_value mode = u_get(config, x < a ? "extrapolateLeft" : "extrapolateRight");
    if (u_is_undefined(mode)) {
      mode = u_get(config, "extrapolate");
    }
    if (u_is(mode, "identity")) {
      return zxv_number(x);
    }
    if (u_is(mode, "clamp")) {
      x = x < a ? a : b;
    }
  }
  double t = a == b ? (x > a ? 1 : 0) : (x - a) / (b - a);
  zx_value ease = u_get(config, "easing");
  if (u_is_function(ease)) {
    t = u_value_number(zxv_call1(ease, zxv_number(t)));
  }
  double from = u_at_number(outs, i), to = u_at_number(outs, i + 1);
  return zxv_number(from + (to - from) * t);
}

static zx_value anim_interpolate(zx_value node, zx_value args) {
  zx_value config = u_at(args, 0), ins = u_get(config, "inputRange"),
           outs = u_get(config, "outputRange");
  if (u_length(ins) < 2 || u_length(ins) != u_length(outs)) {
    zxv_throw(zxv_error(zxv_string("Invalid interpolation ranges")));
  }
  for (size_t i = 0; i < u_length(ins); i++) {
    if (!zxv_is_number(u_at(outs, i)) ||
        (i && u_at_number(ins, i) < u_at_number(ins, i - 1))) {
      zxv_throw(zxv_error(zxv_string("Expected numeric ranges with ordered inputs")));
    }
  }
  zx_value result = zxv_record("parent", node, "config", config);
  u_set(result, "__getValue", zxv_bind(anim_range, result));
  u_set(result, "interpolate", zxv_bind(anim_interpolate, result));
  return result;
}

static zx_value anim_value(zx_value initial) {
  zx_value node =
      zxv_record("base", initial, "initial", initial, "offset", zxv_number(0),
                 "listeners", zxv_array(), "serial", zxv_number(0));
  u_set(node, "__getValue", zxv_bind(anim_get, node));
  u_set(node, "addListener", zxv_bind(anim_listen, node));
  u_set(node, "removeListener", zxv_bind(anim_remove, node));
  u_set(node, "removeAllListeners", zxv_bind(anim_clear, node));
  u_set(node, "hasListeners", zxv_bind(anim_has, node));
  u_set(node, "interpolate", zxv_bind(anim_interpolate, node));
  const char *ops[] = {"setValue",      "setOffset",     "extractOffset",
                       "flattenOffset", "stopAnimation", "resetAnimation"};
  for (size_t i = 0; i < u_count(ops); i++) {
    u_set(node, ops[i],
          zxv_bind(anim_change, zxv_record("node", node, "op", zxv_string(ops[i]))));
  }
  return node;
}

static zx_value anim_xy(zx_value initial) {
  zx_value node = anim_value(zxv_number(0));
  const char *keys[] = {"x", "y"};
  for (size_t i = 0; i < 2; i++) {
    zx_value channel = u_is_object(initial) ? u_get(initial, keys[i]) : zxv_number(0);
    channel = u_is_object(channel) ? channel : anim_value(channel);
    /* A style often reads one axis while the animation runs on the pair. */
    u_set(channel, "pair", node);
    u_set(node, keys[i], channel);
  }
  u_set(node, "getLayout", zxv_bind(anim_layout, node));
  u_set(node, "getTranslateTransform", zxv_bind(anim_translate, node));
  return node;
}

static zx_value anim_color(zx_value initial) {
  zx_value node = anim_value(zxv_number(0));
  u_set(node, "r", zxv_object());
  zx_value parts =
      anim_components(node, u_is_undefined(initial) ? zxv_string("black") : initial);
  const char *keys[] = {"r", "g", "b", "a"};
  for (size_t i = 0; i < 4; i++) {
    zx_value channel = u_get(parts, keys[i]);
    u_set(node, keys[i], u_is_object(channel) ? channel : anim_value(channel));
  }
  return node;
}

static zx_value anim_hook(zx_value construct, zx_value args) {
  zx_value ref = zxv_call1(anim_ref, zxv_null());
  if (u_is_null(u_get(ref, "current"))) {
    u_set(ref, "current", zxv_call1(construct, u_at(args, 0)));
  }
  return u_get(ref, "current");
}

static void anim_write(zx_value node, zx_value keys, zx_value from, zx_value to,
                       double t) {
  if (!u_length(keys)) {
    double start = u_value_number(from);
    u_number(node, "base", start + (u_value_number(to) - start) * t);
  } else {
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      anim_write(zxv_get(node, key), zxv_undefined(), zxv_get(from, key),
                 zxv_get(to, key), t);
    }
  }
  anim_notify(node);
}

/* Move RUN to ELAPSED milliseconds after its start. */
static void anim_advance(zx_value run, double elapsed) {
  zx_value node = u_get(run, "node"), config = u_get(run, "config");
  if (elapsed < 0) {
    return;
  }
  int done;
  double t;
  if (zxv_truth(u_get(config, "decayRate"))) {
    double rate = u_num(config, "decayRate"),
           factor = pow(2.718281828459045, -rate * elapsed);
    done = fabs(u_num(config, "velocity") * factor) < 0.001;
    t = 1 - factor;
  } else if (zxv_truth(u_get(run, "spring"))) {
    double stiffness = anim_num(config, "stiffness", 100),
           damping = anim_num(config, "damping", 10),
           mass = anim_num(config, "mass", 1);
    double delta = (elapsed - u_num(run, "last")) / 1000,
           velocity = u_num(run, "velocity");
    if (delta > 0.064) {
      delta = 0.064;
    }
    t = u_num(run, "position");
    while (delta > 0) {
      double step = delta > 0.001 ? 0.001 : delta;
      velocity += (stiffness * (1 - t) - damping * velocity) / mass * step;
      t += velocity * step;
      delta -= step;
    }
    u_number(run, "velocity", velocity);
    u_number(run, "position", t);
    u_number(run, "last", elapsed);
    done = (fabs(velocity) <= anim_num(config, "restSpeedThreshold", 0.001) &&
            fabs(1 - t) <= anim_num(config, "restDisplacementThreshold", 0.001)) ||
           (t >= 1 && zxv_truth(u_get(config, "overshootClamping")));
  } else {
    double duration = anim_num(config, "duration", 500);
    done = elapsed >= duration;
    t = done ? 1 : elapsed / duration;
    zx_value curve = u_get(config, "easing");
    if (!done) {
      t = u_is_function(curve)
              ? u_value_number(zxv_call1(curve, zxv_number(t)))
              : (t < 0.5 ? easing_ease(t * 2) / 2 : 1 - easing_ease((1 - t) * 2) / 2);
    }
  }
  anim_write(node, u_get(run, "keys"), u_get(run, "from"), u_get(run, "to"),
             done ? 1 : t);
  if (done && zxv_equal(u_get(node, "active"), run)) {
    anim_finish(node, 1);
  }
}

/* A value that no mounted view draws still has to reach its end, for example
 * the pause of a sequence. A view takes over as soon as it draws the value. */
static zx_value anim_tick(zx_value run, zx_value ignored) {
  (void)ignored;
  zx_value node = u_get(run, "node");
  u_set(run, "timed", zxv_boolean(0));
  if (!zxv_equal(u_get(node, "active"), run) || u_num(node, "views") > 0) {
    return zxv_undefined();
  }
  anim_advance(run, zxv_now() - u_num(run, "start"));
  if (zxv_equal(u_get(node, "active"), run)) {
    u_set(run, "timed", zxv_boolean(1));
    zxv_method1(zxv_delay(zxv_number(16)), "then", zxv_bind(anim_tick, run));
  }
  return zxv_undefined();
}

static zx_value anim_start(zx_value animation, zx_value args) {
  zx_value node = u_get(animation, "node"), config = u_get(animation, "config"),
           keys = anim_channels(node);
  anim_finish(node, 0);
  zx_value from = u_get(node, "base"),
           to = anim_components(node, u_get(config, "toValue"));
  if (u_length(keys)) {
    from = zxv_object();
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      zxv_set(from, key, u_get(zxv_get(node, key), "base"));
    }
  }
  if (zxv_truth(u_get(config, "decayRate"))) {
    to = zxv_number(u_value_number(from) +
                    u_num(config, "velocity") / u_num(config, "decayRate"));
  }
  double start = zxv_now() + anim_num(config, "delay", 0);
  zx_value run = zxv_record(
      "node", node, "config", config, "keys", keys, "from", from, "to", to, "callback",
      u_at(args, 0), "spring", u_get(animation, "spring"), "start", zxv_number(start),
      "last", zxv_number(0), "velocity", zxv_number(anim_num(config, "velocity", 0)),
      "position", zxv_number(0));
  u_set(animation, "run", run);
  u_set(node, "active", run);
  if (u_num(node, "views") > 0) {
    anim_advance(run, zxv_now() - start);
    return zxv_undefined();
  }
  return anim_tick(run, zxv_undefined());
}

static zx_value anim_stop(zx_value animation, zx_value args) {
  (void)args;
  zx_value node = u_get(animation, "node");
  if (zxv_equal(u_get(node, "active"), u_get(animation, "run"))) {
    anim_finish(node, 0);
  }
  return zxv_undefined();
}

static zx_value anim_driver(zx_value spring, zx_value args) {
  zx_value node = u_at(args, 0), config = u_at(args, 1);
  if (zxv_truth(spring) &&
      (anim_num(config, "mass", 1) <= 0 || anim_num(config, "stiffness", 100) <= 0 ||
       anim_num(config, "damping", 10) < 0)) {
    zxv_throw(zxv_error(zxv_string("Invalid spring parameters")));
  }
  zx_value animation = zxv_record("node", node, "config", config, "spring", spring);
  return zxv_record("start", zxv_bind(anim_start, animation), "stop",
                    zxv_bind(anim_stop, animation), "reset",
                    u_get(node, "resetAnimation"));
}

static zx_value anim_redraw(zx_value setter, zx_value args) {
  (void)args;
  return zxv_call1(setter, zxv_object());
}

/* Count the mounted views that draw NODE, and its pair when it is one axis. */
static void anim_drawn(zx_value node, double change) {
  for (; u_is_object(node); node = u_get(node, "pair")) {
    u_number(node, "views", u_num(node, "views") + change);
    zx_value run = u_get(node, "active");
    if (change < 0 && !u_num(node, "views") && u_is_object(run) &&
        !zxv_truth(u_get(run, "timed"))) {
      anim_tick(run, zxv_undefined());
    }
  }
}

static zx_value anim_unsubscribe(zx_value binding, zx_value args) {
  (void)args;
  zx_value entries = u_get(binding, "entries"), deps = u_get(binding, "deps");
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value entry = u_at(entries, i);
    zxv_call1(u_get(entry, "remove"), u_get(entry, "id"));
  }
  for (size_t i = 0; i < u_length(deps); i++) {
    anim_drawn(u_at(deps, i), -1);
  }
  return zxv_undefined();
}

/* A platform view draws its values itself. Any other component renders again
 * with the new values. */
static zx_value anim_subscribe(zx_value binding, zx_value args) {
  (void)args;
  zx_value deps = u_get(binding, "deps"), set = u_get(binding, "set"),
           entries = zxv_array();
  if (!u_is_function(set)) {
    for (size_t i = 0; i < u_length(deps); i++) {
      anim_drawn(u_at(deps, i), 1);
    }
    return zxv_bind(anim_unsubscribe, zxv_record("deps", deps));
  }
  zx_value fn = zxv_bind(anim_redraw, set);
  for (size_t i = 0; i < u_length(deps); i++) {
    zx_value node = u_at(deps, i), id = zxv_call1(u_get(node, "addListener"), fn);
    u_push(entries, zxv_record("remove", u_get(node, "removeListener"), "id", id));
  }
  return zxv_bind(anim_unsubscribe, zxv_record("entries", entries));
}

static int anim_node(zx_value value) {
  return u_is_object(value) && u_is_function(u_get(value, "__getValue"));
}

static zx_value anim_resolve(zx_value value, zx_value deps) {
  if (!anim_node(value)) {
    return value;
  }
  zx_value root = value;
  while (u_is_object(u_get(root, "parent"))) {
    root = u_get(root, "parent");
  }
  if (u_value_number(zxv_method1(deps, "indexOf", root)) < 0) {
    u_push(deps, root);
  }
  return anim_read(value);
}

/* Read the current values in a style. DEPS collects what they depend on and
 * MOVING, when given, the style entries that hold them. */
static zx_value anim_style(zx_value style, zx_value deps, zx_value moving) {
  zx_value out = zxv_object(), keys = zxv_keys(style);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(style, key), result = value;
    size_t before = u_length(deps);
    int animates = anim_node(value);
    if (u_is(key, "transform") && zxv_is_array(value)) {
      result = zxv_array();
      for (size_t j = 0; j < u_length(value); j++) {
        zx_value item = u_at(value, j), part = zxv_object();
        if (u_is_object(item)) {
          zx_value name = u_at(zxv_keys(item), 0), entry = zxv_get(item, name);
          animates |= anim_node(entry);
          zxv_set(part, name, anim_resolve(entry, deps));
        }
        u_push(result, part);
      }
    } else {
      result = anim_resolve(value, deps);
    }
    zxv_set(out, key, result);
    if ((animates || u_length(deps) > before) && u_is_object(moving)) {
      zxv_set(moving, key, value);
    }
  }
  return out;
}

static double anim_revision(zx_value deps) {
  double sum = 0;
  for (size_t i = 0; i < u_length(deps); i++) {
    sum += u_num(u_at(deps, i), "revision");
  }
  return sum;
}

/* Later declarations win, so the moving entries follow the rendered style. */
static zx_value anim_paint(zx_value view, zx_value args) {
  (void)args;
  zx_value style = anim_style(u_get(view, "moving"), zxv_array(), zxv_undefined());
  native_style(style);
  u_number(view, "drawn", anim_revision(u_get(view, "deps")));
  return zxv_concat(u_get(view, "style"), style_text(style));
}

/* Advance NODE on the display clock. The result is the time of its next change:
 * TIME while it moves, later during a delay or an unchanging stretch. */
static double anim_step(zx_value node, double time) {
  zx_value run = u_get(node, "active");
  if (!u_is_object(run)) {
    return ANIM_IDLE;
  }
  if (!zxv_is_number(u_get(run, "origin"))) {
    u_number(run, "origin", time - (zxv_now() - u_num(run, "start")));
  }
  double origin = u_num(run, "origin");
  zx_value config = u_get(run, "config");
  anim_advance(run, time - origin);
  if (!zxv_equal(u_get(node, "active"), run)) {
    return u_is_object(u_get(node, "active")) ? time : ANIM_IDLE;
  }
  if (time < origin) {
    return origin;
  }
  int still =
      !zxv_truth(u_get(run, "spring")) && !zxv_truth(u_get(config, "decayRate")) &&
      !u_is_function(u_get(config, "easing")) && zxv_is_number(u_get(run, "to")) &&
      zxv_equal(u_get(run, "from"), u_get(run, "to"));
  return still ? origin + anim_num(config, "duration", 500) : time;
}

static zx_value anim_frame(zx_value view, zx_value args) {
  zx_value deps = u_get(view, "deps"), updates = zxv_call0(react_updates);
  double time = u_at_number(args, 0), next = ANIM_IDLE;
  for (size_t i = 0; i < u_length(deps); i++) {
    for (zx_value node = u_at(deps, i); u_is_object(node); node = u_get(node, "pair")) {
      next = u_min(next, anim_step(node, time));
    }
  }
  /* A listener or an end callback may have changed component state. */
  if (!zxv_equal(updates, zxv_call0(react_updates))) {
    return zxv_boolean(1);
  }
  if (anim_revision(deps) != u_num(view, "drawn")) {
    return zxv_record("bindings", zxv_boolean(1));
  }
  return next > time ? zxv_record("nextFrame", zxv_number(next)) : zxv_boolean(0);
}

static zx_value anim_render(zx_value target, zx_value args) {
  zx_value component = u_get(target, "component"), props = zxv_object(),
           deps = zxv_array(), moving = zxv_object(), style = zxv_object(),
           redraw = zxv_array();
  int host = zxv_truth(u_get(target, "host"));
  merge(props, u_at(args, 0));
  merge(style, u_read(props, "style"));
  u_set(props, "style", anim_style(style, host ? deps : redraw, moving));
  zx_value keys = zxv_keys(props);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i);
    if (!u_is(key, "style")) {
      zxv_set(props, key, anim_resolve(zxv_get(props, key), redraw));
    }
  }
  zx_value state = zxv_call1(state_hook, zxv_null());
  zxv_call2(system_effect, zxv_bind(anim_subscribe, zxv_record("deps", deps)), deps);
  zxv_call2(system_effect,
            zxv_bind(anim_subscribe, zxv_record("deps", redraw, "set", u_at(state, 1))),
            redraw);
  zx_value node = zxv_call1(component, props);
  if (u_length(deps)) {
    zx_value attrs = u_get(node, "props"), base = u_get(attrs, "style"),
             view = zxv_record("deps", deps, "moving", moving, "style",
                               zxv_is_string(base) ? base : zxv_string(""));
    u_set(attrs, "style", zxv_bind(anim_paint, view));
    u_set(attrs, "onFrame", zxv_bind(anim_frame, view));
  }
  return node;
}

static zx_value anim_component(zx_value component) {
  int host = u_value_number(zxv_method1(anim_hosts, "indexOf", component)) >= 0;
  return zxv_call1(wrap_component,
                   zxv_bind(anim_render, zxv_record("component", component, "host",
                                                    zxv_boolean(host))));
}

static zx_value animated(void) {
  zx_value api = zxv_record("Value", optional_args(zxv_callback(anim_value)), "ValueXY",
                            optional_args(zxv_callback(anim_xy)), "Color",
                            optional_args(zxv_callback(anim_color)),
                            "createAnimatedComponent", zxv_callback(anim_component),
                            "timing", zxv_bind(anim_driver, zxv_boolean(0)), "spring",
                            zxv_bind(anim_driver, zxv_boolean(1)));
  const char *names[] = {"View", "Text", "Image", "ScrollView"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(api, names[i], anim_component(u_at(anim_hosts, i)));
  }
  return api;
}
