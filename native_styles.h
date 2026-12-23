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
  ratio_style(style);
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
  unsigned length, rank;
  const char *first, *second; /* the CSS properties, when the names differ */
} style_ranks[] = {
    {"border", 6, STYLE_SHORTHAND, NULL, NULL},
    {"borderTop", 9, STYLE_SIDES, NULL, NULL},
    {"borderRight", 11, STYLE_SIDES, NULL, NULL},
    {"borderBottom", 12, STYLE_SIDES, NULL, NULL},
    {"borderLeft", 10, STYLE_SIDES, NULL, NULL},
    {"margin", 6, STYLE_GENERAL, NULL, NULL},
    {"padding", 7, STYLE_GENERAL, NULL, NULL},
    {"inset", 5, STYLE_GENERAL, NULL, NULL},
    {"borderWidth", 11, STYLE_GENERAL, NULL, NULL},
    {"borderColor", 11, STYLE_GENERAL, NULL, NULL},
    {"borderStyle", 11, STYLE_GENERAL, NULL, NULL},
    {"borderRadius", 12, STYLE_GENERAL, NULL, NULL},
    {"gap", 3, STYLE_GENERAL, NULL, NULL},
    {"flex", 4, STYLE_GENERAL, NULL, NULL},
    {"overflow", 8, STYLE_GENERAL, NULL, NULL},
    {"background", 10, STYLE_GENERAL, NULL, NULL},
    {"marginHorizontal", 16, STYLE_AXIS, "marginLeft", "marginRight"},
    {"marginVertical", 14, STYLE_AXIS, "marginTop", "marginBottom"},
    {"marginInline", 12, STYLE_AXIS_ALIAS, "marginLeft", "marginRight"},
    {"marginBlock", 11, STYLE_AXIS_ALIAS, "marginTop", "marginBottom"},
    {"marginBlockStart", 16, STYLE_WEAK_SIDE, "marginTop", NULL},
    {"marginBlockEnd", 14, STYLE_WEAK_SIDE, "marginBottom", NULL},
    {"marginStart", 11, STYLE_START, "marginInlineStart", NULL},
    {"marginEnd", 9, STYLE_START, "marginInlineEnd", NULL},
    {"marginInlineStart", 17, STYLE_START_ALIAS, NULL, NULL},
    {"marginInlineEnd", 15, STYLE_START_ALIAS, NULL, NULL},
    {"paddingHorizontal", 17, STYLE_AXIS, "paddingLeft", "paddingRight"},
    {"paddingVertical", 15, STYLE_AXIS, "paddingTop", "paddingBottom"},
    {"paddingInline", 13, STYLE_AXIS_ALIAS, "paddingLeft", "paddingRight"},
    {"paddingBlock", 12, STYLE_AXIS_ALIAS, "paddingTop", "paddingBottom"},
    {"paddingBlockStart", 17, STYLE_WEAK_SIDE, "paddingTop", NULL},
    {"paddingBlockEnd", 15, STYLE_WEAK_SIDE, "paddingBottom", NULL},
    {"paddingStart", 12, STYLE_START, "paddingInlineStart", NULL},
    {"paddingEnd", 10, STYLE_START, "paddingInlineEnd", NULL},
    {"paddingInlineStart", 18, STYLE_START_ALIAS, NULL, NULL},
    {"paddingInlineEnd", 16, STYLE_START_ALIAS, NULL, NULL},
    {"insetInline", 11, STYLE_AXIS, "left", "right"},
    {"insetBlock", 10, STYLE_AXIS, "top", "bottom"},
    {"insetBlockStart", 15, STYLE_WEAK_SIDE, "top", NULL},
    {"insetBlockEnd", 13, STYLE_WEAK_SIDE, "bottom", NULL},
    {"start", 5, STYLE_START, "left", NULL},
    {"end", 3, STYLE_START, "right", NULL},
    {"insetInlineStart", 16, STYLE_START_ALIAS, "left", NULL},
    {"insetInlineEnd", 14, STYLE_START_ALIAS, "right", NULL},
    {"borderStartWidth", 16, STYLE_WEAK_SIDE, "borderInlineStartWidth", NULL},
    {"borderEndWidth", 14, STYLE_WEAK_SIDE, "borderInlineEndWidth", NULL},
    {"borderStartColor", 16, STYLE_WEAK_SIDE, "borderInlineStartColor", NULL},
    {"borderEndColor", 14, STYLE_WEAK_SIDE, "borderInlineEndColor", NULL},
    {"borderBlockColor", 16, STYLE_START, "borderTopColor", "borderBottomColor"},
    {"borderBlockStartColor", 21, STYLE_START_ALIAS, "borderTopColor", NULL},
    {"borderBlockEndColor", 19, STYLE_START_ALIAS, "borderBottomColor", NULL},
    {"borderStartStartRadius", 22, STYLE_AXIS, NULL, NULL},
    {"borderTopStartRadius", 20, STYLE_WEAK_SIDE, "borderStartStartRadius", NULL},
    {"borderStartEndRadius", 20, STYLE_AXIS, NULL, NULL},
    {"borderTopEndRadius", 18, STYLE_WEAK_SIDE, "borderStartEndRadius", NULL},
    {"borderEndStartRadius", 20, STYLE_AXIS, NULL, NULL},
    {"borderBottomStartRadius", 23, STYLE_WEAK_SIDE, "borderEndStartRadius", NULL},
    {"borderEndEndRadius", 18, STYLE_AXIS, NULL, NULL},
    {"borderBottomEndRadius", 21, STYLE_WEAK_SIDE, "borderEndEndRadius", NULL}};

