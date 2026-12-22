/* Translate React Native style values that CSS writes differently. */
static zx_value transform_text(zx_value transforms) {
  zx_value text = zxv_string("");
  for (size_t i = 0; i < u_length(transforms); i++) {
    zx_value item = u_at(transforms, i);
    if (!u_is_object(item)) {
      continue;
    }
    zx_value name = u_at(zxv_keys(item), 0), value = zxv_get(item, name);
    int length = u_is(name, "translateX") || u_is(name, "translateY") ||
                 u_is(name, "translate") || u_is(name, "perspective");
    zx_value parts = zxv_is_array(value) ? value : zxv_list(value);
    text = u_suffix(zxv_concat(u_length(text) ? u_suffix(text, " ") : text, name), "(");
    for (size_t j = 0; j < u_length(parts); j++) {
      zx_value part = u_at(parts, j);
      text = zxv_concat(j ? u_suffix(text, ",") : text, zxv_to_string(part));
      if (length && zxv_is_number(part)) {
        text = u_suffix(text, "px");
      }
    }
    text = u_suffix(text, ")");
  }
  return text;
}

static void edges(zx_value style, const char *key, const char *a, const char *b) {
  zx_value value = u_get(style, key);
  if (u_is_undefined(value)) {
    return;
  }
  if (u_is_undefined(u_get(style, a))) {
    u_set(style, a, value);
  }
  if (u_is_undefined(u_get(style, b))) {
    u_set(style, b, value);
  }
  u_set(style, key, zxv_undefined());
}

/* An application can translate the values of one style property itself. */
static zx_value set_processor(zx_value property, zx_value process) {
  zxv_set(style_processors, property, process);
  return zxv_undefined();
}

/* STYLE is owned by the caller. Lengths are density-independent pixels, also
 * for the line height, which CSS would read as a multiple of the font size. */
static void native_style(zx_value style) {
  zx_value processed = zxv_keys(style_processors);
  for (size_t i = 0; i < u_length(processed); i++) {
    zx_value key = u_at(processed, i), value = zxv_get(style, key);
    if (!u_is_undefined(value)) {
      zxv_set(style, key, zxv_call1(zxv_get(style_processors, key), value));
    }
  }
  edges(style, "paddingHorizontal", "paddingLeft", "paddingRight");
  edges(style, "paddingVertical", "paddingTop", "paddingBottom");
  edges(style, "marginHorizontal", "marginLeft", "marginRight");
  edges(style, "marginVertical", "marginTop", "marginBottom");
  zx_value height = u_get(style, "lineHeight");
  if (zxv_is_number(height)) {
    u_set(style, "lineHeight", u_suffix(height, "px"));
  }
  zx_value transforms = u_get(style, "transform");
  if (zxv_is_array(transforms)) {
    u_set(style, "transform", transform_text(transforms));
  }
  zx_value variants = u_get(style, "fontVariant");
  if (zxv_is_array(variants)) {
    u_set(style, "fontVariant", zxv_method1(variants, "join", zxv_string(" ")));
  }
}
