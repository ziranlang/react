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

/* The colors that every Android has, for the hosts without its resources. */
static const struct {
  const char *name, *color;
} android_colors[] = {{"black", "#000000"},
                      {"white", "#ffffff"},
                      {"transparent", "#00000000"},
                      {"background_dark", "#000000"},
                      {"background_light", "#ffffff"},
                      {"darker_gray", "#aaaaaa"},
                      {"holo_blue_bright", "#00ddff"},
                      {"holo_blue_dark", "#0099cc"},
                      {"holo_blue_light", "#33b5e5"},
                      {"holo_green_dark", "#669900"},
                      {"holo_green_light", "#99cc00"},
                      {"holo_orange_dark", "#ff8800"},
                      {"holo_orange_light", "#ffbb33"},
                      {"holo_purple", "#aa66cc"},
                      {"holo_red_dark", "#cc0000"},
                      {"holo_red_light", "#ff4444"}};

/* The first of NAMES that the host knows, as a CSS color, or null. */
static zx_value known_color(zx_value names) {
  if (zxv_truth(android_host)) {
    zx_value found = host_sync(zxv_string("platformColor"), names);
    double argb = u_value_number(found);
    return zxv_is_number(found)
               ? rgba_text(color_byte(argb, 65536), color_byte(argb, 256),
                           color_byte(argb, 1), color_byte(argb, 16777216) / 255)
               : zxv_null();
  }
  for (size_t i = 0; i < u_length(names); i++) {
    zx_value name = u_at(names, i);
    for (size_t j = 0; j < u_count(android_colors); j++) {
      if (zxv_equal(name, zxv_concat(zxv_string("@android:color/"),
                                     zxv_string(android_colors[j].name)))) {
        return zxv_string(android_colors[j].color);
      }
    }
  }
  return zxv_null();
}

/* PlatformColor: the first color that the phone knows, else the fallback in a last
 * argument { fallback }, else nothing to see. */
static zx_value platform_color(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value names = zxv_array(), last = u_at(args, u_length(args) - 1);
  for (size_t i = 0; i < u_length(args); i++) {
    if (zxv_is_string(u_at(args, i))) {
      u_push(names, u_at(args, i));
    }
  }
  zx_value color = known_color(names);
  if (u_is_null(color) && u_is_object(last)) {
    color = color_css(u_get(last, "fallback"));
  }
  return zxv_is_string(color) ? color : zxv_string("rgba(0, 0, 0, 0)");
}
