/* Filters, blend modes and hidden backs, by the rules of React Native's processFilter
 * and its Android views. */
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  double number;
  char unit[8];
} EffectAmount;

/* The number at the start of TEXT and the letters behind it. Without a number it is 0,
 * as in JavaScript's Number(""). */
static const char *effect_amount(const char *text, EffectAmount *out) {
  char *end = NULL;
  size_t letters = 0;
  out->number = 0;
  if (*text && strchr("+-.0123456789", *text)) {
    out->number = strtod(text, &end);
  }
  const char *at = end ? end : text;
  while (*at && (isalpha((unsigned char)*at) || *at == '%')) {
    if (letters + 1 < sizeof out->unit) {
      out->unit[letters++] = *at;
    }
    at++;
  }
  out->unit[letters] = 0;
  return at;
}

static const char *const effect_names[][2] = {
    {"brightness", "brightness"}, {"contrast", "contrast"},
    {"grayscale", "grayscale"},   {"invert", "invert"},
    {"opacity", "opacity"},       {"saturate", "saturate"},
    {"sepia", "sepia"},           {"blur", "blur"},
    {"hueRotate", "hue-rotate"}};

/* A function of a filter as CSS writes it, or undefined if React Native refuses it. */
static zx_value effect_text(const char *name, EffectAmount amount) {
  const char *unit = amount.unit, *ending = "";
  size_t at = 0;
  while (at < u_count(effect_names) && strcmp(name, effect_names[at][0]) &&
         strcmp(name, effect_names[at][1])) {
    at++;
  }
  if (at == u_count(effect_names)) {
    return zxv_undefined();
  }
  const char *css = effect_names[at][1];
  if (!strcmp(css, "hue-rotate")) {
    if (amount.number != 0 && strcmp(unit, "deg") && strcmp(unit, "rad")) {
      return zxv_undefined();
    }
    amount.number *= strcmp(unit, "rad") ? 1 : 180 / 3.141592653589793;
    ending = "deg";
  } else if (amount.number < 0 || (*unit && strcmp(unit, "px") &&
                                   (strcmp(unit, "%") || !strcmp(css, "blur")))) {
    return zxv_undefined();
  } else if (!strcmp(css, "blur")) {
    ending = "px";
  } else if (!strcmp(unit, "%")) {
    amount.number /= 100;
  }
  zx_value text = u_suffix(zxv_string(css), "(");
  return u_suffix(
      u_suffix(zxv_concat(text, zxv_to_string(zxv_number(amount.number))), ending),
      ")");
}

/* The length of a shadow, or no number. Words need px unless they are 0. */
static double effect_length(zx_value value) {
  if (!zxv_is_string(value)) {
    return zxv_is_number(value) ? u_value_number(value) : NAN;
  }
  char *text = zxv_utf8(value);
  EffectAmount amount;
  if (!text) {
    return NAN;
  }
  effect_amount(text, &amount);
  int known = *amount.unit ? !strcmp(amount.unit, "px") : !strcmp(text, "0");
  free(text);
  return known ? amount.number : NAN;
}

/* The sizes X, Y and the deviation of a drop shadow and its color, or undefined. */
static zx_value effect_shadow(zx_value x, zx_value y, zx_value deviation,
                              zx_value color) {
  double sizes[] = {effect_length(x), effect_length(y),
                    is_nothing(deviation) ? 0 : effect_length(deviation)};
  zx_value text = zxv_string("drop-shadow(");
  if (!u_is_finite(sizes[0]) || !u_is_finite(sizes[1]) || !(sizes[2] >= 0)) {
    return zxv_undefined();
  }
  for (size_t i = 0; i < u_count(sizes); i++) {
    text = u_suffix(zxv_concat(text, zxv_to_string(zxv_number(sizes[i]))), "px ");
  }
  color = is_nothing(color) ? zxv_string("black") : color_css(color);
  return zxv_is_string(color) ? u_suffix(zxv_concat(text, color), ")")
                              : zxv_undefined();
}

