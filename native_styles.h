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

/* An application can translate the values of one style property itself. */
static zx_value set_processor(zx_value property, zx_value process) {
  zxv_set(style_processors, property, process);
  processor_keys = zxv_keys(style_processors);
  return zxv_undefined();
}

static double style_number(zx_value style, const char *name) {
  zx_value value = u_get(style, name);
  return zxv_is_number(value) ? u_value_number(value) : 0;
}

/* Yoga keeps the ratio of a box in a row and carries limits over to the other side,
 * where CSS stretches the box and limits only the side that is named. */
static void ratio_style(zx_value style) {
  double ratio = style_number(style, "aspectRatio");
  if (!(ratio > 0) || style_number(style, "flex") > 0 ||
      style_number(style, "flexGrow") > 0 ||
      !u_is_undefined(u_get(style, "flexBasis"))) {
    return;
  }
  int wide = !u_is_undefined(u_get(style, "width")),
      high = !u_is_undefined(u_get(style, "height"));
  double width = style_number(style, "width"), limit = style_number(style, "maxHeight");
  if (!high && limit > 0 && u_is_undefined(u_get(style, "maxWidth"))) {
    u_number(style, "maxWidth", limit * ratio);
    width = width > limit * ratio ? limit * ratio : width;
  }
  if (width > 0 && !high && u_is_undefined(u_get(style, "minHeight"))) {
    u_number(style, "height", width / ratio);
  } else if (!wide && style_number(style, "height") > 0) {
    u_number(style, "width", style_number(style, "height") * ratio);
  }
}

/* An app that runs from right to left reads the sides of its styles as the start and
 * the end, unless it asked for the sides themselves. */
static int swapped_sides, runs_rtl;

static void swap_sides(zx_value style) {
  static const char *const sides[][2] = {
      {"left", "insetInlineStart"},
      {"right", "insetInlineEnd"},
      {"marginLeft", "marginInlineStart"},
      {"marginRight", "marginInlineEnd"},
      {"paddingLeft", "paddingInlineStart"},
      {"paddingRight", "paddingInlineEnd"},
      {"borderLeftWidth", "borderInlineStartWidth"},
      {"borderRightWidth", "borderInlineEndWidth"},
      {"borderLeftColor", "borderInlineStartColor"},
      {"borderRightColor", "borderInlineEndColor"},
      {"borderTopLeftRadius", "borderTopStartRadius"},
      {"borderTopRightRadius", "borderTopEndRadius"},
      {"borderBottomLeftRadius", "borderBottomStartRadius"},
      {"borderBottomRightRadius", "borderBottomEndRadius"}};
  for (size_t i = 0; i < u_count(sides); i++) {
    zx_value value = u_get(style, sides[i][0]);
    if (!u_is_undefined(value) && !u_is_null(value)) {
      zxv_delete_property(style, zxv_string(sides[i][0]));
      u_set(style, sides[i][1], value);
    }
  }
}

/* Android reads the left of a text as the side where the app begins. */
static void begin_text(zx_value style) {
  zx_value side = u_get(style, "textAlign");
  if (runs_rtl && (u_is(side, "left") || u_is(side, "right"))) {
    u_set(style, "textAlign", zxv_string(u_is(side, "left") ? "right" : "left"));
  }
}

/* The features of a font that React Native's variants stand for on Android, where
 * those of an inner text replace all of an outer one. */
