/* Android's answer to a touch: a circle that spreads from the finger to the middle of
 * the view and fades at the end of the press. React Native gives a view two properties
 * for it, nativeBackgroundAndroid below the contents and nativeForegroundAndroid above.
 * The times and sizes are those of RippleForeground in Android. */
static zx_value ripples, ripple_layer_view;

enum { RIPPLE_SPREADS = 225, RIPPLE_FADES = 150 };

static zx_value own_id(zx_value slot);
static zx_value color_scheme(void);
static zx_value manager_layout;

/* The color of a ripple from React Native's description of it, or the gray of Android's
 * light or dark theme. */
static zx_value ripple_color(zx_value spec) {
  zx_value color = u_get(spec, "color"), alpha = u_get(spec, "alpha");
  if (!zxv_is_number(color)) {
    return zxv_string(u_is(color_scheme(), "dark") ? "rgba(255, 255, 255, 0.2)"
                                                   : "rgba(0, 0, 0, 0.12)");
  }
  double argb = u_value_number(color), shown;
  argb += argb < 0 ? 4294967296.0 : 0;
  shown = color_byte(argb, 16777216);
  if (zxv_is_number(alpha)) {
    shown = floor(shown * u_min(1, u_max(0, u_value_number(alpha))) + 0.5);
  }
  return rgba_text(color_byte(argb, 65536), color_byte(argb, 256), color_byte(argb, 1),
                   shown / 255);
}

static zx_value ripple_unmount(zx_value layer, zx_value args) {
  (void)args;
  if (zxv_equal(zxv_get(ripples, u_get(layer, "id")), layer)) {
    zxv_delete_property(ripples, u_get(layer, "id"));
  }
  return zxv_undefined();
}

static zx_value ripple_mount(zx_value layer, zx_value args) {
  (void)args;
  zxv_set(ripples, u_get(layer, "id"), layer);
  return zxv_bind(ripple_unmount, layer);
}

static void ripple_draws(zx_value layer) {
  double turn = u_num(layer, "turn") + 1;
  u_number(layer, "turn", turn);
  zxv_call1(u_get(layer, "set"), zxv_number(turn));
}

/* One circle. It ends in the middle of the view, and reaches its corners unless the
 * program chose a radius. */
static zx_value ripple_ring(zx_value ring, zx_value spec, zx_value color) {
  double width = u_num(ring, "width"), height = u_num(ring, "height"),
         radius = sqrt(width * width + height * height) / 2,
         first = u_max(width, height) * 0.3, x = u_num(ring, "x") - width / 2,
         y = u_num(ring, "y") - height / 2, away = sqrt(x * x + y * y);
  if (zxv_is_number(u_get(spec, "rippleRadius"))) {
    radius = u_num(spec, "rippleRadius");
  }
  double reach = u_max(0, radius - first);
  if (away > reach) {
    x *= reach / away;
    y *= reach / away;
  }
  zx_value look = zxv_record("position", zxv_string("absolute"), "backgroundColor",
                             color, "borderRadius", zxv_number(radius));
  u_number(look, "left", width / 2 - radius);
  u_number(look, "top", height / 2 - radius);
  u_number(look, "width", 2 * radius);
  u_number(look, "height", 2 * radius);
  zx_value style =
      u_suffix(style_text(look), "animation:rn-spreads 225ms cubic-bezier(0.4,0,0.2,1),"
                                 "rn-appear 75ms;--rn-x:");
  style = u_suffix(zxv_concat(style, zxv_to_string(zxv_number(x))), "px;--rn-y:");
  style = u_suffix(zxv_concat(style, zxv_to_string(zxv_number(y))), "px;--rn-part:");
  style = zxv_concat(
      style, zxv_to_string(zxv_number(radius > 0 ? u_min(1, first / radius) : 1)));
  zx_value circle =
      u_element(zxv_string("div"), zxv_record("style", style), zxv_array());
  /* A short touch is seen to its end, too: the circle first spreads. */
  zx_value fades = zxv_undefined();
  if (zxv_is_number(u_get(ring, "wait"))) {
    fades = zxv_concat(zxv_string("animation:rn-fades 150ms linear "),
                       zxv_to_string(u_get(ring, "wait")));
    fades = u_suffix(fades, "ms forwards;");
  }
  return u_element(zxv_string("div"),
                   zxv_record("key", u_get(ring, "key"), "style", fades),
                   u_children(circle));
}

