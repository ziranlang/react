/* Where the view renderer stands inside the active component: a path of child
 * positions. Empty children and host elements count, so a sibling that comes or
 * goes does not move the state of the others. Positions stay plain integers from
 * `first` up to `depth`, after the text in `base`, and become text only when a
 * component mounts. */
#define PLACE_DEPTH 1024
static int place_path[PLACE_DEPTH];
static int place_first, place_depth;
static zx_value place_base;

/* Paths repeat small slot numbers and key lengths across many different rows.
 * Keep only the punctuation and number, never the key or the parent path. */
#define PLACE_PART_LIMIT 64
static zx_value place_parts;

static zx_value place_part(double number, int keyed) {
  /* Even slots hold positions (3.), odd slots hold key markers ($3:). */
  double slot = 2 * number + keyed;
  int small = number >= 0 && number < PLACE_PART_LIMIT;
  if (small) {
    if (zxv_value_type(place_parts) != ZXV_ARRAY) {
      place_parts = zxv_array();
      zxv_set_prototype(place_parts, zxv_null());
    }
    zx_value known = u_at(place_parts, slot);
    if (!u_is_undefined(known)) {
      return known;
    }
  }
  zx_value part = keyed ? u_number_suffix(zxv_string("$"), number, ":")
                        : u_number_suffix(zxv_string(""), number, ".");
  if (small) {
    zxv_set(place_parts, zxv_number(slot), part);
  }
  return part;
}

static zx_value place_text(int end) {
  zx_value text = place_base;
  for (int i = place_first; i < end; i++) {
    text = zxv_concat(text, place_part(place_path[i], 0));
  }
  return text;
}

static void enter_place(zx_value base) {
  place_base = base;
  place_first = place_depth;
}

static int no_key(zx_value key) {
  return u_is_undefined(key) || u_is_null(key);
}

/* A key replaces the position within its sibling group. Its length keeps any text
 * in it from reading as part of a longer path. */
static zx_value named_place(zx_value key) {
  if (no_key(key)) {
    return place_text(place_depth);
  }
  key = zxv_to_string(key);
  int end = place_depth > place_first ? place_depth - 1 : place_depth;
  zx_value prefix = place_part(zxv_length(key), 1);
  /* Direct keyed children of a component have no parent path. */
  if (end > place_first || zxv_length(place_base)) {
    prefix = zxv_concat(place_text(end), prefix);
  }
  return zxv_concat(prefix, key);
}

/* The list, and the place in it, that the view renderer is filling. */
static zx_value list_filled;
static size_t list_place;

static zx_value snapshot_list(zx_value children) {
  zx_value result = zxv_array(), outer = place_base;
  int outer_first = place_first, outer_depth = place_depth, slot = place_depth;
  if (slot == PLACE_DEPTH) {
    /* A full path moves into the text, and its last slot serves this group. */
    place_base = place_text(slot);
    place_first = --slot;
  }
  zx_value base = place_base;
  int first = place_first;
  place_depth = slot + 1;
  for (size_t i = 0; i < (size_t)zxv_length(children); i++) {
    place_path[slot] = (int)i;
    list_filled = result;
    list_place = i;
    zxv_append(result, snapshot_children(u_at(children, i)));
    place_base = base;
    place_first = first;
  }
  place_base = outer;
  place_first = outer_first;
  place_depth = outer_depth;
  return result;
}
