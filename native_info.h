static zx_value device_constants(void) {
  return zxv_record("Dimensions", zxv_record("window", window_size(), "screen",
                                             dimensions(zxv_string("screen"))));
}

/* The version describes the targeted React Native API, independent from the
 * device OS version returned by Platform.Version. */
static zx_value version_string(zx_value version, zx_value args) {
  (void)args;
  zx_value text = zxv_to_string(u_get(version, "major"));
  text = zxv_concat(u_suffix(text, "."), zxv_to_string(u_get(version, "minor")));
  return zxv_concat(u_suffix(text, "."), zxv_to_string(u_get(version, "patch")));
}

static zx_value rn_version(void) {
  zx_value version = zxv_record("major", zxv_number(0), "minor", zxv_number(88),
                                "patch", zxv_number(1), "prerelease", zxv_null());
  u_set(version, "getVersionString", zxv_bind(version_string, version));
  return version;
}

static zx_value spaced(zx_value mark) {
  return zxv_concat(zxv_char(160), zxv_concat(mark, zxv_char(160)));
}

static zx_value utf_sequences(void) {
  zx_value bullet = zxv_char(0x2022), dot = zxv_char(0xb7), em = zxv_char(0x2014),
           en = zxv_char(0x2013);
  return zxv_record(
      "BOM", zxv_char(0xfeff), "BULLET", bullet, "BULLET_SP", spaced(bullet), "MIDDOT",
      dot, "MIDDOT_SP", spaced(dot), "MIDDOT_KATAKANA", zxv_char(0x30fb), "MDASH", em,
      "MDASH_SP", spaced(em), "NDASH", en, "NDASH_SP", spaced(en), "NEWLINE",
      zxv_char(10), "NBSP", zxv_char(160), "PIZZA", zxv_string("🍕"), "TRIANGLE_LEFT",
      zxv_char(0x25c0), "TRIANGLE_RIGHT", zxv_char(0x25b6));
}
