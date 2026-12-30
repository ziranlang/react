/* Shadows, grounds and origins that React Native writes as numbers and objects, as the
 * text that CSS has for them. */
static zx_value color_css(zx_value input);

static zx_value rgba_text(double r, double g, double b, double a);

static double color_byte(double value, double divisor);

static int is_nothing(zx_value value);

static zx_value color_rgba(zx_value input);

static zx_value process_color(zx_value input);

/* Takes the property NAME out of STYLE. */
static zx_value look_take(zx_value style, const char *name) {
  zx_value value = u_get(style, name);
  if (!u_is_undefined(value)) {
    zxv_delete_property(style, zxv_string(name));
  }
  return value;
}

static zx_value look_length(zx_value value) {
  return zxv_is_number(value)   ? u_suffix(zxv_to_string(value), "px")
         : zxv_is_string(value) ? value
                                : zxv_string("0px");
}

static zx_value look_word(zx_value text, zx_value word) {
  return zxv_concat(u_length(text) ? u_suffix(text, " ") : text, word);
}

static zx_value look_part(zx_value text, zx_value part) {
  return zxv_concat(u_length(text) ? u_suffix(text, ", ") : text, part);
}

static zx_value shadow_text(zx_value shadow) {
  static const char *const names[] = {"offsetX", "offsetY", "blurRadius",
                                      "spreadDistance"};
  zx_value text = zxv_string(""), color = u_get(shadow, "color");
  for (size_t i = 0; i < u_count(names); i++) {
    text = look_word(text, look_length(u_get(shadow, names[i])));
  }
  color = is_nothing(color) ? zxv_string("black") : color_css(color);
  if (zxv_is_string(color)) {
    text = look_word(text, color);
  }
  return zxv_truth(u_get(shadow, "inset")) ? look_word(text, zxv_string("inset"))
                                           : text;
}

/* Each part of LIST as SHOW writes it, or LIST if it is a text already. */
static zx_value look_list(zx_value list, zx_value (*show)(zx_value)) {
  if (!zxv_is_array(list)) {
    return list;
  }
  zx_value text = zxv_string("");
  for (size_t i = 0; i < u_length(list); i++) {
    zx_value item = u_at(list, i);
    text = look_part(text, u_is_object(item) ? show(item) : zxv_to_string(item));
  }
  return u_length(text) ? text : zxv_string("none");
}

static zx_value pair_text(zx_value pair) {
  return look_word(look_length(u_get(pair, "x")), look_length(u_get(pair, "y")));
}

static zx_value size_text(zx_value size) {
  zx_value x = u_get(size, "x"), y = u_get(size, "y"), usual = zxv_string("auto");
  return look_word(is_nothing(x) ? usual : look_length(x),
                   is_nothing(y) ? usual : look_length(y));
}

/* {top: 4, left: "10%"} is `left 10% top 4px`. */
static zx_value position_text(zx_value place) {
  static const char *const sides[] = {"left", "right", "top", "bottom"};
  zx_value text = zxv_string("");
  for (size_t i = 0; i < u_count(sides); i++) {
    zx_value value = u_get(place, sides[i]);
    if (!is_nothing(value)) {
      text = look_word(look_word(text, zxv_string(sides[i])), look_length(value));
    }
  }
  return text;
}

static zx_value stops_text(zx_value text, zx_value stops) {
  for (size_t i = 0; i < u_length(stops); i++) {
    zx_value stop = u_at(stops, i), color = u_get(stop, "color"),
             places = u_get(stop, "positions"),
             part = is_nothing(color) ? zxv_string("") : color_css(color);
    if (!zxv_is_string(part)) {
      return zxv_undefined();
    }
    for (size_t j = 0; j < u_length(places); j++) {
      part = look_word(part, look_length(u_at(places, j)));
    }
    text = look_part(text, part);
  }
  return u_suffix(text, ")");
}

static zx_value radial_text(zx_value image) {
  zx_value shape = u_get(image, "shape"), size = u_get(image, "size"),
           place = u_get(image, "position"), text = zxv_string("");
  if (zxv_is_string(shape)) {
    text = shape;
  }
  if (u_is_object(size)) {
    text = look_word(text, look_length(u_get(size, "x")));
    if (!u_is(shape, "circle")) {
      text = look_word(text, look_length(u_get(size, "y")));
    }
  } else if (zxv_is_string(size)) {
    text = look_word(text, size);
  }
  if (u_is_object(place)) {
    text = look_word(look_word(text, zxv_string("at")), position_text(place));
  }
  return text;
}

static zx_value image_text(zx_value image) {
  int radial = u_is(u_get(image, "type"), "radial-gradient");
  zx_value way = u_get(image, "direction"),
           head = radial               ? radial_text(image)
                  : zxv_is_string(way) ? way
                                       : zxv_string("180deg"),
           text = zxv_string(radial ? "radial-gradient(" : "linear-gradient(");
  if (!u_length(head)) {
    return zxv_concat(text, stops_text(zxv_string(""), u_get(image, "colorStops")));
  }
  return zxv_concat(text, stops_text(head, u_get(image, "colorStops")));
}

