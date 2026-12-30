/* The Android switch: a 47 by 27 view that draws a track with a wider thumb. An
 * explicit track or thumb color replaces the theme color, also when disabled. */
static zx_value switch_toggle(zx_value state, zx_value args) {
  (void)args;
  /* The owner's value counts. A press it ignores asks for the same change again. */
  return input_event(state, zxv_list(zxv_boolean(!zxv_truth(u_get(state, "on")))));
}

static zx_value switch_paint(zx_value custom, const char *light, const char *dark) {
  if (!u_is_undefined(custom) && !u_is_null(custom)) {
    return custom;
  }
  return zxv_string(u_is(color_scheme(), "dark") ? dark : light);
}

static zx_value switch_view(zx_value props) {
  int on = zxv_truth(u_read(props, "value")), off = !on;
  zx_value state = u_read(props, "accessibilityState"),
           tracks = u_read(props, "trackColor"), thumb = u_read(props, "thumbColor");
  int disabled = zxv_truth(u_read(props, "disabled")) ||
                 (u_is_object(state) && zxv_truth(u_get(state, "disabled")));
  zx_value out = attributes(props, BOX_VIEW);
  u_set(out, "_rnLeaf", zxv_boolean(1));
  u_set(out, "onResponder", zxv_bind(switch_responds, props));
  if (u_is_undefined(u_get(out, "role"))) {
    u_set(out, "role", zxv_string("switch"));
  }
  if (u_is_undefined(u_get(out, "aria-checked"))) {
    u_set(out, "aria-checked", zxv_boolean(on));
  }
  if (disabled) {
    u_set(out, "disabled", zxv_boolean(1));
  } else {
    click_handlers(
        out, props,
        zxv_bind(switch_toggle, zxv_record("props", props, "key", zxv_string("value"),
                                           "on", zxv_boolean(on), "view", out)),
        0);
  }
  zx_value track =
      u_is_object(tracks) ? u_get(tracks, on ? "true" : "false") : zxv_undefined();
  track =
      off || disabled
          ? switch_paint(track, disabled ? "rgba(0, 0, 0, 0.1)" : "rgba(0, 0, 0, 0.3)",
                         disabled ? "rgba(255, 255, 255, 0.1)"
                                  : "rgba(255, 255, 255, 0.3)")
          : switch_paint(track, "rgba(0, 133, 119, 0.3)", "rgba(128, 203, 196, 0.3)");
  thumb = off || disabled ? switch_paint(thumb, "#f1f1f1", "#bdbdbd")
                          : switch_paint(thumb, "#008577", "#80cbc4");
  zx_value bar =
               u_element(zxv_string("div"),
                         zxv_record("className", zxv_string("rn-switch-track"), "style",
                                    style_text(zxv_record("backgroundColor", track))),
                         zxv_array()),
           knob = u_element(
               zxv_string("div"),
               zxv_record(
                   "className",
                   zxv_string(on ? "rn-switch-thumb rn-switch-on" : "rn-switch-thumb"),
                   "style", style_text(zxv_record("backgroundColor", thumb))),
               zxv_array()),
           body = u_element(zxv_string("div"),
                            zxv_record("className", zxv_string("rn-switch")),
                            zxv_list(bar, knob));
  u_set(out, "className", u_suffix(u_get(out, "className"), " rn-switch-view"));
  return press_surface(out, props, u_children(body));
}