/* The entry for KEY, or -1 for a property that no other one overlaps. */
static int style_entry(zx_value key) {
  size_t length = u_length(key);
  unsigned first = length ? (unsigned)zxv_char_code(key, 0) : 0;
  for (size_t i = 0; i < u_count(style_ranks); i++) {
    if (style_ranks[i].length == length &&
        (unsigned char)style_ranks[i].name[0] == first &&
        u_is(key, style_ranks[i].name)) {
      return (int)i;
    }
  }
  return -1;
}

static unsigned style_rank(int entry) {
  return entry < 0 ? STYLE_PLAIN : style_ranks[entry].rank;
}

/* Whether a property of STYLE gives way to a more specific one. */
static int weak_style(zx_value style) {
  zx_value keys = zxv_keys(style);
  for (size_t i = 0; i < u_length(keys); i++) {
    if (style_rank(style_entry(u_at(keys, i))) < STYLE_PLAIN) {
      return 1;
    }
  }
  return 0;
}

/* STYLE, whose names are KEYS, with its properties in rank order under their CSS names.
 * Most styles already are, and stay as they come. */
static zx_value ranked_style(zx_value style, zx_value keys) {
  size_t count = u_length(keys);
  unsigned present = 0, last = 0;
  int ordered = 1;
  for (size_t i = 0; i < count; i++) {
    int entry = style_entry(u_at(keys, i));
    unsigned rank = style_rank(entry);
    present |= 1u << rank;
    ordered &= rank >= last && (entry < 0 || !style_ranks[entry].first);
    last = rank;
  }
  if (ordered) {
    return style;
  }
  zx_value out = zxv_object();
  for (unsigned rank = 0; rank < STYLE_RANKS; rank++) {
    for (size_t i = 0; (present & 1u << rank) && i < count; i++) {
      zx_value key = u_at(keys, i), value = zxv_get(style, key);
      int entry = style_entry(key);
      if (style_rank(entry) != rank || u_is_undefined(value) || u_is_null(value)) {
        continue;
      }
      if (entry < 0 || !style_ranks[entry].first) {
        zxv_set(out, key, value);
        continue;
      }
      u_set(out, style_ranks[entry].first, value);
      if (style_ranks[entry].second) {
        u_set(out, style_ranks[entry].second, value);
      }
    }
  }
  return out;
}
