/* React Native describes a view to assistive technology with its own props.
 * The ARIA aliases on the same view take precedence. */
static zx_value access_role(zx_value role) {
  const char *names[] = {"header",      "image",   "imagebutton", "togglebutton",
                         "keyboardkey", "summary", "adjustable"};
  const char *roles[] = {"heading", "img",    "button", "button",
                         "button",  "region", "slider"};
  for (size_t i = 0; i < u_count(names); i++) {
    if (u_is(role, names[i])) {
      return zxv_string(roles[i]);
    }
  }
  return role;
}

static void access_field(zx_value out, zx_value props, const char *aria,
                         zx_value fallback) {
  zx_value value = u_read(props, aria);
  if (u_is_undefined(value) || u_is_null(value)) {
    value = fallback;
  }
  if (!u_is_undefined(value) && !u_is_null(value)) {
    u_set(out, aria, value);
  }
}

/* Most elements say nothing to a screen reader, and one look at their names is cheaper
 * than asking for each of the thirty. */
static int access_named(zx_value props) {
  zx_value names = zxv_keys(props);
  for (size_t i = 0; i < (size_t)zxv_length(names); i++) {
    double first = zxv_char_code(u_at(names, i), 0);
    if (first == 'a' || first == 'r' || first == 'i') {
      return 1;
    }
  }
  return 0;
}

static zx_value access_action(zx_value handler, zx_value args) {
  zx_value event = zxv_record("actionName", u_at(args, 0));
  return zxv_call1(handler, zxv_record("nativeEvent", event));
}

static void access_props(zx_value out, zx_value props) {
  if (!access_named(props)) {
    return;
  }
  zx_value actions = u_read(props, "accessibilityActions");
  if (zxv_is_array(actions) && u_length(actions)) {
    zx_value handler = u_get(props, "onAccessibilityAction");
    zx_value record = zxv_record("items", actions);
    if (u_is_function(handler)) {
      u_set(record, "perform", zxv_bind(access_action, handler));
    }
    u_set(out, "accessibilityActions", record);
  }
  access_field(out, props, "aria-label", u_read(props, "accessibilityLabel"));
  access_field(out, props, "aria-labelledby", u_read(props, "accessibilityLabelledBy"));
  zx_value role = u_read(props, "role");
  if (u_is_undefined(role)) {
    role = access_role(u_read(props, "accessibilityRole"));
  }
  if (!u_is_undefined(role)) {
    u_set(out, "role", role);
  }
  access_field(out, props, "aria-description", u_read(props, "accessibilityHint"));
  if (zxv_truth(u_read(props, "accessible"))) {
    u_set(out, "accessible", zxv_boolean(1));
  }
  zx_value state = u_read(props, "accessibilityState"),
           value = u_read(props, "accessibilityValue"),
           live = u_read(props, "accessibilityLiveRegion");
  const char *states[] = {"disabled", "selected", "checked", "expanded", "busy"};
  const char *state_names[] = {"aria-disabled", "aria-selected", "aria-checked",
                               "aria-expanded", "aria-busy"};
  const char *values[] = {"min", "max", "now", "text"};
  const char *value_names[] = {"aria-valuemin", "aria-valuemax", "aria-valuenow",
                               "aria-valuetext"};
  for (size_t i = 0; i < u_count(states); i++) {
    access_field(out, props, state_names[i],
                 u_is_object(state) ? u_get(state, states[i]) : zxv_undefined());
  }
  for (size_t i = 0; i < u_count(values); i++) {
    access_field(out, props, value_names[i],
                 u_is_object(value) ? u_get(value, values[i]) : zxv_undefined());
  }
  access_field(out, props, "aria-live", u_is(live, "none") ? zxv_string("off") : live);
  access_field(out, props, "aria-modal", u_read(props, "accessibilityViewIsModal"));
  int hidden =
      zxv_truth(android_host)
          ? u_is(u_read(props, "importantForAccessibility"), "no-hide-descendants")
          : zxv_truth(u_read(props, "accessibilityElementsHidden"));
  access_field(out, props, "aria-hidden", hidden ? zxv_boolean(1) : zxv_undefined());
}
