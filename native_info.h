static zx_value device_constants(void) {
  return zxv_record(
      "Dimensions",
      zxv_record("window", window_size(), "screen", dimensions(zxv_string("screen"))),
      "isEdgeToEdge", zxv_boolean(0));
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

/* A Flow enum: its values, plus methods that a listing does not show. */
static zx_value mode_known(zx_value value) {
  return zxv_boolean(zxv_is_number(value) &&
                     (u_value_number(value) == 0 || u_value_number(value) == 1 ||
                      u_value_number(value) == 2));
}

static zx_value mode_cast(zx_value value) {
  return zxv_truth(mode_known(value)) ? value : zxv_undefined();
}

static zx_value mode_name(zx_value value) {
  if (!zxv_truth(mode_known(value))) {
    return zxv_undefined();
  }
  double mode = u_value_number(value);
  return zxv_string(mode == 0 ? "Visible" : mode == 1 ? "Prerender" : "Hidden");
}

static zx_value mode_members(void) {
  return zxv_method0(zxv_list(zxv_number(0), zxv_number(1), zxv_number(2)), "values");
}

static zx_value view_modes(void) {
  zx_value modes = zxv_record("Visible", zxv_number(0), "Prerender", zxv_number(1),
                              "Hidden", zxv_number(2));
  const char *names[] = {"isValid", "cast", "getName", "members"};
  zx_value methods[] = {zxv_callback(mode_known), zxv_callback(mode_cast),
                        zxv_callback(mode_name), zxv_callback(mode_members)};
  for (size_t i = 0; i < u_count(names); i++) {
    zxv_define_property(modes, zxv_string(names[i]), zxv_record("value", methods[i]));
  }
  return modes;
}
