/* The headers that a program's own StickyHeaderComponent draws. As in React Native's
 * ScrollView, each one gets the place of the scroll view as an animated value, learns
 * where the next header starts and moves itself. */

static zx_value anim_value(zx_value initial);

/* u_read() would take the component for a value to work out. */
static int sticky_custom(zx_value props) {
  return !is_nothing(u_get(props, "StickyHeaderComponent"));
}

/* What the headers of one scroll view share. REDRAW draws them again. */
static zx_value sticky_new(zx_value redraw) {
  return zxv_record("value", anim_value(zxv_number(0)), "headers", zxv_array(),
                    "redraw", redraw, "height", zxv_null());
}

/* BELOW is whether the headers stick to the lower end. */
static void sticky_update(zx_value sticky, zx_value props, zx_value below) {
  u_set(sticky, "component", u_get(props, "StickyHeaderComponent"));
  u_set(sticky, "below", below);
  u_set(sticky, "hides", u_read(props, "stickyHeaderHiddenOnScroll"));
}

static void sticky_scrolled(zx_value sticky, zx_value event) {
  zxv_call1(u_get(u_get(sticky, "value"), "setValue"),
            zxv_number(u_num(u_get(event, "currentTarget"), "scrollTop")));
}

/* React Native measures a scroll view only for headers at the lower end. */
static void sticky_resized(zx_value sticky, zx_value event) {
  zx_value height = zxv_number(u_num(u_get(event, "currentTarget"), "clientHeight"));
  if (zxv_equal(u_get(sticky, "below"), zxv_boolean(1)) &&
      !zxv_equal(height, u_get(sticky, "height"))) {
    u_set(sticky, "height", height);
    zxv_call0(u_get(sticky, "redraw"));
  }
}

/* What is known of the header at INDEX. The records stand in the order of the rows. */
static zx_value sticky_known(zx_value sticky, double index) {
  zx_value headers = u_get(sticky, "headers"), known = zxv_undefined();
  size_t at = 0, length = u_length(headers);
  while (at < length && u_num(u_at(headers, at), "index") < index) {
    at++;
  }
  if (at < length && u_num(u_at(headers, at), "index") == index) {
    return u_at(headers, at);
  }
  known = zxv_record("index", zxv_number(index), "sticky", sticky);
  zx_value next = zxv_array();
  for (size_t i = 0; i < length; i++) {
    if (i == at) {
      u_push(next, known);
    }
    u_push(next, u_at(headers, i));
  }
  if (at == length) {
    u_push(next, known);
  }
  u_set(sticky, "headers", next);
  return known;
}

/* The mounted header before or after KNOWN. */
static zx_value sticky_near(zx_value known, int after) {
  zx_value headers = u_get(u_get(known, "sticky"), "headers"), found = zxv_undefined();
  double index = u_num(known, "index");
  for (size_t i = 0; i < u_length(headers); i++) {
    zx_value other = u_at(headers, i);
    double at = u_num(other, "index");
    if (at == index || !u_is_object(u_get(other, "ref"))) {
      continue;
    }
    if (at > index) {
      return after ? other : found;
    }
    found = after ? found : other;
  }
  return found;
}

static zx_value sticky_placed(zx_value known, zx_value args) {
  zx_value layout = u_get(u_get(u_at(args, 0), "nativeEvent"), "layout"),
           y = u_get(layout, "y"), before = sticky_near(known, 0),
           cell = u_get(known, "cellPlaced");
  u_set(known, "y", y);
  zx_value tell = u_is_object(before) ? u_get(u_get(before, "ref"), "setNextHeaderY")
                                      : zxv_undefined();
  if (u_is_function(tell)) {
    zxv_call1(tell, y);
  }
  if (u_is_function(cell)) {
    zxv_call1(cell, layout);
  }
  return zxv_undefined();
}

static zx_value sticky_ref(zx_value known, zx_value args) {
  u_set(known, "ref", u_at(args, 0));
  return zxv_undefined();
}

/* CHILD in the program's header. A list measures its rows with CELL_PLACED. */
static zx_value sticky_header(zx_value sticky, double index, zx_value child,
                              zx_value cell_placed) {
  zx_value known = sticky_known(sticky, index);
  u_set(known, "cellPlaced", cell_placed);
  zx_value after = sticky_near(known, 1),
           next = u_is_object(after) ? u_get(after, "y") : zxv_undefined();
  zx_value look = zxv_record(
      "ref", zxv_bind(sticky_ref, known), "nextHeaderLayoutY", next, "onLayout",
      zxv_bind(sticky_placed, known), "scrollAnimatedValue", u_get(sticky, "value"),
      "inverted", u_get(sticky, "below"), "hiddenOnScroll", u_get(sticky, "hides"),
      "scrollViewHeight", u_get(sticky, "height"));
  zx_value element = u_element(u_get(sticky, "component"), look, zxv_list(child));
  u_set(element, "key", u_get(child, "key"));
  return element;
}
