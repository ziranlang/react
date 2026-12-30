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
  zx_value value = zxv_get(props, aria);
  if (u_is_undefined(value) && u_is_undefined(fallback)) {
    return;
  }
  value = u_eval(value);
  if (u_is_undefined(value) || u_is_null(value)) {
    value = fallback;
  }
  if (!u_is_undefined(value) && !u_is_null(value)) {
    zxv_set(out, aria, value);
  }
}

static zx_value access_action(zx_value binding, zx_value args) {
  zx_value event = target_event(zxv_string("onAccessibilityAction"),
                                zxv_record("actionName", u_at(args, 0)), EVENT_DIRECT);
  event_views(event, u_at(binding, 1), u_at(binding, 1));
  return zxv_call1(u_at(binding, 0), event);
}

/* Each view already visits its keys to install listeners. Remember which
 * groups it needs there, before evaluating any of their values. */
enum {
  ACCESS_ACTIONS = 1,
  ACCESS_LABEL = 2,
  ACCESS_DESCRIPTION = 4,
  ACCESS_STATE = 8,
  ACCESS_DETAILS = 16
};

static int access_group(zx_value name) {
  if (u_is(name, "accessibilityLabel") || u_is(name, "aria-label")) {
    return ACCESS_LABEL;
  }
  if (u_is(name, "accessibilityState") || u_is(name, "aria-disabled") ||
      u_is(name, "aria-selected") || u_is(name, "aria-checked") ||
      u_is(name, "aria-expanded") || u_is(name, "aria-busy")) {
    return ACCESS_STATE;
  }
  if (u_is(name, "accessibilityActions")) {
    return ACCESS_ACTIONS;
  }
  if (u_is(name, "accessibilityRole") || u_is(name, "accessible") ||
      u_is(name, "screenReaderFocusable") || u_is(name, "accessibilityLabelledBy") ||
      u_is(name, "aria-labelledby") || u_is(name, "accessibilityHint") ||
      u_is(name, "aria-description")) {
    return ACCESS_DESCRIPTION;
  }
  return ACCESS_DETAILS;
}

static void access_actions(zx_value out, zx_value props) {
  zx_value actions = u_read(props, "accessibilityActions");
  if (zxv_is_array(actions) && u_length(actions)) {
    zx_value handler = u_get(props, "onAccessibilityAction");
    zx_value record = zxv_record("items", actions);
    if (u_is_function(handler)) {
      u_set(record, "perform", zxv_bind(access_action, zxv_list(handler, out)));
    }
    u_set(out, "accessibilityActions", record);
  }
}

static void access_description(zx_value out, zx_value props) {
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
  /* Group descendants for assistive technology without setting a tab stop. */
  if (zxv_truth(u_read(props, "accessible")) ||
      zxv_truth(u_read(props, "screenReaderFocusable"))) {
    u_set(out, "accessible", zxv_boolean(1));
  }
}

/* Keep both keys literal for the portable compiler. The ARIA attribute can
 * be present even when the native group is missing. */
#define ACCESS_MEMBER(group, key, aria)                                                \
  access_field(out, props, zxv_string(aria),                                           \
               u_is_object(group) ? u_get(group, key) : zxv_undefined())

static void access_state(zx_value out, zx_value props) {
  zx_value state = u_read(props, "accessibilityState");
  ACCESS_MEMBER(state, "disabled", "aria-disabled");
  ACCESS_MEMBER(state, "selected", "aria-selected");
  ACCESS_MEMBER(state, "checked", "aria-checked");
  ACCESS_MEMBER(state, "expanded", "aria-expanded");
  ACCESS_MEMBER(state, "busy", "aria-busy");
}

static void access_details(zx_value out, zx_value props) {
  zx_value value = u_read(props, "accessibilityValue"),
           live = u_read(props, "accessibilityLiveRegion");
  ACCESS_MEMBER(value, "min", "aria-valuemin");
  ACCESS_MEMBER(value, "max", "aria-valuemax");
  ACCESS_MEMBER(value, "now", "aria-valuenow");
  ACCESS_MEMBER(value, "text", "aria-valuetext");
  access_field(out, props, zxv_string("aria-live"),
               u_is(live, "none") ? zxv_string("off") : live);
  access_field(out, props, zxv_string("aria-modal"),
               u_read(props, "accessibilityViewIsModal"));
  /* Desktop hosts accept both native visibility conventions. */
  int hidden = (!zxv_truth(ios_host) && u_is(u_read(props, "importantForAccessibility"),
                                             "no-hide-descendants")) ||
               (!zxv_truth(android_host) &&
                zxv_truth(u_read(props, "accessibilityElementsHidden")));
  access_field(out, props, zxv_string("aria-hidden"),
               hidden ? zxv_boolean(1) : zxv_undefined());
}

#undef ACCESS_MEMBER

static void access_props(zx_value out, zx_value props, int groups) {
  if (groups & ACCESS_ACTIONS) {
    access_actions(out, props);
  }
  if (groups & ACCESS_LABEL) {
    access_field(out, props, zxv_string("aria-label"),
                 u_read(props, "accessibilityLabel"));
  }
  if (groups & ACCESS_DESCRIPTION) {
    access_description(out, props);
  }
  if (groups & ACCESS_STATE) {
    access_state(out, props);
  }
  if (groups & ACCESS_DETAILS) {
    access_details(out, props);
  }
}
