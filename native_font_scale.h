/* The size of texts that the reader chose in the system. */
static double font_scale(void);

/* Android's setting for the size of texts. What a text says about it counts for the
 * texts in it, too. */
static void scale_text(zx_value out, zx_value style, zx_value props) {
  static const char *const sizes[] = {"fontSize", "lineHeight", "letterSpacing"};
  double scale = font_scale();
  if (scale == 1 || !(scale > 0)) {
    return;
  }
  zx_value allowed = u_read(props, "allowFontScaling"),
           most = u_read(props, "maxFontSizeMultiplier");
  u_number(style, "--rn-system", scale);
  if (zxv_equal(allowed, zxv_boolean(0))) {
    u_number(style, "--rn-font", 1);
  } else if (zxv_is_number(most)) {
    double limit = u_value_number(most);
    u_number(style, "--rn-font", limit >= 1 ? fmin(scale, limit) : scale);
  } else if (zxv_equal(allowed, zxv_boolean(1))) {
    u_number(style, "--rn-font", scale);
  }
  if (u_is_undefined(u_get(style, "fontSize"))) {
    add_class(out, "rn-scaled");
  }
  for (size_t i = 0; i < u_count(sizes); i++) {
    zx_value size = u_get(style, sizes[i]);
    if (zxv_is_number(size)) {
      zx_value text = zxv_concat(zxv_string("calc("), zxv_to_string(size));
      u_set(style, sizes[i], u_suffix(text, "px * var(--rn-font, var(--rn-system)))"));
    }
  }
}
