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

static double list_extent(zx_value props, zx_value items, double count) {
  if (count < 1) {
    return 0;
  }
  zx_value frame = list_frame(props, items, count - 1);
  return u_num(frame, "offset") + u_num(frame, "length");
}

/* For a first index, skip frames ending at the boundary. For an exclusive
 * last index, skip frames starting before the boundary. */
static double list_boundary(zx_value props, zx_value items, double count,
                            double position, int first) {
  double low = 0, high = count;
  while (low < high) {
    double middle = floor((low + high) / 2);
    zx_value frame = list_frame(props, items, middle);
    double point = u_num(frame, "offset");
    int skip;
    if (first) {
      point += u_num(frame, "length");
      skip = point <= position;
    } else {
      skip = point < position;
    }
    if (skip) {
      low = middle + 1;
    } else {
      high = middle;
    }
  }
  return low;
}
