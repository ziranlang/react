typedef struct Frame {
  double offset, length;
} Frame;

/* getItemLayout describes each frame independently. Resolve only the frames
 * needed for the window; opaque VirtualizedList data need not be enumerated. */
static Frame list_frame(zx_value props, zx_value items, double index) {
  zx_value frame = zxv_call2(u_get(props, "getItemLayout"), items, zxv_number(index));
  /* Use the exact values we checked. Layout properties can be getters. */
  zx_value start = u_get(frame, "offset"), size = u_get(frame, "length");
  if (u_is_object(frame) && zxv_is_number(start) && zxv_is_number(size)) {
    double offset = zxv_as_number(start), length = zxv_as_number(size);
    if (offset >= 0 && length >= 0 && u_is_finite(offset + length)) {
      return (Frame){offset, length};
    }
  }
  zxv_throw(zxv_error(zxv_string("Invalid getItemLayout frame")));
  return (Frame){0, 0};
}
