/* Interpolate the resolved host tree. Leave the React-owned props and memoized
 * children untouched, and keep the normal render path free of style diffing. */
static zx_value layout_frame(zx_value fn, zx_value args) {
  if (u_is_function(fn)) {
    zxv_call(fn, args);
  }
  return zxv_boolean(1);
}

static double layout_phase(zx_value run, const char *name) {
  zx_value config = u_get(run, "config"), phase = u_get(config, name);
  if (!u_is_object(phase)) {
    return 1;
  }
  double duration = anim_num(phase, "duration", u_num(config, "duration")),
         time = u_num(run, "elapsed") - u_num(phase, "delay");
  if (time >= duration) {
    return 1;
  }
  if (time <= 0) {
    return 0;
  }
  double t = time / duration;
  zx_value type = u_get(phase, "type");
  if (u_is(type, "linear")) {
    return t;
  }
  if (u_is(type, "easeIn")) {
    return t * t;
  }
  if (u_is(type, "easeOut")) {
    return 1 - (1 - t) * (1 - t);
  }
  if (u_is(type, "spring")) {
    double damping = u_max(.01, anim_num(phase, "springDamping", .4));
    return 1 - pow(2, -10 * t) * cos(t * 6.283185307179586 / damping);
  }
  return cos((t + 1) * 3.141592653589793) / 2 + .5;
}

static zx_value layout_numbers(zx_value text) {
  zx_value values = zxv_object();
  if (!zxv_is_string(text)) {
    return values;
  }
  zx_value rules = zxv_method1(text, "split", zxv_string(";"));
  for (size_t i = 0; i < u_length(rules); i++) {
    zx_value rule = zxv_method1(u_at(rules, i), "split", zxv_string(":"));
    if (u_length(rule) != 2) {
      continue;
    }
    zx_value name = u_at(rule, 0), value = u_at(rule, 1);
    if (zxv_truth(zxv_method1(value, "endsWith", zxv_string("px")))) {
      value =
          zxv_method2(value, "slice", zxv_number(0), zxv_number(u_length(value) - 2));
    } else if (!u_is(value, "0") && !u_is(name, "opacity") &&
               !u_is(name, "flex-grow") && !u_is(name, "flex-shrink")) {
      continue;
    }
    zx_value number = u_get(zxv_json_parse_safe(value), "value");
    if (zxv_is_number(number)) {
      zxv_set(values, name, number);
    }
  }
  return values;
}

static zx_value layout_change(zx_value from, zx_value to, double progress) {
  if (progress == 1 || !zxv_is_string(to) || zxv_equal(from, to)) {
    return to;
  }
  zx_value a = layout_numbers(from), b = layout_numbers(to), keys = zxv_keys(b);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), old = zxv_get(a, key), value = zxv_get(b, key);
    if (!zxv_is_number(old) || zxv_equal(old, value)) {
      continue;
    }
    double n =
        u_value_number(old) + (u_value_number(value) - u_value_number(old)) * progress;
    to = zxv_concat(to, u_suffix(key, ":"));
    to = zxv_concat(to, zxv_to_string(zxv_number(n)));
    to = u_suffix(to, u_is(key, "opacity") || u_is(key, "flex-grow") ||
                              u_is(key, "flex-shrink")
                          ? ";"
                          : "px;");
  }
  return to;
}

static zx_value layout_presence(zx_value style, zx_value phase, double factor) {
  zx_value property = u_get(phase, "property");
  if (!zxv_is_string(style)) {
    style = zxv_string("");
  }
  if (u_is(property, "scaleX") || u_is(property, "scaleY") ||
      u_is(property, "scaleXY")) {
    style = u_suffix(style, u_is(property, "scaleX")   ? "transform:scaleX("
                            : u_is(property, "scaleY") ? "transform:scaleY("
                                                       : "transform:scale(");
    return u_suffix(zxv_concat(style, zxv_to_string(zxv_number(factor))), ");");
  }
  double opacity = anim_num(layout_numbers(style), "opacity", 1);
  return u_suffix(zxv_concat(u_suffix(style, "opacity:"),
                             zxv_to_string(zxv_number(opacity * factor))),
                  ";");
}