static zx_value variant_features(zx_value variants) {
  static const char *const features[][2] = {
      {"small-caps", "\"smcp\""},
      {"oldstyle-nums", "\"onum\""},
      {"lining-nums", "\"lnum\""},
      {"tabular-nums", "\"tnum\""},
      {"proportional-nums", "\"pnum\""},
      {"common-ligatures", "\"liga\",\"clig\""},
      {"no-common-ligatures", "\"liga\" off,\"clig\" off"},
      {"discretionary-ligatures", "\"dlig\""},
      {"no-discretionary-ligatures", "\"dlig\" off"},
      {"historical-ligatures", "\"hlig\""},
      {"no-historical-ligatures", "\"hlig\" off"},
      {"contextual", "\"calt\""},
      {"no-contextual", "\"calt\" off"}};
  static const char *const styles[] = {
      "one",     "two",     "three",     "four",     "five",     "six",      "seven",
      "eight",   "nine",    "ten",       "eleven",   "twelve",   "thirteen", "fourteen",
      "fifteen", "sixteen", "seventeen", "eighteen", "nineteen", "twenty"};
  zx_value text = zxv_string("");
  for (size_t i = 0; i < u_length(variants); i++) {
    zx_value variant = u_at(variants, i);
    char set[] = "\"ss00\"";
    const char *found = NULL;
    for (size_t j = 0; j < u_count(features); j++) {
      if (u_is(variant, features[j][0])) {
        found = features[j][1];
      }
    }
    for (size_t j = 0; j < u_count(styles); j++) {
      if (zxv_equal(variant,
                    zxv_concat(zxv_string("stylistic-"), zxv_string(styles[j])))) {
        set[3] = (char)('0' + (j + 1) / 10);
        set[4] = (char)('0' + (j + 1) % 10);
        found = set;
      }
    }
    if (found) {
      text = u_suffix(u_length(text) ? u_suffix(text, ",") : text, found);
    }
  }
  return u_length(text) ? text : zxv_string("normal");
}

/* The axes of a variable font, by name or as Android writes them. */
static zx_value variation_text(zx_value axes) {
  zx_value keys = zxv_method0(zxv_keys(axes), "sort"), text = zxv_string("");
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value axis = u_at(keys, i), value = zxv_get(axes, axis);
    if (zxv_length(axis) != 4) {
      zxv_throw(zxv_error(zxv_concat(
          zxv_string("Font variation axis tags must be exactly four printable ASCII "
                     "characters: "),
          zxv_to_string(axis))));
    }
    if (!zxv_is_number(value) || !isfinite(u_value_number(value))) {
      zxv_throw(zxv_error(
          zxv_concat(zxv_string("Font variation axis values must be finite numbers: "),
                     zxv_to_string(value))));
    }
    text = zxv_concat(u_length(text) ? u_suffix(text, ",\"") : zxv_string("\""), axis);
    text = zxv_concat(u_suffix(text, "\" "), zxv_to_string(value));
  }
  return u_length(text) ? text : zxv_string("normal");
}

static void font_style(zx_value style) {
  zx_value axes = u_get(style, "fontVariationSettings"),
           variants = u_get(style, "fontVariant");
  if (u_is_object(axes)) {
    u_set(style, "fontVariationSettings", variation_text(axes));
  }
  if (zxv_is_string(variants)) {
    variants = zxv_method1(variants, "split", zxv_string(" "));
  }
  if (zxv_is_array(variants)) {
    u_set(style, "fontFeatureSettings", variant_features(variants));
  }
}

/* STYLE is owned by the caller. Lengths are density-independent pixels, also
 * for the line height, which CSS would read as a multiple of the font size. */
static void native_style(zx_value style) {
  /* A processor may register another one. Keep the names for this pass. */
  zx_value processed = processor_keys;
  size_t count = (size_t)zxv_length(processed);
  for (size_t i = 0; i < count; i++) {
    zx_value key = u_at(processed, i), value = zxv_get(style, key);
    if (!u_is_undefined(value)) {
      zxv_set(style, key, zxv_call1(zxv_get(style_processors, key), value));
    }
  }
  if (swapped_sides) {
    swap_sides(style);
  }
  native_looks(style);
  ratio_style(style);
  zx_value height = u_get(style, "lineHeight");
  if (zxv_is_number(height)) {
    u_set(style, "lineHeight", u_suffix(height, "px"));
  }
  zx_value transforms = u_get(style, "transform");
  if (zxv_is_array(transforms)) {
    u_set(style, "transform", transform_text(transforms));
  }
  font_style(style);
  zx_value variants = u_get(style, "fontVariant");
  if (zxv_is_array(variants)) {
    u_set(style, "fontVariant", zxv_method1(variants, "join", zxv_string(" ")));
  }
}

