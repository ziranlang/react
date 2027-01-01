/* The size of texts that the reader chose in the system. */
static double font_scale(void);
/* The pixels of an Android display in a unit, or 0 elsewhere. */
static double pixel_density(void);

/* Android writes in whole pixels and rounds the size of a text up. */
static double whole_pixels(double size) {
  const double density = pixel_density();
  return density > 0 ? ceil(size * density - .001) / density : size;
}

/* Text without a size of its own. PART is how much larger the reader wants it. */
static void usual_size(zx_value out, zx_value style, double part) {
  enum { USUAL = 14 };

  const double size = whole_pixels(USUAL * part);
  if (size != USUAL && u_is_undefined(u_get(style, "fontSize"))) {
    u_set(style, "--rn-usual", u_suffix(zxv_to_string(zxv_number(size)), "px"));
    add_class(out, "rn-usual");
  }
}

/* Android's setting for the size of texts. What a text says about it counts for the
 * texts in it, too. */
static void scale_text(zx_value out, zx_value style, zx_value props) {
  static const char *const sizes[] = {"fontSize", "lineHeight", "letterSpacing"};
  double scale = font_scale();
  if (scale == 1 || !(scale > 0)) {
    zx_value size = u_get(style, "fontSize");
    if (zxv_is_number(size)) {
      u_number(style, "fontSize", whole_pixels(u_value_number(size)));
    }
    usual_size(out, style, 1);
    return;
  }
  zx_value allowed = u_read(props, "allowFontScaling"),
           most = u_read(props, "maxFontSizeMultiplier");
  double own = scale;
  if (zxv_equal(allowed, zxv_boolean(0))) {
    own = 1;
  } else if (zxv_is_number(most) && u_value_number(most) >= 1) {
    own = fmin(scale, u_value_number(most));
  }
  u_number(style, "--rn-system", scale);
  if (own != scale || zxv_is_number(most) || zxv_equal(allowed, zxv_boolean(1))) {
    u_number(style, "--rn-font", own);
  }
  usual_size(out, style, own);
  const double density = pixel_density();
  for (size_t i = 0; i < u_count(sizes); i++) {
    zx_value size = u_get(style, sizes[i]);
    if (zxv_is_number(size)) {
      zx_value text = zxv_concat(zxv_string("calc("), zxv_to_string(size));
      text = u_suffix(text, "px * var(--rn-font, var(--rn-system)))");
      if (!i && density > 0) {
        text = zxv_concat(zxv_string("round(up, "), u_suffix(text, ", "));
        text = zxv_concat(text, zxv_to_string(zxv_number(1 / density)));
        text = u_suffix(text, "px)");
      }
      u_set(style, sizes[i], text);
    }
  }
}