static zx_value layout_key(zx_value node) {
  if (!u_is_object(node)) {
    return zxv_undefined();
  }
  zx_value key = u_get(node, "key");
  if (u_is_undefined(key)) {
    key = u_get(u_get(node, "props"), "id");
  }
  return key;
}

static zx_value layout_tree(zx_value run, zx_value old, zx_value node) {
  if (zxv_is_array(node)) {
    zx_value items = zxv_array(), seen = zxv_object();
    size_t length = zxv_is_array(old) ? u_length(old) : 0;
    zx_value indices = zxv_object();
    for (size_t i = 0; i < length; i++) {
      zx_value key = layout_key(u_at(old, i));
      if (!u_is_undefined(key)) {
        zxv_set(indices, zxv_to_string(key), zxv_number(i));
      }
    }
    for (size_t i = 0; i < u_length(node); i++) {
      zx_value child = u_at(node, i), key = layout_key(child);
      size_t index = i;
      if (!u_is_undefined(key)) {
        zx_value match = zxv_get(indices, zxv_to_string(key));
        index = zxv_is_number(match) ? (size_t)u_value_number(match) : length;
      } else if (i < length && !u_is_undefined(layout_key(u_at(old, i)))) {
        index = length;
      }
      if (index < length) {
        zxv_set(seen, zxv_to_string(zxv_number(index)), zxv_boolean(1));
      }
      u_push(
          items,
          layout_tree(run, index < length ? u_at(old, index) : zxv_undefined(), child));
    }
    if (u_num(run, "delete") != 1) {
      for (size_t i = 0; i < length; i++) {
        zx_value child = u_at(old, i);
        if (u_is_object(child) &&
            !zxv_truth(zxv_get(seen, zxv_to_string(zxv_number(i))))) {
          u_push(items, layout_tree(run, child, zxv_undefined()));
        }
      }
    }
    return items;
  }
  int removed = u_is_undefined(node) && u_is_object(old);
  if (removed) {
    node = old;
  }
  if (!u_is_object(node) || !u_is_object(u_get(node, "props"))) {
    return node;
  }
  zx_value copy = zxv_object(), props = zxv_object();
  merge(copy, node);
  merge(props, u_get(node, "props"));
  /* Events name the view by the attributes it was drawn with. */
  u_set(props, "_from", u_get(node, "props"));
  u_set(copy, "props", props);
  u_set(copy, "drawn", zxv_undefined());
  if (!zxv_truth(u_get(run, "attached")) && !u_is(u_get(node, "tag"), "window")) {
    u_set(props, "onFrame", zxv_bind(layout_frame, u_get(props, "onFrame")));
    u_set(run, "attached", zxv_boolean(1));
  }
  zx_value style = u_get(props, "style");
  if (removed) {
    style = layout_presence(style, u_get(u_get(run, "config"), "delete"),
                            1 - u_num(run, "delete"));
    u_set(props, "style", u_suffix(style, "pointer-events:none;"));
  } else if (!u_is_object(old) || !zxv_equal(u_get(node, "tag"), u_get(old, "tag"))) {
    if (u_num(run, "create") != 1) {
      u_set(props, "style",
            layout_presence(style, u_get(u_get(run, "config"), "create"),
                            u_num(run, "create")));
    }
  } else {
    u_set(props, "style",
          layout_change(u_get(u_get(old, "props"), "style"), style,
                        u_num(run, "update")));
    u_set(copy, "children",
          layout_tree(run, u_get(old, "children"), u_get(node, "children")));
  }
  return copy;
}

/* Tells the program once that the animation of ENDING is over. */
static zx_value layout_done(zx_value ending, zx_value args) {
  (void)args;
  zx_value done = u_get(ending, "done");
  u_set(ending, "done", zxv_undefined());
  return u_is_function(done) ? zxv_call0(done) : zxv_undefined();
}

