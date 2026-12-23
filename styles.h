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

/* What a declaration writes before and after a number. Every render uses the same
 * few names, so each is worked out once. The limit bounds invented names. */
static zx_value style_parts;
static int style_part_count;

static zx_value style_part(zx_value key) {
  if (!u_is_object(style_parts)) {
    style_parts = zxv_object();
  }
  zx_value part = zxv_get(style_parts, key);
  if (zxv_is_array(part)) {
    return part;
  }
  int custom = u_length(key) >= 2 && zxv_char_code(key, 0) == '-' &&
               zxv_char_code(key, 1) == '-';
  part = zxv_list(u_suffix(custom ? key : css_name(key), ":"),
                  zxv_string(custom || unitless(key) ? ";" : "px;"));
  if (style_part_count < 512) {
    style_part_count++;
    zxv_set(style_parts, key, part);
  }
  return part;
}

static zx_value style_text(zx_value style) {
  zx_value keys = zxv_keys(style), text = zxv_string("");
  for (size_t i = 0; i < (size_t)zxv_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(style, key);
    if (u_is_undefined(value) || u_is_null(value) ||
        u_is(zxv_typeof(value), "boolean")) {
      continue;
    }
    zx_value part = style_part(key);
    text = zxv_concat(zxv_concat(text, u_at(part, 0)), zxv_to_string(value));
    if (zxv_is_number(value) && zxv_as_number(value)) {
      text = zxv_concat(text, u_at(part, 1));
    } else {
      text = u_suffix(text, ";");
    }
  }
  return text;
}