/* React Native resolves a side from the most specific property that names it, in
 * whatever order a style lists them. CSS takes the last one. The ranks put a
 * weaker property first. A start edge beats a left margin and loses to a left
 * border, as in React Native 0.88.1. */
enum {
  STYLE_SHORTHAND,
  STYLE_GENERAL,
  STYLE_SIDES,
  STYLE_AXIS,
  STYLE_AXIS_ALIAS,
  STYLE_WEAK_SIDE,
  STYLE_PLAIN,
  STYLE_START,
  STYLE_START_ALIAS,
  STYLE_RANKS
};

static const struct {
  const char *name;
  unsigned rank;
  const char *first, *second; /* the CSS properties, when the names differ */
} style_ranks[] = {
    {"border", STYLE_SHORTHAND, NULL, NULL},
    {"borderTop", STYLE_SIDES, NULL, NULL},
    {"borderRight", STYLE_SIDES, NULL, NULL},
    {"borderBottom", STYLE_SIDES, NULL, NULL},
    {"borderLeft", STYLE_SIDES, NULL, NULL},
    {"margin", STYLE_GENERAL, NULL, NULL},
    {"padding", STYLE_GENERAL, NULL, NULL},
    {"inset", STYLE_GENERAL, NULL, NULL},
    {"borderWidth", STYLE_GENERAL, NULL, NULL},
    {"borderColor", STYLE_GENERAL, NULL, NULL},
    {"borderStyle", STYLE_GENERAL, NULL, NULL},
    {"borderRadius", STYLE_GENERAL, NULL, NULL},
    {"gap", STYLE_GENERAL, NULL, NULL},
    {"flex", STYLE_GENERAL, NULL, NULL},
    {"overflow", STYLE_GENERAL, NULL, NULL},
    {"background", STYLE_GENERAL, NULL, NULL},
    {"marginHorizontal", STYLE_AXIS, "marginLeft", "marginRight"},
    {"marginVertical", STYLE_AXIS, "marginTop", "marginBottom"},
    {"marginInline", STYLE_AXIS_ALIAS, "marginLeft", "marginRight"},
    {"marginBlock", STYLE_AXIS_ALIAS, "marginTop", "marginBottom"},
    {"marginBlockStart", STYLE_WEAK_SIDE, "marginTop", NULL},
    {"marginBlockEnd", STYLE_WEAK_SIDE, "marginBottom", NULL},
    {"marginStart", STYLE_START, "marginInlineStart", NULL},
    {"marginEnd", STYLE_START, "marginInlineEnd", NULL},
    {"marginInlineStart", STYLE_START_ALIAS, NULL, NULL},
    {"marginInlineEnd", STYLE_START_ALIAS, NULL, NULL},
    {"paddingHorizontal", STYLE_AXIS, "paddingLeft", "paddingRight"},
    {"paddingVertical", STYLE_AXIS, "paddingTop", "paddingBottom"},
    {"paddingInline", STYLE_AXIS_ALIAS, "paddingLeft", "paddingRight"},
    {"paddingBlock", STYLE_AXIS_ALIAS, "paddingTop", "paddingBottom"},
    {"paddingBlockStart", STYLE_WEAK_SIDE, "paddingTop", NULL},
    {"paddingBlockEnd", STYLE_WEAK_SIDE, "paddingBottom", NULL},
    {"paddingStart", STYLE_START, "paddingInlineStart", NULL},
    {"paddingEnd", STYLE_START, "paddingInlineEnd", NULL},
    {"paddingInlineStart", STYLE_START_ALIAS, NULL, NULL},
    {"paddingInlineEnd", STYLE_START_ALIAS, NULL, NULL},
    {"insetInline", STYLE_AXIS, "left", "right"},
    {"insetBlock", STYLE_AXIS, "top", "bottom"},
    {"insetBlockStart", STYLE_WEAK_SIDE, "top", NULL},
    {"insetBlockEnd", STYLE_WEAK_SIDE, "bottom", NULL},
    {"start", STYLE_START, "insetInlineStart", NULL},
    {"end", STYLE_START, "insetInlineEnd", NULL},
    {"insetInlineStart", STYLE_START_ALIAS, NULL, NULL},
    {"insetInlineEnd", STYLE_START_ALIAS, NULL, NULL},
    {"borderStartWidth", STYLE_WEAK_SIDE, "borderInlineStartWidth", NULL},
    {"borderEndWidth", STYLE_WEAK_SIDE, "borderInlineEndWidth", NULL},
    {"borderStartColor", STYLE_WEAK_SIDE, "borderInlineStartColor", NULL},
    {"borderEndColor", STYLE_WEAK_SIDE, "borderInlineEndColor", NULL},
    {"borderBlockColor", STYLE_START, "borderTopColor", "borderBottomColor"},
    {"borderBlockStartColor", STYLE_START_ALIAS, "borderTopColor", NULL},
    {"borderBlockEndColor", STYLE_START_ALIAS, "borderBottomColor", NULL},
    {"borderStartStartRadius", STYLE_AXIS, NULL, NULL},
    {"borderTopStartRadius", STYLE_WEAK_SIDE, "borderStartStartRadius", NULL},
    {"borderStartEndRadius", STYLE_AXIS, NULL, NULL},
    {"borderTopEndRadius", STYLE_WEAK_SIDE, "borderStartEndRadius", NULL},
    {"borderEndStartRadius", STYLE_AXIS, NULL, NULL},
    {"borderBottomStartRadius", STYLE_WEAK_SIDE, "borderEndStartRadius", NULL},
    {"borderEndEndRadius", STYLE_AXIS, NULL, NULL},
    {"borderBottomEndRadius", STYLE_WEAK_SIDE, "borderEndEndRadius", NULL}};

