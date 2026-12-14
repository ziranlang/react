/* Scalar channels are shared by Value, ValueXY and Color. Each running
 * animation owns a token so a stale frame cannot clobber a new animation. */
static zx_value anim_ref;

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
    u_set(node, keys[i], u_is_object(channel) ? channel : anim_value(channel));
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

static zx_value anim_frame(zx_value run, zx_value ignored) {
  (void)ignored;
  zx_value node = u_get(run, "node"), config = u_get(run, "config");
  if (!zxv_equal(u_get(node, "active"), run)) {
    return zxv_undefined();
  }
  double now = zxv_now(), elapsed = now - u_num(run, "start");
  int done = 0;
  if (elapsed >= 0) {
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
      double delta = (now - u_num(run, "last")) / 1000,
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
      u_number(run, "last", now);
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
  }
  if (zxv_equal(u_get(node, "active"), run)) {
    if (done) {
      anim_finish(node, 1);
    } else {
      zxv_method1(zxv_delay(zxv_number(16)), "then", zxv_bind(anim_frame, run));
    }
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
      "last", zxv_number(start), "velocity",
      zxv_number(anim_num(config, "velocity", 0)), "position", zxv_number(0));
  u_set(animation, "run", run);
  u_set(node, "active", run);
  return anim_frame(run, zxv_undefined());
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

static zx_value anim_unsubscribe(zx_value entries, zx_value args) {
  (void)args;
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value entry = u_at(entries, i);
    zxv_call1(u_get(entry, "remove"), u_get(entry, "id"));
  }
  return zxv_undefined();
}

static zx_value anim_subscribe(zx_value binding, zx_value args) {
  (void)args;
  zx_value deps = u_get(binding, "deps"), entries = zxv_array(),
           fn = zxv_bind(anim_redraw, u_get(binding, "set"));
  for (size_t i = 0; i < u_length(deps); i++) {
    zx_value node = u_at(deps, i), id = zxv_call1(u_get(node, "addListener"), fn);
    u_push(entries, zxv_record("remove", u_get(node, "removeListener"), "id", id));
  }
  return zxv_bind(anim_unsubscribe, entries);
}

static zx_value anim_resolve(zx_value value, zx_value deps) {
  if (!u_is_object(value) || !u_is_function(u_get(value, "__getValue"))) {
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

static zx_value anim_transform(zx_value transforms, zx_value deps) {
  zx_value text = zxv_string("");
  for (size_t i = 0; i < u_length(transforms); i++) {
    zx_value item = u_at(transforms, i), key = u_at(zxv_keys(item), 0),
             v = anim_resolve(zxv_get(item, key), deps);
    text = zxv_concat(text, u_suffix(key, "("));
    text = zxv_concat(text, zxv_to_string(v));
    if (zxv_is_number(v) && (u_is(key, "translateX") || u_is(key, "translateY") ||
                             u_is(key, "perspective"))) {
      text = u_suffix(text, "px");
    }
    text = u_suffix(text, ") ");
  }
  return text;
}

static zx_value anim_render(zx_value component, zx_value args) {
  zx_value props = zxv_object(), deps = zxv_array(), style = zxv_object();
  merge(props, u_at(args, 0));
  merge(style, u_read(props, "style"));
  zx_value keys = zxv_keys(style);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(style, key);
    zxv_set(style, key,
            u_is(key, "transform") && zxv_is_array(value) ? anim_transform(value, deps)
                                                          : anim_resolve(value, deps));
  }
  u_set(props, "style", style);
  zx_value state = zxv_call1(state_hook, zxv_null());
  zxv_call2(system_effect,
            zxv_bind(anim_subscribe, zxv_record("deps", deps, "set", u_at(state, 1))),
            deps);
  return zxv_call1(component, props);
}

static zx_value anim_component(zx_value component) {
  return zxv_call1(wrap_component, zxv_bind(anim_render, component));
}

static zx_value animated(void) {
  return zxv_record(
      "Value", zxv_callback(anim_value), "ValueXY", zxv_callback(anim_xy), "Color",
      zxv_callback(anim_color), "View", anim_component(zxv_callback(native_view)),
      "Text", anim_component(zxv_callback(text)), "Image",
      anim_component(zxv_callback(image)), "ScrollView",
      anim_component(zxv_callback(scroll_view)), "createAnimatedComponent",
      zxv_callback(anim_component), "timing", zxv_bind(anim_driver, zxv_boolean(0)),
      "spring", zxv_bind(anim_driver, zxv_boolean(1)));
}