static void look_from(zx_value style, const char *name, const char *own,
                      zx_value (*show)(zx_value)) {
  zx_value value = u_get(style, own), older = look_take(style, name);
  if (is_nothing(value)) {
    value = older;
  }
  if (!is_nothing(value)) {
    u_set(style, own, look_list(value, show));
  }
}

/* COLOR, any that React Native knows, with a PART of its opacity. */
static zx_value faded(zx_value color, double part) {
  zx_value rgba = color_rgba(color);
  if (!zxv_is_number(rgba)) {
    return rgba_text(0, 0, 0, part);
  }
  double value = u_value_number(rgba);
  return rgba_text(color_byte(value, 16777216), color_byte(value, 65536),
                   color_byte(value, 256), color_byte(value, 1) / 255 * part);
}

/* Android lights a raised view from above. Only a view with a ground has a shadow. */
static void raise_box(zx_value style) {
  zx_value height = look_take(style, "elevation"),
           color = look_take(style, "shadowColor"), own = u_get(style, "boxShadow");
  double up = zxv_is_number(height) ? u_value_number(height) : 0;
  zx_value ground = u_get(style, "backgroundColor");
  if (up <= 0 || is_nothing(ground) || u_is(ground, "transparent")) {
    return;
  }
  zx_value sides = zxv_record("offsetY", zxv_number(up / 2), "blurRadius",
                              zxv_number(up), "color", faded(color, .24)),
           around = zxv_record("blurRadius", zxv_number(up / 2 + 1), "color",
                               faded(color, .16)),
           text = look_part(shadow_text(sides), shadow_text(around));
  u_set(style, "boxShadow", is_nothing(own) ? text : look_part(own, text));
}

/* Android draws it if it lies aside or is blurred. */
static void text_shadow(zx_value style) {
  zx_value offset = look_take(style, "textShadowOffset"),
           radius = look_take(style, "textShadowRadius"),
           color = look_take(style, "textShadowColor");
  offset = u_is_object(offset) ? offset : zxv_object();
  double x = u_num(offset, "width"), y = u_num(offset, "height"),
         blur = zxv_is_number(radius) ? u_value_number(radius) : 0;
  color = is_nothing(color) ? rgba_text(0, 0, 0, 1. / 3) : color_css(color);
  if ((x == 0 && y == 0 && blur <= 0) || !zxv_is_string(color)) {
    return;
  }
  zx_value text = look_word(look_length(zxv_number(x)), look_length(zxv_number(y)));
  text = look_word(text, look_length(zxv_number(blur)));
  u_set(style, "textShadow", look_word(text, color));
}

static zx_value origin_text(zx_value origin) {
  return look_word(look_length(u_at(origin, 0)), look_length(u_at(origin, 1)));
}

#include "native_effects.h"

static zx_value look_names;

/* STYLE is owned by the caller, like that of native_style. */
static void native_looks(zx_value style) {
  static const char *const names[] = {"boxShadow",
                                      "filter",
                                      "backfaceVisibility",
                                      "elevation",
                                      "shadowColor",
                                      "textShadowOffset",
                                      "textShadowRadius",
                                      "textShadowColor",
                                      "transformOrigin",
                                      "backgroundImage",
                                      "backgroundSize",
                                      "backgroundPosition",
                                      "backgroundRepeat",
                                      "experimental_backgroundImage",
                                      "experimental_backgroundSize",
                                      "experimental_backgroundPosition",
                                      "experimental_backgroundRepeat"};
  if (zxv_value_type(look_names) != ZXV_OBJECT) {
    look_names = zxv_object();
    zxv_set_prototype(look_names, zxv_null());
    for (size_t i = 0; i < u_count(names); i++) {
      u_number(look_names, names[i], 1);
    }
  }
  zx_value keys = zxv_keys(style);
  size_t i = 0, count = (size_t)zxv_length(keys);
  while (i < count && u_is_undefined(zxv_get(look_names, u_at(keys, i)))) {
    i++;
  }
  if (i == count) {
    return;
  }
  zx_value origin = u_get(style, "transformOrigin"), shadow = u_get(style, "boxShadow");
  if (zxv_is_array(origin)) {
    u_set(style, "transformOrigin", origin_text(origin));
  }
  if (zxv_is_array(shadow)) {
    u_set(style, "boxShadow", look_list(shadow, shadow_text));
  }
  native_effects(style);
  raise_box(style);
  text_shadow(style);
  look_from(style, "experimental_backgroundImage", "backgroundImage", image_text);
  look_from(style, "experimental_backgroundSize", "backgroundSize", size_text);
  look_from(style, "experimental_backgroundPosition", "backgroundPosition",
            position_text);
  look_from(style, "experimental_backgroundRepeat", "backgroundRepeat", pair_text);
}
