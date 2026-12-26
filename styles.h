/* React style objects use CSS names for custom properties, camel case for
 * standard properties and numeric pixels except for unitless values. */
static int unitless(zx_value key) {
  const char *names[] = {"animationIterationCount",
                         "aspectRatio",
                         "borderImageOutset",
                         "borderImageSlice",
                         "borderImageWidth",
                         "boxFlex",
                         "boxFlexGroup",
                         "boxOrdinalGroup",
                         "columnCount",
                         "columns",
                         "flex",
                         "flexGrow",
                         "flexPositive",
                         "flexShrink",
                         "flexNegative",
                         "flexOrder",
                         "gridArea",
                         "gridRow",
                         "gridRowEnd",
                         "gridRowSpan",
                         "gridRowStart",
                         "gridColumn",
                         "gridColumnEnd",
                         "gridColumnSpan",
                         "gridColumnStart",
                         "fontWeight",
                         "lineClamp",
                         "lineHeight",
                         "opacity",
                         "order",
                         "orphans",
                         "scale",
                         "tabSize",
                         "widows",
                         "zIndex",
                         "zoom",
                         "fillOpacity",
                         "floodOpacity",
                         "stopOpacity",
                         "strokeDasharray",
                         "strokeDashoffset",
                         "strokeMiterlimit",
                         "strokeOpacity",
                         "strokeWidth",
                         "MozAnimationIterationCount",
                         "MozBoxFlex",
                         "MozBoxFlexGroup",
                         "MozLineClamp",
                         "msAnimationIterationCount",
                         "msFlex",
                         "msZoom",
                         "msFlexGrow",
                         "msFlexNegative",
                         "msFlexOrder",
                         "msFlexPositive",
                         "msFlexShrink",
                         "msGridColumn",
                         "msGridColumnSpan",
                         "msGridRow",
                         "msGridRowSpan",
                         "WebkitAnimationIterationCount",
                         "WebkitBoxFlex",
                         "WebKitBoxFlexGroup",
                         "WebkitBoxOrdinalGroup",
                         "WebkitColumnCount",
                         "WebkitColumns",
                         "WebkitFlex",
                         "WebkitFlexGrow",
                         "WebkitFlexPositive",
                         "WebkitFlexShrink",
                         "WebkitLineClamp"};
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

/* A private entry per CSS name. The limit bounds app-defined names. */
static zx_value style_parts;
static int style_part_count;

static zx_value style_part(zx_value key) {
  if (zxv_value_type(style_parts) != ZXV_OBJECT) {
    style_parts = zxv_object();
    zxv_set_prototype(style_parts, zxv_null());
  }
  zx_value part = zxv_get(style_parts, key);
  if (!u_is_undefined(part)) {
    return part;
  }
  int custom = u_length(key) >= 2 && zxv_char_code(key, 0) == '-' &&
               zxv_char_code(key, 1) == '-';
  part = zxv_record("prefix", u_suffix(custom ? key : css_name(key), ":"), "suffix",
                    zxv_string(custom || unitless(key) ? ";" : "px;"), "number",
                    zxv_undefined(), "declaration", zxv_undefined());
  if (style_part_count < 512) {
    style_part_count++;
    zxv_set(style_parts, key, part);
  }
  return part;
}

/* Adjacent cells often share dimensions. Keep only the last numeric declaration
 * for each property. Strings and objects still convert on every render. */
static zx_value numeric_declaration(zx_value part, zx_value value) {
  if (zxv_equal(u_get(part, "number"), value)) {
    return u_get(part, "declaration");
  }
  zx_value suffix = zxv_as_number(value) ? u_get(part, "suffix") : zxv_string(";");
  zx_value text = zxv_concat(u_get(part, "prefix"), zxv_to_string(value));
  text = zxv_concat(text, suffix);
  u_set(part, "number", value);
  u_set(part, "declaration", text);
  return text;
}

static zx_value style_text_keys(zx_value style, zx_value keys) {
  zx_value text = zxv_string("");
  size_t count = (size_t)zxv_length(keys);
  for (size_t i = 0; i < count; i++) {
    zx_value key = u_at(keys, i), value = zxv_get(style, key);
    double type = zxv_value_type(value);
    if (type == ZXV_UNDEFINED || type == ZXV_NULL || type == ZXV_BOOLEAN) {
      continue;
    }
    zx_value part = style_part(key);
    if (type == ZXV_NUMBER) {
      text = zxv_concat(text, numeric_declaration(part, value));
    } else {
      text = zxv_concat(zxv_concat(text, u_get(part, "prefix")), zxv_to_string(value));
      text = u_suffix(text, ";");
    }
  }
  return text;
}

static zx_value style_text(zx_value style) {
  return style_text_keys(style, zxv_keys(style));
}
