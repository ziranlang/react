/* useId on a server names a component by its position, so hydration computes the
 * same text without exchanging it. The position is a bit path: each fork adds
 * the child index above its parents, and full words move to base 32 text. */
static unsigned tree_path = 1;
static zx_value tree_overflow;

static zx_value base32(unsigned value) {
  zx_value text = zxv_string("");
  do {
    unsigned digit = value & 31;
    text = zxv_concat(zxv_char(digit < 10 ? '0' + digit : 'a' + digit - 10), text);
    value >>= 5;
  } while (value);
  return text;
}

static unsigned bit_length(unsigned value) {
  unsigned bits = 0;
  while (value) {
    bits++;
    value >>= 1;
  }
  return bits;
}

static void tree_reset(void) {
  tree_path = 1;
  tree_overflow = zxv_string("");
}

static void tree_fork(unsigned total, unsigned index) {
  unsigned depth = bit_length(tree_path) - 1, width = bit_length(total);
  unsigned path = tree_path & ~(1u << depth);
  if (width + depth > 30) {
    unsigned full = depth - depth % 5;
    tree_overflow = zxv_concat(base32(path & ((1u << full) - 1)), tree_overflow);
    path >>= full;
    depth -= full;
  }
  tree_path = 1u << (width + depth) | (index + 1) << depth | path;
}

static zx_value tree_name(zx_value root, unsigned local) {
  zx_value prefix = u_get(root, "identifierPrefix"), name = zxv_string("_");
  if (zxv_is_string(prefix)) {
    name = zxv_concat(name, prefix);
  }
  name = zxv_concat(u_suffix(name, "R_"),
                    base32(tree_path & ~(1u << (bit_length(tree_path) - 1))));
  name = zxv_concat(name, tree_overflow);
  if (local) {
    name = zxv_concat(u_suffix(name, "H"), base32(local));
  }
  return u_suffix(name, "_");
}