/* Index only the fixed set of overlapping properties. Ordinary names and
 * app-defined CSS variables never grow the table. */
static zx_value style_entries;

static int style_entry(zx_value key) {
  if (zxv_value_type(style_entries) != ZXV_OBJECT) {
    style_entries = zxv_object();
    zxv_set_prototype(style_entries, zxv_null());
    for (size_t i = 0; i < u_count(style_ranks); i++) {
      u_number(style_entries, style_ranks[i].name, i);
    }
  }
  zx_value entry = zxv_get(style_entries, key);
  return zxv_value_type(entry) == ZXV_NUMBER ? (int)zxv_as_number(entry) : -1;
}

#define style_rank(entry) ((entry) < 0 ? STYLE_PLAIN : style_ranks[entry].rank)

/* Whether a property of STYLE gives way to a more specific one. */
static int weak_style(zx_value style) {
  zx_value keys = zxv_keys(style);
  for (size_t i = 0; i < u_length(keys); i++) {
    int entry = style_entry(u_at(keys, i));
    if (style_rank(entry) < STYLE_PLAIN) {
      return 1;
    }
  }
  return 0;
}

/* Consecutive rows often have the same declarations with different sizes and
 * colors. Remember one ordering per small key count.
 * Only unaliased properties have an order independent of their values. */
enum { STYLE_ORDER_LIMIT = 16, STYLE_TOKEN_LIMIT = 64 };

static zx_value style_orders;

static zx_value previous_style(zx_value keys, size_t count) {
  if (zxv_value_type(style_orders) != ZXV_OBJECT) {
    style_orders = zxv_object();
    zxv_set_prototype(style_orders, zxv_null());
  }
  zx_value entry = u_at(style_orders, count);
  if (u_is_undefined(entry)) {
    return entry;
  }
  zx_value previous = u_get(entry, "keys");
  for (size_t i = 0; i < count; i++) {
    if (!zxv_equal(u_at(keys, i), u_at(previous, i))) {
      return zxv_undefined();
    }
  }
  return entry;
}

