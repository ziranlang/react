/* React style objects use CSS names for custom properties, camel case for
 * standard properties and numeric pixels except for unitless values. */
static int unitless(zx_value key) {
  const char *names[] = {"opacity",     "zIndex",        "lineHeight",  "flex",
                         "flexGrow",    "flexShrink",    "order",       "fontWeight",
                         "scale",       "gridRow",       "gridColumn",  "strokeWidth",
                         "fillOpacity", "strokeOpacity", "aspectRatio", "columnCount"};
  for (size_t i = 0; i < u_count(names); i++) {
    if (u_is(key, names[i])) {
      return 1;
    }
  }
  return 0;
}

static zx_value css_name(zx_value key) {
  zx_value name = zxv_string("");
  for (size_t i = 0; i < u_length(key); i++) {
    unsigned code = (unsigned)zxv_char_code(key, i);
    if (code >= 'A' && code <= 'Z') {
      name = u_suffix(name, "-");
      code += 'a' - 'A';
    }
    name = zxv_concat(name, zxv_char(code));
  }
  return name;
}

static zx_value style_text(zx_value style) {
  zx_value keys = zxv_keys(style), text = zxv_string("");
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(style, key);
    if (missing(value) || u_is(zxv_typeof(value), "boolean")) {
      continue;
    }
    int custom = u_length(key) >= 2 && zxv_char_code(key, 0) == '-' &&
                 zxv_char_code(key, 1) == '-';
    text = zxv_concat(text, custom ? key : css_name(key));
    text = zxv_concat(u_suffix(text, ":"), zxv_to_string(value));
    if (zxv_is_number(value) && zxv_as_number(value) && !custom && !unitless(key)) {
      text = u_suffix(text, "px");
    }
    text = u_suffix(text, ";");
  }
  return text;
}

static int event_name(zx_value key) {
  return u_length(key) > 2 && zxv_char_code(key, 0) == 'o' &&
         zxv_char_code(key, 1) == 'n' && zxv_char_code(key, 2) >= 'A' &&
         zxv_char_code(key, 2) <= 'Z';
}

static void set_attribute(zx_value frame, zx_value key, zx_value value) {
  if (u_is(key, "key") || u_is(key, "ref") || u_is(key, "children") ||
      event_name(key)) {
    return;
  }
  zx_value node = u_get(frame, "node"), tag = u_get(frame, "type");
  if ((u_is(key, "value") || u_is(key, "checked")) &&
      (u_is(tag, "select") || u_is(tag, "input") || u_is(tag, "textarea"))) {
    return;
  }
  if (u_is(key, "className")) {
    key = zxv_string("class");
  } else if (u_is(key, "htmlFor")) {
    key = zxv_string("for");
  } else if (u_is(key, "style") && u_is_object(value)) {
    value = style_text(value);
  } else if (u_is(key, "strokeWidth") || u_is(key, "strokeLinecap") ||
             u_is(key, "strokeLinejoin") || u_is(key, "fillRule") ||
             u_is(key, "clipRule")) {
    key = css_name(key);
  }
  if (u_is(zxv_typeof(value), "boolean") && !u_is(key, "draggable") &&
      !zxv_truth(zxv_method1(key, "startsWith", zxv_string("aria-"))) &&
      !zxv_truth(zxv_method1(key, "startsWith", zxv_string("data-")))) {
    value = zxv_truth(value) ? zxv_string("") : zxv_undefined();
  }
  if (missing(value)) {
    zxv_method1(node, "removeAttribute", key);
  } else {
    zxv_method2(node, "setAttribute", key, zxv_to_string(value));
  }
}

static void dom_attributes(zx_value frame) {
  zx_value props = u_get(frame, "props"), old = u_get(frame, "previous");
  u_set(frame, "handlers", zxv_undefined());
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
    if (!missing(value) && !zxv_equal(u_get(node, "value"), zxv_to_string(value))) {
      u_set(node, "value", zxv_to_string(value));
    }
    if (u_is(tag, "input") && !missing(checked)) {
      u_set(node, "checked", zxv_boolean(zxv_truth(checked)));
    }
  }
}
