static int event_name(zx_value key) {
  return u_length(key) > 2 && zxv_char_code(key, 0) == 'o' &&
         zxv_char_code(key, 1) == 'n' && zxv_char_code(key, 2) >= 'A' &&
         zxv_char_code(key, 2) <= 'Z';
}

static void set_attribute(zx_value frame, zx_value key, zx_value value) {
  if (event_name(key)) {
    return;
  }
  zx_value node = u_get(frame, "node"), tag = u_get(frame, "type");
  if (u_is(key, "dangerouslySetInnerHTML")) {
    u_set(node, "innerHTML",
          missing(value) ? zxv_string("") : zxv_to_string(u_get(value, "__html")));
    return;
  }
  if (reserved_name(key)) {
    return;
  }
  if ((u_is(key, "value") || u_is(key, "checked")) &&
      (u_is(tag, "select") || u_is(tag, "input") || u_is(tag, "textarea"))) {
    return;
  }
  value = attribute_value(key, value);
  key = attribute_name(key);
  if (missing(value)) {
    zxv_method1(node, "removeAttribute", key);
  } else {
    zxv_method2(node, "setAttribute", key, value);
  }
}

static void dom_attributes(zx_value frame) {
  zx_value props = u_get(frame, "props"), old = u_get(frame, "previous");
  u_set(frame, "handlers", zxv_undefined());
  if (u_is(u_get(frame, "type"), "form") && u_is_function(u_get(props, "action"))) {
    u_set(u_get(u_get(frame, "dom"), "events"), "submit", zxv_boolean(1));
  }
  if (u_is_object(old)) {
    zx_value previous = zxv_keys(old);
    for (size_t i = 0; i < u_length(previous); i++) {
      zx_value key = u_at(previous, i);
      if (u_is_undefined(zxv_get(props, key))) {
        set_attribute(frame, key, zxv_undefined());
      }
    }
  }
  zx_value keys = zxv_keys(props);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(props, key);
    if (event_name(key) && u_is_function(value)) {
      dom_handler(frame, key);
    } else if (!u_is_object(old) || !same_value(zxv_get(old, key), value)) {
      set_attribute(frame, key, value);
    }
  }
  u_set(frame, "previous", props);
}

/* Selects need their options in place. Do not reset the editing caret when
 * the browser already holds the requested controlled value. */
static void dom_control(zx_value frame) {
  zx_value tag = u_get(frame, "type"), props = u_get(frame, "props"),
           node = u_get(frame, "node");
  if (u_is(tag, "input") || u_is(tag, "textarea") || u_is(tag, "select")) {
    zx_value value = u_get(props, "value"), checked = u_get(props, "checked");
    /* Uncontrolled fields take their defaults once, then belong to the user. */
    if (!zxv_truth(u_get(frame, "defaulted"))) {
      u_set(frame, "defaulted", zxv_boolean(1));
      int select = u_is(tag, "select");
      if (missing(value) && !missing(u_get(props, "defaultValue"))) {
        value = zxv_to_string(u_get(props, "defaultValue"));
        if (select) {
          u_set(node, "value", value);
        } else {
          u_set(node, "defaultValue", value);
        }
        value = zxv_undefined();
      }
      if (missing(checked) && !missing(u_get(props, "defaultChecked"))) {
        u_set(node, "defaultChecked",
              zxv_boolean(zxv_truth(u_get(props, "defaultChecked"))));
      }
    }
    if (!missing(value) && !zxv_equal(u_get(node, "value"), zxv_to_string(value))) {
      u_set(node, "value", zxv_to_string(value));
    }
    if (u_is(tag, "input") && !missing(checked)) {
      u_set(node, "checked", zxv_boolean(zxv_truth(checked)));
    }
  }
}