/* The native and animated renderers have already copied and processed the
 * style. Compare their final scalar values, never the caller's object identity.
 * Keep at most 16 numbers or short strings per ordering. */
static zx_value repeated_style_text(zx_value style, zx_value entry) {
  zx_value order = u_get(entry, "order"), values = u_get(entry, "values"),
           text = u_get(entry, "text");
  size_t count = (size_t)zxv_length(order);
  for (size_t i = 0; i < count; i++) {
    zx_value value = zxv_get(style, u_at(order, i));
    double type = zxv_value_type(value);
    if (type != ZXV_NUMBER &&
        !(type == ZXV_STRING && zxv_length(value) <= STYLE_TOKEN_LIMIT)) {
      /* Objects can change their string representation on each render. */
      u_set(entry, "text", zxv_undefined());
      return style_text_keys(style, order);
    }
    if (!zxv_equal(value, u_at(values, i))) {
      zxv_set(values, zxv_number(i), value);
      text = zxv_undefined();
    }
  }
  if (u_is_undefined(text)) {
    text = style_text_keys(style, order);
    u_set(entry, "text", text);
  }
  return text;
}

/* Overlapping declarations resolve in rank order. An absent value leaves
 * the preceding declaration in effect. */
static void write_style_property(zx_value out, zx_value style, zx_value key,
                                 int entry) {
  zx_value value = zxv_get(style, key);
  if (u_is_undefined(value) || u_is_null(value)) {
    return;
  }
  if (entry < 0 || !style_ranks[entry].first) {
    zxv_set(out, key, value);
    return;
  }
  u_set(out, style_ranks[entry].first, value);
  if (style_ranks[entry].second) {
    u_set(out, style_ranks[entry].second, value);
  }
}

/* STYLE, whose names are KEYS, with its properties in rank order under their CSS names.
 * Most styles already are, and stay as they come. */
static zx_value ranked_style_text(zx_value style, zx_value keys) {
  size_t count = (size_t)zxv_length(keys);
  int remember = count > 1 && count <= STYLE_ORDER_LIMIT;
  if (remember) {
    zx_value previous = previous_style(keys, count);
    if (!u_is_undefined(previous)) {
      return repeated_style_text(style, previous);
    }
  }
  unsigned present = 0, last = 0;
  int ordered = 1, aliases = 0;
  for (size_t i = 0; i < count; i++) {
    zx_value key = u_at(keys, i);
    if (remember && zxv_length(key) > STYLE_TOKEN_LIMIT) {
      remember = 0;
    }
    int entry = style_entry(key);
    unsigned rank = style_rank(entry);
    present |= 1u << rank;
    ordered &= rank >= last;
    aliases |= entry >= 0 && style_ranks[entry].first != NULL;
    last = rank;
  }
  if (ordered && !aliases) {
    return style_text_keys(style, keys);
  }
  /* Only aliases can write the same CSS property twice. For ordinary
   * styles keep the values in place and order just the keys. */
  zx_value out = aliases ? zxv_object() : zxv_array();
  for (unsigned rank = 0; rank < STYLE_RANKS; rank++) {
    for (size_t i = 0; (present & 1u << rank) && i < count; i++) {
      zx_value key = u_at(keys, i);
      int entry = style_entry(key);
      if (style_rank(entry) != rank) {
        continue;
      }
      if (!aliases) {
        zxv_append(out, key);
        continue;
      }
      write_style_property(out, style, key, entry);
    }
  }
  if (aliases) {
    return style_text(out);
  }
  if (remember) {
    zx_value values = zxv_array();
    zxv_set_prototype(values, zxv_null());
    zx_value entry = zxv_record("keys", keys, "order", out, "values", values, "text",
                                zxv_undefined());
    zxv_set(style_orders, zxv_number(count), entry);
    return repeated_style_text(style, entry);
  }
  return style_text_keys(style, out);
}