/* `2px 3px 4px red`: the color may stand first or last. */
static zx_value effect_shadow_words(zx_value words) {
  zx_value size[3] = {zxv_undefined(), zxv_undefined(), zxv_undefined()},
           color = zxv_undefined(), word = zxv_string("");
  size_t count = 0, length = (size_t)zxv_length(words);
  int depth = 0, late = 0;
  for (size_t i = 0; i <= length; i++) {
    zx_value ch =
        i < length ? zxv_method1(words, "charAt", zxv_number(i)) : zxv_string(" ");
    int blank = !zxv_length(zxv_method0(ch, "trim"));
    depth += u_is(ch, "(") ? 1 : u_is(ch, ")") ? -1 : 0;
    if (!blank || depth) {
      word = zxv_concat(word, ch);
      continue;
    }
    if (!zxv_length(word)) {
      continue;
    }
    if (zxv_is_number(process_color(word))) {
      if (!is_nothing(color)) {
        return zxv_undefined();
      }
      color = word;
      late = count > 0;
    } else if (count == 3 || (count && late)) {
      return zxv_undefined();
    } else {
      size[count++] = word;
    }
    word = zxv_string("");
  }
  return effect_shadow(size[0], size[1], size[2], color);
}

/* FILTER in one text. All of it is gone if one of its functions is not valid. */
static zx_value filter_list(zx_value filter) {
  zx_value text = zxv_string("");
  for (size_t i = 0; i < u_length(filter); i++) {
    zx_value item = u_at(filter, i), key = u_at(zxv_keys(item), 0),
             value = zxv_get(item, key), part = zxv_undefined();
    if (u_is(key, "dropShadow")) {
      part =
          zxv_is_string(value)
              ? effect_shadow_words(value)
              : effect_shadow(u_get(value, "offsetX"), u_get(value, "offsetY"),
                              u_get(value, "standardDeviation"), u_get(value, "color"));
    } else if (zxv_is_string(value) || zxv_is_number(value)) {
      EffectAmount amount = {0};
      char *name = zxv_utf8(key),
           *words = zxv_is_string(value) ? zxv_utf8(value) : NULL;
      if (words) {
        effect_amount(words, &amount);
      } else {
        amount.number = u_value_number(value);
      }
      part = name ? effect_text(name, amount) : part;
      free(words);
      free(name);
    }
    if (u_is_undefined(part)) {
      return zxv_string("none");
    }
    text = look_word(text, part);
  }
  return u_length(text) ? text : zxv_string("none");
}

static zx_value filter_words(zx_value filter) {
  char *words = zxv_utf8(filter);
  zx_value list = zxv_array();
  for (char *at = words; at && *at;) {
    char *open = strchr(at, '('), *name = open, *end = open;
    int depth = 0;
    if (!open) {
      break;
    }
    while (name > at && (isalpha((unsigned char)name[-1]) || name[-1] == '-')) {
      name--;
      *name = (char)tolower((unsigned char)*name);
    }
    while (*end) {
      depth += *end == '(' ? 1 : *end == ')' ? -1 : 0;
      if (!depth) {
        break;
      }
      end++;
    }
    if (!*end) {
      break;
    }
    *open = *end = 0;
    zx_value item = zxv_object();
    u_set(item, !strcmp(name, "drop-shadow") ? "dropShadow" : name,
          zxv_string(open + 1));
    u_push(list, item);
    at = end + 1;
  }
  free(words);
  return filter_list(list);
}

static double turned_by(zx_value value) {
  EffectAmount amount = {0};
  char *words = zxv_is_string(value) ? zxv_utf8(value) : NULL;
  if (!words) {
    return 0;
  }
  effect_amount(words, &amount);
  double by = strcmp(amount.unit, "deg") ? 1 : 3.141592653589793 / 180;
  free(words);
  return amount.number * by;
}

/* Whether TRANSFORMS turn a view so that its back shows. */
static int shows_back(zx_value transforms) {
  double front = 1;
  for (size_t i = 0; zxv_is_array(transforms) && i < u_length(transforms); i++) {
    zx_value item = u_at(transforms, i), matrix = u_get(item, "matrix");
    front *=
        cos(turned_by(u_get(item, "rotateX"))) * cos(turned_by(u_get(item, "rotateY")));
    if (zxv_is_array(matrix) && u_length(matrix) == 16) {
      front *= u_at_number(matrix, 10);
    }
  }
  return front < 1e-9;
}

static void native_effects(zx_value style) {
  zx_value filter = u_get(style, "filter"),
           back = look_take(style, "backfaceVisibility");
  if (zxv_is_array(filter)) {
    u_set(style, "filter", filter_list(filter));
  } else if (zxv_is_string(filter)) {
    u_set(style, "filter", filter_words(filter));
  }
  if (!is_nothing(back) && !u_is(back, "visible") &&
      shows_back(u_get(style, "transform"))) {
    u_number(style, "opacity", 0);
  }
}
