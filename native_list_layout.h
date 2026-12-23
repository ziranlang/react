/* getItemLayout describes each frame independently. Resolve only the frames
 * needed for the window; opaque VirtualizedList data need not be enumerated. */
static zx_value list_frame(zx_value props, zx_value items, double index) {
  zx_value frame = zxv_call2(u_get(props, "getItemLayout"), items, zxv_number(index));
  double offset = u_num(frame, "offset"), length = u_num(frame, "length");
  if (!u_is_object(frame) || !zxv_is_number(u_get(frame, "offset")) ||
      !zxv_is_number(u_get(frame, "length")) || !u_is_finite(offset) ||
      !u_is_finite(length) || !u_is_finite(offset + length) || offset < 0 ||
      length < 0) {
    zxv_throw(zxv_error(zxv_string("Invalid getItemLayout frame")));
  }
  return frame;
}
