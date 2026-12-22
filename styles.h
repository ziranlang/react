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
  /* Property names recur on every row. Keep the common ones out of the
   * per-character conversion path without caching arbitrary user keys. */
  if (u_is(key, "width") || u_is(key, "height") || u_is(key, "display") ||
      u_is(key, "padding") || u_is(key, "gap") || u_is(key, "flex")) {
    return key;
  }
  if (u_is(key, "flexDirection")) {
    return zxv_string("flex-direction");
  }
  if (u_is(key, "flexShrink")) {
    return zxv_string("flex-shrink");
  }
  if (u_is(key, "alignItems")) {
    return zxv_string("align-items");
  }
  if (u_is(key, "justifyContent")) {
    return zxv_string("justify-content");
  }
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
    if (u_is_undefined(value) || u_is_null(value) ||
        u_is(zxv_typeof(value), "boolean")) {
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
