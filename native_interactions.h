static zx_value ripple_spec(zx_value color, zx_value borderless, zx_value radius) {
  return zxv_record("type", zxv_string("RippleAndroid"), "color", process_color(color),
                    "borderless", borderless, "rippleRadius", radius);
}

static zx_value selectable(zx_value borderless, zx_value args) {
  return zxv_record("type", zxv_string("ThemeAttrAndroid"), "attribute",
                    zxv_string(zxv_truth(borderless)
                                   ? "selectableItemBackgroundBorderless"
                                   : "selectableItemBackground"),
                    "rippleRadius", u_at(args, 0));
}

static zx_value foreground_available(void) {
  return zxv_boolean(1);
}

static zx_value ripple_view(zx_value props) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null()), child = only_component(props);
  int component = u_is_object(child);
  zx_value node = component ? child : touch_without_feedback(props),
           attrs = u_get(node, "props"),
           id = component ? view_id(props) : u_get(attrs, "id"),
           config = touch_config(props), spec = u_read(props, "background");
  class_reference(props);
  if (component && !zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  if (component && !zxv_is_string(id)) {
    id = view_id(attrs);
  }
  if (!zxv_is_string(id)) {
    id = own_id(slot);
  }
  if (u_is_undefined(spec)) {
    spec = selectable(zxv_boolean(0), zxv_array());
  }
  const char *place = zxv_equal(u_read(props, "useForeground"), zxv_boolean(1))
                          ? "nativeForegroundAndroid"
                          : "nativeBackgroundAndroid";
  if (u_is_object(spec)) {
    ripple_handlers(config, id, props);
  }
  if (component) {
    u_set(config, "id", id);
    u_set(config, place, spec);
    return component_child(config, child);
  }
  u_set(attrs, "id", id);
  capture_press(attrs, config);
  zx_value view = zxv_object();
  u_set(view, place, spec);
  u_set(node, "children", rippled(attrs, view, u_get(node, "children")));
  return node;
}

static zx_value touch_native(void) {
  zx_value api = zxv_call1(wrap_component, zxv_callback(ripple_view));
  u_set(api, "Ripple", optional_args(zxv_callback(ripple_spec)));
  u_set(api, "SelectableBackground", zxv_bind(selectable, zxv_boolean(0)));
  u_set(api, "SelectableBackgroundBorderless", zxv_bind(selectable, zxv_boolean(1)));
  u_set(api, "canUseNativeForeground", zxv_callback(foreground_available));
  return api;
}

static zx_value ripple_button, plain_view, plain_text;

/* Button of React Native: a box with an upper-case title that answers with a ripple. It
 * takes only the properties that it names. */
static zx_value titled_button(zx_value props) {
  static const char *const names[] = {"ref",
                                      "accessible",
                                      "accessibilityActions",
                                      "onPress",
                                      "accessibilityHint",
                                      "onAccessibilityAction",
                                      "testID",
                                      "accessibilityLabel",
                                      "accessibilityLanguage",
                                      "nextFocusDown",
                                      "nextFocusForward",
                                      "nextFocusLeft",
                                      "nextFocusUp",
                                      "nextFocusRight",
                                      "touchSoundDisabled",
                                      "hasTVPreferredFocus",
                                      "key"};
  static const char *const states[] = {"busy", "checked", "disabled", "expanded",
                                       "selected"};
  zx_value config = zxv_object(), state = zxv_object(),
           title = u_eval(u_get(props, "title")),
           given = u_read(props, "accessibilityState"),
           label = u_read(props, "aria-label"),
           reader = u_read(props, "importantForAccessibility"),
           color = u_read(props, "color"), disabled = u_read(props, "disabled");
  if (!zxv_is_string(title)) {
    zxv_throw(zxv_error(zxv_string("The title prop of a Button must be a string")));
  }
  for (size_t i = 0; i < u_count(names); i++) {
    zx_value value = u_get(props, names[i]);
    if (!u_is_undefined(value)) {
      u_set(config, names[i], value);
    }
  }
  for (size_t i = 0; i < u_count(states); i++) {
    zx_value value =
        u_eval(zxv_get(props, zxv_concat(zxv_string("aria-"), zxv_string(states[i]))));
    if (is_nothing(value) && u_is_object(given)) {
      value = u_get(given, states[i]);
    }
    if (!u_is_undefined(value)) {
      u_set(state, states[i], value);
    }
  }
  if (is_nothing(disabled)) {
    disabled = u_get(state, "disabled");
  } else {
    u_set(state, "disabled", disabled);
  }
  int off = zxv_equal(disabled, zxv_boolean(1));
  if (zxv_truth(label)) {
    u_set(config, "accessibilityLabel", label);
  }
  /* The text inside must not be read by itself either. */
  u_set(config, "importantForAccessibility",
        u_is(reader, "no") ? zxv_string("no-hide-descendants") : reader);
  u_set(config, "accessibilityRole", zxv_string("button"));
  u_set(config, "accessibilityState", state);
  u_set(config, "disabled", disabled);
  zx_value box = zxv_record("elevation", zxv_number(off ? 0 : 4), "borderRadius",
                            zxv_number(2), "backgroundColor",
                            off                ? zxv_string("#dfdfdf")
                            : zxv_truth(color) ? color
                                               : zxv_string("#2196F3")),
           words = zxv_record(
               "textAlign", zxv_string("center"), "margin", zxv_number(8), "color",
               zxv_string(off ? "#a1a1a1" : "white"), "fontWeight", zxv_string("500"));
  zx_value text = u_element(plain_text,
                            zxv_record("style", words, "disabled", disabled, "children",
                                       zxv_method0(title, "toUpperCase")),
                            zxv_array());
  u_set(config, "children",
        u_element(plain_view, zxv_record("style", box, "children", text), zxv_array()));
  return u_element(ripple_button, config, zxv_array());
}