static zx_value layout_render(zx_value run, zx_value view) {
  u_number(run, "elapsed", zxv_now() - u_num(run, "start"));
  if (u_num(run, "elapsed") >= u_num(run, "total")) {
    u_set(run, "finished", zxv_boolean(1));
    after_delay(0, layout_done, u_get(run, "ending"));
    return view;
  }
  u_set(run, "attached", zxv_boolean(0));
  u_number(run, "create", layout_phase(run, "create"));
  u_number(run, "update", layout_phase(run, "update"));
  u_number(run, "delete", layout_phase(run, "delete"));
  return layout_tree(run, u_get(run, "before"), view);
}

static zx_value layout_create(zx_value duration, zx_value type, zx_value property) {
  return zxv_record("duration", duration, "create",
                    zxv_record("type", type, "property", property), "update",
                    zxv_record("type", type), "delete",
                    zxv_record("type", type, "property", property));
}

static zx_value configure_layout(zx_value config, zx_value done, zx_value fail) {
  double total = 0, base = anim_num(config, "duration", -1);
  const char *phases[] = {"create", "update", "delete"};
  int valid = base >= 0 && u_is_finite(base);
  for (size_t i = 0; i < u_count(phases); i++) {
    zx_value phase = u_get(config, phases[i]);
    if (!u_is_object(phase)) {
      continue;
    }
    double duration = anim_num(phase, "duration", base), delay = u_num(phase, "delay");
    valid = valid && duration >= 0 && delay >= 0 && u_is_finite(duration + delay);
    total = u_max(total, duration + delay);
  }
  /* As in React Native this comes a frame after the common duration at the latest, also
   * when a part of the animation runs longer. */
  zx_value ending = zxv_record("done", done);
  after_delay(u_max(0, base) + 17, layout_done, ending);
  if (!valid) {
    if (u_is_function(fail)) {
      zxv_call0(fail);
    }
    return zxv_undefined();
  }
  u_set(layout_requests, "next",
        zxv_record("config", config, "total", zxv_number(total), "ending", ending));
  return zxv_undefined();
}

static zx_value layout_preset(zx_value preset, zx_value args) {
  return configure_layout(preset, u_at(args, 0), u_at(args, 1));
}

static zx_value layout_ignored(void) {
  return zxv_undefined();
}

static zx_value layout_animation(void) {
  layout_requests =
      zxv_record("render", zxv_callback(layout_render), "roots", zxv_array());
  zxv_call1(zxv_import("./react.c", "react_layout_queue"), layout_requests);
  zx_value types = zxv_object(), properties = zxv_object(), presets = zxv_object(),
           api = zxv_record("Types", types, "Properties", properties, "Presets",
                            presets, "create",
                            optional_args(zxv_callback(layout_create)), "configureNext",
                            optional_args(zxv_callback(configure_layout)));
  layout_api = api;
  /* React Native keeps both names but neither does anything there. */
  u_set(api, "setEnabled", zxv_callback(layout_ignored));
  u_set(api, "checkConfig", zxv_callback(layout_ignored));
  const char *names[] = {"linear", "easeInEaseOut", "spring",
                         "easeIn", "easeOut",       "keyboard"},
             *props[] = {"opacity", "scaleX", "scaleY", "scaleXY"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(types, names[i], zxv_string(names[i]));
  }
  for (size_t i = 0; i < u_count(props); i++) {
    u_set(properties, props[i], zxv_string(props[i]));
  }
  for (size_t i = 0; i < 3; i++) {
    zx_value preset =
        layout_create(zxv_number(i == 0   ? 500
                                 : i == 1 ? 300
                                          : 700),
                      zxv_string(i == 2 ? "linear" : names[i]), zxv_string("opacity"));
    if (i == 2) {
      u_set(preset, "update",
            zxv_record("type", zxv_string("spring"), "springDamping", zxv_number(.4)));
    }
    u_set(presets, names[i], preset);
    u_set(api, names[i], zxv_bind(layout_preset, preset));
  }
  return api;
}
