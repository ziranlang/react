/* Public numeric colors are RRGGBBAA. Platform APIs consume AARRGGBB,
 * represented as a signed Java int on Android. */
static zx_value color_rgba(zx_value value) {
  if (u_is_null(value) || u_is_undefined(value)) {
    return value;
  }
  if (zxv_is_number(value)) {
    double n = u_value_number(value);
    return n >= 0 && n <= 4294967295.0 && n == floor(n) ? value : zxv_undefined();
  }
  if (!zxv_is_string(value) || u_is(value, "currentColor")) {
    return zxv_undefined();
  }
  /* CSS allows percentages in rgb() and names in capitals. React Native does not. */
  int hex = zxv_truth(zxv_method1(value, "startsWith", zxv_string("#"))),
      rgb = zxv_truth(zxv_method1(value, "startsWith", zxv_string("rgb"))),
      percent = zxv_truth(zxv_method1(value, "includes", zxv_string("%")));
  if ((rgb && percent) ||
      (!hex && !zxv_equal(zxv_method0(value, "toLowerCase"), value))) {
    return zxv_undefined();
  }
  zx_value answer =
      zxv_call1(zxv_service("react"), zxv_concat(zxv_string("color:"), value));
  if (!zxv_is_string(answer)) {
    return zxv_undefined();
  }
  zx_value number = u_get(zxv_json_parse_safe(answer), "value");
  return zxv_is_number(number) ? number : zxv_undefined();
}

static zx_value process_color(zx_value input) {
  zx_value rgba = color_rgba(input);
  if (!zxv_is_number(rgba)) {
    return rgba;
  }
  double value = u_value_number(rgba), rgb = floor(value / 256);
  double result = rgb + (value - rgb * 256) * 16777216;
  if (zxv_truth(android_host) && result >= 2147483648.0) {
    result -= 4294967296.0;
  }
  return zxv_number(result);
}

static zx_value rgba_text(double r, double g, double b, double a) {
  zx_value text =
      zxv_concat(zxv_string("rgba("), zxv_to_string(zxv_number(floor(r + 0.5))));
  text = zxv_concat(u_suffix(text, ", "), zxv_to_string(zxv_number(floor(g + 0.5))));
  text = zxv_concat(u_suffix(text, ", "), zxv_to_string(zxv_number(floor(b + 0.5))));
  return u_suffix(zxv_concat(u_suffix(text, ", "), zxv_to_string(zxv_number(a))), ")");
}

static double color_byte(double value, double divisor) {
  return floor(value / divisor) - floor(value / (divisor * 256)) * 256;
}

static zx_value color_css(zx_value input) {
  zx_value rgba = color_rgba(input);
  if (!zxv_is_number(rgba)) {
    return rgba;
  }
  double value = u_value_number(rgba);
  return rgba_text(color_byte(value, 16777216), color_byte(value, 65536),
                   color_byte(value, 256), color_byte(value, 1) / 255);
}

static zx_value platform_color(zx_value ignored, zx_value args) {
  (void)ignored;
  double argb = u_value_number(host_sync(zxv_string("platformColor"), args));
  return rgba_text(color_byte(argb, 65536), color_byte(argb, 256), color_byte(argb, 1),
                   color_byte(argb, 16777216) / 255);
}