static zx_value ripple_layer(zx_value props) {
  zx_value hook = zxv_call1(state_hook, zxv_number(0)),
           slot = zxv_call1(gesture_ref, zxv_null()), layer = u_get(slot, "current"),
           spec = u_get(props, "spec"), look = zxv_object(), id = u_get(props, "view");
  if (u_is_null(layer)) {
    layer = zxv_record("rings", zxv_array());
    u_set(slot, "current", layer);
  }
  u_set(layer, "id", id);
  u_set(layer, "set", u_at(hook, 1));
  zxv_call2(manager_layout, zxv_bind(ripple_mount, layer), zxv_list(id));
  zx_value rings = u_get(layer, "rings"), drawn = zxv_array();
  if (!u_length(rings)) {
    return zxv_null();
  }
  zx_value color = ripple_color(spec);
  for (size_t i = 0; i < u_length(rings); i++) {
    u_push(drawn, ripple_ring(u_at(rings, i), spec, color));
  }
  u_set(look, "position", zxv_string("absolute"));
  u_set(look, "pointerEvents", zxv_string("none"));
  u_set(look, "inset",
        zxv_concat(zxv_string("calc(-1 * "), u_suffix(u_get(props, "edge"), ")")));
  if (!zxv_truth(u_get(spec, "borderless")) &&
      !u_is(u_get(spec, "attribute"), "selectableItemBackgroundBorderless")) {
    u_set(look, "overflow", zxv_string("hidden"));
    u_set(look, "borderRadius", zxv_string("inherit"));
  }
  if (zxv_truth(u_get(props, "above"))) {
    u_number(look, "zIndex", 2147483647);
  }
  return u_element(zxv_string("div"), zxv_record("style", style_text(look)), drawn);
}

/* The finger came to the view ID at a place inside it. */
static void ripple_starts(zx_value id, zx_value point) {
  zx_value layer = zxv_get(ripples, id), box = zxv_bounds(id);
  if (!u_is_object(layer)) {
    return;
  }
  /* A view that no window has placed yet has no size. */
  if (!u_is_object(box)) {
    box = zxv_record("width", zxv_number(0), "height", zxv_number(0));
  }
  u_number(layer, "count", u_num(layer, "count") + 1);
  zx_value ring =
      zxv_record("key", u_get(layer, "count"), "time", zxv_number(zxv_now()), "x",
                 u_get(point, "locationX"), "y", u_get(point, "locationY"), "width",
                 u_get(box, "width"), "height", u_get(box, "height"));
  u_push(u_get(layer, "rings"), ring);
  u_set(layer, "held", ring);
  ripple_draws(layer);
}

static zx_value ripple_gone(zx_value binding, zx_value args) {
  (void)args;
  zx_value layer = u_get(binding, "layer"), rings = u_get(layer, "rings"),
           kept = zxv_array();
  for (size_t i = 0; i < u_length(rings); i++) {
    if (!zxv_equal(u_at(rings, i), u_get(binding, "ring"))) {
      u_push(kept, u_at(rings, i));
    }
  }
  u_set(layer, "rings", kept);
  if (zxv_equal(zxv_get(ripples, u_get(layer, "id")), layer)) {
    ripple_draws(layer);
  }
  return zxv_undefined();
}

static void ripple_ends(zx_value id) {
  zx_value layer = zxv_get(ripples, id), ring = u_get(layer, "held");
  if (!u_is_object(layer) || !u_is_object(ring)) {
    return;
  }
  double wait = u_max(0, RIPPLE_SPREADS - (zxv_now() - u_num(ring, "time")));
  u_number(ring, "wait", ceil(wait));
  u_set(layer, "held", zxv_undefined());
  ripple_draws(layer);
  after_delay(ceil(wait) + RIPPLE_FADES, ripple_gone,
              zxv_record("layer", layer, "ring", ring));
}

/* The width of the border around the ripple, which covers it. */
static zx_value ripple_edge(zx_value props) {
  zx_value style = flatten(u_read(props, "style")),
           width = u_is_object(style) ? u_get(style, "borderWidth") : zxv_undefined();
  return u_suffix(zxv_to_string(zxv_is_number(width) ? width : zxv_number(0)), "px");
}

/* CHILDREN of the view with these attributes and properties, with their ripples. */
static zx_value rippled(zx_value out, zx_value props, zx_value children) {
  static const char *const places[] = {"nativeBackgroundAndroid",
                                       "nativeForegroundAndroid"};
  zx_value result = children;
  for (int above = 0; above < 2; above++) {
    zx_value spec = u_read(props, places[above]), id = u_get(out, "id");
    if (!u_is_object(spec) || !zxv_is_string(id)) {
      continue;
    }
    zx_value layer =
        u_element(ripple_layer_view,
                  zxv_record("key", zxv_string(above ? "rn-above" : "rn-below"), "view",
                             id, "spec", spec, "above", zxv_boolean(above), "edge",
                             ripple_edge(props)),
                  zxv_array());
    zx_value inner = zxv_array();
    if (!above) {
      u_push(inner, layer);
    }
    for (size_t i = 0; i < u_length(result); i++) {
      u_push(inner, u_at(result, i));
    }
    if (above) {
      u_push(inner, layer);
    }
    result = inner;
  }
  return result;
}
