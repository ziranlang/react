/* React Native describes a view to assistive technology with its own props.
 * The ARIA aliases on the same view take precedence. */
static zx_value access_role(zx_value role) {
  if (!zxv_is_string(role)) {
    return role;
  }
  if (u_is(role, "header")) {
    return zxv_string("heading");
  }
  if (u_is(role, "image")) {
    return zxv_string("img");
  }
  if (u_is(role, "imagebutton") || u_is(role, "togglebutton") ||
      u_is(role, "keyboardkey")) {
    return zxv_string("button");
  }
  if (u_is(role, "summary")) {
    return zxv_string("region");
  }
  return u_is(role, "adjustable") ? zxv_string("slider") : role;
}

static void access_field(zx_value out, zx_value props, zx_value aria,
                         zx_value fallback) {
  zx_value value = u_eval(zxv_get(props, aria));
  if (u_is_undefined(value) || u_is_null(value)) {
    value = fallback;
  }
  if (!u_is_undefined(value) && !u_is_null(value)) {
    zxv_set(out, aria, value);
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
  access_field(out, props, zxv_string("aria-label"),
               u_read(props, "accessibilityLabel"));
  access_field(out, props, zxv_string("aria-labelledby"),
               u_read(props, "accessibilityLabelledBy"));
  zx_value role = u_read(props, "role");
  if (u_is_undefined(role)) {
    role = access_role(u_read(props, "accessibilityRole"));
  }
  if (!u_is_undefined(role)) {
    u_set(out, "role", role);
  }
  access_field(out, props, zxv_string("aria-description"),
               u_read(props, "accessibilityHint"));
  if (zxv_truth(u_read(props, "accessible"))) {
    u_set(out, "accessible", zxv_boolean(1));
  }
  zx_value state = u_read(props, "accessibilityState"),
           value = u_read(props, "accessibilityValue"),
           live = u_read(props, "accessibilityLiveRegion");
  /* Keep both keys literal for the portable compiler. The ARIA attribute can
   * be present even when the native group is missing. */
#define ACCESS_MEMBER(group, key, aria)                                                \
  access_field(out, props, zxv_string(aria),                                           \
               u_is_object(group) ? u_get(group, key) : zxv_undefined())
  ACCESS_MEMBER(state, "disabled", "aria-disabled");
  ACCESS_MEMBER(state, "selected", "aria-selected");
  ACCESS_MEMBER(state, "checked", "aria-checked");
  ACCESS_MEMBER(state, "expanded", "aria-expanded");
  ACCESS_MEMBER(state, "busy", "aria-busy");
  ACCESS_MEMBER(value, "min", "aria-valuemin");
  ACCESS_MEMBER(value, "max", "aria-valuemax");
  ACCESS_MEMBER(value, "now", "aria-valuenow");
  ACCESS_MEMBER(value, "text", "aria-valuetext");
#undef ACCESS_MEMBER
  access_field(out, props, zxv_string("aria-live"),
               u_is(live, "none") ? zxv_string("off") : live);
  access_field(out, props, zxv_string("aria-modal"),
               u_read(props, "accessibilityViewIsModal"));
  int hidden =
      zxv_truth(android_host)
          ? u_is(u_read(props, "importantForAccessibility"), "no-hide-descendants")
          : zxv_truth(u_read(props, "accessibilityElementsHidden"));
  access_field(out, props, zxv_string("aria-hidden"),
               hidden ? zxv_boolean(1) : zxv_undefined());
}
