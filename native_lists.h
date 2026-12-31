/* A list draws the rows of its window as components of their own. When the window
 * moves, the rows that stay are not built again. */
static zx_value list_ref_hook, list_imperative, scroll_place, list_cell, system_effect,
    outer_list, list_context, react_updates, react_paint, scroll_glide;
static unsigned list_id;

static zx_value provided(zx_value context, zx_value value, zx_value children);

/* React Native accepts either a component type or an element for list chrome. */
static zx_value chrome(zx_value component, zx_value props) {
  if (!zxv_truth(component)) {
    return zxv_null();
  }
  int element = u_is_object(component) && !u_is_undefined(u_get(component, "tag"));
  return element ? component : u_element(component, props, zxv_array());
}

/* Commands move in a visible motion unless their options say otherwise. */
static int animated_command(zx_value options) {
  return !u_is_object(options) ||
         !zxv_equal(u_get(options, "animated"), zxv_boolean(0));
}

/* Moves the contents of the scroll view ID along one axis. */
static void scroll_view_to(zx_value id, int sideways, double offset, int animated) {
  zx_value place = zxv_number(round(fmin(fmax(offset, 0), 2147483647)));
  zxv_call3(animated ? scroll_glide : scroll_place, id, sideways ? place : zxv_null(),
            sideways ? zxv_null() : place);
}

static void list_scroll(zx_value state, double offset, zx_value options) {
  if (u_is_object(u_get(state, "outer"))) {
    zxv_print(zxv_string(
        "No scrollTo method provided. This may be because you have two nested "
        "VirtualizedLists with the same orientation, or because you are using a "
        "custom component that does not implement scrollTo."));
    return;
  }
  scroll_view_to(u_get(state, "id"), zxv_truth(u_get(state, "horizontal")), offset,
                 animated_command(options));
}

static zx_value list_to_offset(zx_value state, zx_value args) {
  list_scroll(state, u_num(u_at(args, 0), "offset"), u_at(args, 0));
  return zxv_undefined();
}

static zx_value list_to_index(zx_value state, zx_value args) {
  zx_value options = u_at(args, 0), props = u_get(state, "props");
  double index = u_num(options, "index"), count = u_num(state, "count"),
         row = floor(index);
  require(index >= 0, "scrollToIndex out of range: the minimum is 0");
  require(count >= 1, "scrollToIndex out of range: the list has no items");
  require(index < count, "scrollToIndex out of range: the list has fewer items");
  if (!zxv_truth(u_get(state, "layout")) && index > u_num(state, "highest")) {
    zx_value failure = u_get(props, "onScrollToIndexFailed");
    require(u_is_function(failure),
            "scrollToIndex should be used in conjunction with getItemLayout or "
            "onScrollToIndexFailed, otherwise there is no way to know the location of "
            "offscreen indices or handle failures.");
    return zxv_call1(failure,
                     zxv_record("averageItemLength", zxv_number(average_length(state)),
                                "highestMeasuredFrameIndex", u_get(state, "highest"),
                                "index", zxv_number(index)));
  }
  Frame frame = cell_guess(state, row);
  double offset = frame.offset + (index - row) * frame.length -
                  list_option(options, "viewPosition", 0) *
                      (u_num(state, "viewport") - frame.length);
  list_scroll(state, fmax(0, offset) - list_option(options, "viewOffset", 0), options);
  return zxv_undefined();
}

static zx_value list_to_end(zx_value state, zx_value args) {
  double last = u_num(state, "count") - 1;
  if (last >= 0) {
    Frame frame = cell_guess(state, last);
    list_scroll(state,
                fmax(0, frame.offset + frame.length + u_num(state, "footer") -
                            u_num(state, "viewport")),
                u_at(args, 0));
  }
  return zxv_undefined();
}

static zx_value list_to_item(zx_value state, zx_value args) {
  zx_value options = zxv_object(), item = u_get(u_at(args, 0), "item");
  merge(options, u_at(args, 0));
  for (double i = 0; i < u_num(state, "count"); i++) {
    if (zxv_equal(list_item(state, i), item)) {
      u_number(options, "index", i);
      return list_to_index(state, zxv_list(options));
    }
  }
  return zxv_undefined();
}

/* A section occupies its header, its items and its footer. An item stops below the
 * header that sticks. */
static zx_value list_to_location(zx_value state, zx_value args) {
  zx_value options = zxv_object();
  merge(options, u_at(args, 0));
  double item = u_num(options, "itemIndex"),
         header = u_at_number(u_get(state, "offsets"), u_num(options, "sectionIndex"));
  u_number(options, "index", item + header);
  if (item > 0 && zxv_truth(u_get(u_get(state, "props"), "stickySections"))) {
    u_number(options, "viewOffset",
             list_option(options, "viewOffset", 0) + cell_guess(state, header).length);
  }
  return list_to_index(state, zxv_list(options));
}

static zx_value list_touched(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "touched", zxv_boolean(1));
  update_viewable(state);
  return zxv_undefined();
}

static void list_views(zx_value handle, zx_value state);
static void list_host_gone(zx_value state);

/* Properties that a program sets on the view itself stay over those of the list. */
static zx_value list_restyled(zx_value state, zx_value args) {
  u_set(state, "native", u_at(args, 0));
  draw_list(state);
  return zxv_undefined();
}

static zx_value list_handle(zx_value state, zx_value args) {
  (void)args;
  zx_value touched = zxv_bind(list_touched, state), handle;
  if (zxv_is_array(u_get(state, "offsets"))) {
    handle = zxv_record("scrollToLocation", zxv_bind(list_to_location, state),
                        "recordInteraction", touched);
  } else {
    handle = zxv_record("scrollToIndex", zxv_bind(list_to_index, state),
                        "scrollToOffset", zxv_bind(list_to_offset, state),
                        "scrollToEnd", zxv_bind(list_to_end, state), "scrollToItem",
                        zxv_bind(list_to_item, state), "recordInteraction", touched);
  }
  list_views(handle, state);
  return handle;
}

static void first_scroll(zx_value state) {
  double index = list_option(u_get(state, "props"), "initialScrollIndex", 0);
  if (index > 0 && !zxv_truth(u_get(state, "placed")) && u_num(state, "size") > 0 &&
      u_num(state, "viewport") > 0) {
    u_set(state, "placed", zxv_boolean(1));
    if (index < u_num(state, "count")) {
      list_to_index(state, zxv_list(zxv_record("index", zxv_number(index), "animated",
                                               zxv_boolean(0))));
    } else {
      list_to_end(state, zxv_list(zxv_record("animated", zxv_boolean(0))));
    }
  }
}

/* The host's measurements of the scroll view, after a layout or a scroll. */
static void read_scroll(zx_value state, zx_value node) {
  int across = zxv_truth(u_get(state, "horizontal"));
  double offset = u_num(node, across ? "scrollLeft" : "scrollTop"), now = zxv_now(),
         before = u_num(state, "time"), moved = offset - u_num(state, "offset");
  u_number(state, "offset", offset);
  u_number(state, "viewport", u_num(node, across ? "clientWidth" : "clientHeight"));
  u_number(state, "size", u_num(node, across ? "scrollWidth" : "scrollHeight"));
  u_number(state, "velocity", moved / (before ? fmax(1, now - before) : 1));
  u_number(state, "time", now);
}

/* A list inside a list of the same direction doesn't scroll itself. Its window follows
 * from where it starts in the outer one. */
static void follow_outer(zx_value state) {
  zx_value outer = u_get(state, "outer");
  u_number(state, "offset", u_num(outer, "offset") - u_num(state, "start"));
  u_number(state, "viewport", u_num(outer, "viewport"));
  u_number(state, "velocity", u_num(outer, "velocity"));
  u_set(state, "touched", u_get(outer, "touched"));
}

static void tell_inner(zx_value state) {
  zx_value inner = u_get(state, "inner");
  for (size_t i = 0; i < u_length(inner); i++) {
    zx_value list = u_at(inner, i);
    follow_outer(list);
    update_viewable(list);
    edge_reached(list);
    schedule_cells(list);
    tell_inner(list);
  }
}

static zx_value inner_placed(zx_value state, zx_value args) {
  zx_value outer = u_get(state, "outer"), top = outer,
           updates = zxv_call0(react_updates);
  int across = zxv_truth(u_get(state, "horizontal"));
  while (u_is_object(u_get(top, "outer"))) {
    top = u_get(top, "outer");
  }
  zx_value box = zxv_bounds(u_get(state, "id")), view = zxv_bounds(u_get(top, "id")),
           place = u_at(args, 0);
  if (!u_is_object(box) || !u_is_object(view)) {
    return zxv_boolean(0);
  }
  const char *axis = across ? "x" : "y";
  double start = u_num(box, axis) - u_num(view, axis) +
                 u_num(view, across ? "scrollX" : "scrollY"),
         size = u_num(place, across ? "width" : "height");
  for (zx_value list = outer; !zxv_equal(list, top); list = u_get(list, "outer")) {
    start -= u_num(list, "start");
  }
  if (start == u_num(state, "start") && size == u_num(state, "size") &&
      u_num(outer, "viewport") == u_num(state, "viewport")) {
    return zxv_boolean(0);
  }
  u_number(state, "start", start);
  u_number(state, "size", size);
  follow_outer(state);
  schedule_cells(state);
  edge_reached(state);
  tell_inner(state);
  return zxv_boolean(!zxv_equal(updates, zxv_call0(react_updates)));
}

static zx_value list_resized(zx_value state, zx_value args) {
  double offset = u_num(state, "offset");
  zx_value updates = zxv_call0(react_updates);
  read_scroll(state, u_get(u_at(args, 0), "currentTarget"));
  u_number(state, "offset", offset);
  u_number(state, "velocity", 0);
  if (u_is_object(u_get(state, "sticky"))) {
    sticky_resized(u_get(state, "sticky"), u_at(args, 0));
  }
  first_scroll(state);
  schedule_cells(state);
  edge_reached(state);
  tell_inner(state);
  return zxv_boolean(!zxv_equal(updates, zxv_call0(react_updates)));
}

static zx_value list_scrolled(zx_value state, zx_value args) {
  zx_value node = u_get(u_at(args, 0), "currentTarget"),
           handler = u_get(u_get(state, "props"), "onScroll"),
           updates = zxv_call0(react_updates);
  if (u_is_function(handler)) {
    scroll_reported(handler, u_at(args, 0));
  }
  if (u_is_object(u_get(state, "sticky"))) {
    sticky_scrolled(u_get(state, "sticky"), u_at(args, 0));
  }
  read_scroll(state, node);
  u_set(state, "moving", zxv_boolean(0));
  u_set(state, "touched", zxv_boolean(1));
  update_viewable(state);
  edge_reached(state);
  schedule_cells(state);
  tell_inner(state);
  return zxv_boolean(!zxv_equal(updates, zxv_call0(react_updates)));
}

static zx_value content_placed(zx_value state, zx_value args) {
  zx_value place = u_at(args, 0),
           changed = u_get(u_get(state, "props"), "onContentSizeChange"),
           updates = zxv_call0(react_updates);
  double width = u_num(place, "width"), height = u_num(place, "height"),
         size = zxv_truth(u_get(state, "horizontal")) ? width : height;
  if (width == u_num(state, "width") && height == u_num(state, "height")) {
    return zxv_boolean(0);
  }
  u_number(state, "width", width);
  u_number(state, "height", height);
  u_number(state, "size", size);
  first_scroll(state);
  if (u_is_function(changed)) {
    zxv_call2(changed, zxv_number(width), zxv_number(height));
  }
  schedule_cells(state);
  edge_reached(state);
  return zxv_boolean(!zxv_equal(updates, zxv_call0(react_updates)));
}

static zx_value footer_placed(zx_value state, zx_value args) {
  int across = zxv_truth(u_get(state, "horizontal"));
  u_number(state, "footer", u_num(u_at(args, 0), across ? "width" : "height"));
  return zxv_boolean(0);
}

/* React Native's componentDidUpdate: the next batch follows until the window is full.
 * The host also draws the page after events that have nothing to do with the list. */
static zx_value list_drawn(zx_value state, zx_value args) {
  (void)args;
  zx_value props = u_get(state, "props"), before = u_get(state, "drawn");
  int other = !u_is_object(before) ||
              !zxv_equal(u_get(before, "data"), u_get(props, "data")) ||
              !zxv_equal(u_get(before, "extraData"), u_get(props, "extraData"));
  zx_value watchers = u_get(state, "watchers");
  for (size_t i = 0; other && i < u_length(watchers); i++) {
    u_set(u_at(watchers, i), "rows", zxv_array());
  }
  u_set(state, "drawn", props);
  update_viewable(state);
  schedule_cells(state);
  u_set(state, "urgent", zxv_boolean(0));
  if (zxv_truth(u_get(state, "layout"))) {
    edge_reached(state);
  }
  if (u_is_object(u_get(state, "outer")) && !has_more(state)) {
    schedule_cells(u_get(state, "outer"));
  }
  return zxv_undefined();
}

static zx_value list_gone(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "gone", zxv_boolean(1));
  cancel_cell_timer(state);
  list_host_gone(state);
  zx_value outer = u_get(state, "outer");
  if (u_is_object(outer)) {
    zx_value inner = u_get(outer, "inner"), left = zxv_array();
    for (size_t i = 0; i < u_length(inner); i++) {
      if (!zxv_equal(u_at(inner, i), state)) {
        u_push(left, u_at(inner, i));
      }
    }
    u_set(outer, "inner", left);
  }
  return zxv_undefined();
}

static zx_value list_mounted(zx_value state, zx_value args) {
  (void)args;
  u_set(state, "gone", zxv_boolean(0));
  if (u_is_object(u_get(state, "outer"))) {
    u_push(u_get(u_get(state, "outer"), "inner"), state);
  }
  return zxv_bind(list_gone, state);
}

static zx_value list_restick(zx_value state, zx_value args) {
  (void)args;
  draw_list(state);
  return zxv_undefined();
}

static zx_value list_state(zx_value props, zx_value items, zx_value getter,
                           double count) {
  zx_value ref = zxv_call1(list_ref_hook, zxv_null()), state = u_get(ref, "current"),
           tick = zxv_call1(state_hook, zxv_number(0)), id = view_id(props);
  int fresh = u_is_null(state);
  if (fresh) {
    state = zxv_record(
        "name",
        zxv_concat(zxv_string("rn-list-"), zxv_to_string(zxv_number(++list_id))),
        "cells", zxv_object(), "setters", zxv_object(), "inner", zxv_array());
    u_set(ref, "current", state);
    u_set(state, "watchers", list_watchers(state, props));
  }
  if (!zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  u_set(state, "id", zxv_is_string(id) ? id : u_get(state, "name"));
  /* React Native's FlatList draws its rows again whenever its owner draws it. */
  if (!zxv_equal(u_get(state, "props"), props)) {
    u_number(state, "pass", u_num(state, "pass") + 1);
    u_set(state, "rowRegions", zxv_undefined());
  }
  int across = zxv_truth(u_read(props, "horizontal"));
  if (!fresh && across != zxv_truth(u_get(state, "horizontal"))) {
    u_set(state, "cells", zxv_object());
    u_number(state, "total", 0);
    u_number(state, "measured", 0);
    u_number(state, "highest", 0);
  }
  u_set(state, "props", props);
  zx_value sticky = u_get(state, "sticky");
  if (sticky_custom(props)) {
    zx_value below = u_read(props, "invertStickyHeaders");
    if (!u_is_object(sticky)) {
      sticky = sticky_new(zxv_bind(list_restick, state));
      u_set(state, "sticky", sticky);
    }
    sticky_update(sticky, props,
                  u_is_undefined(below) ? u_get(props, "inverted") : below);
  } else if (u_is_object(sticky)) {
    zxv_delete_property(state, zxv_string("sticky"));
  }
  u_set(state, "items", items);
  u_set(state, "getter", getter);
  u_set(state, "offsets", u_get(props, "sectionOffsets"));
  u_set(state, "layout",
        zxv_boolean(u_is_function(u_get(props, "getItemLayout")) && count > 0));
  u_set(state, "horizontal", zxv_boolean(across));
  u_set(state, "dispatch", u_at(tick, 1));
  double previous_count = u_num(state, "count");
  u_number(state, "count", count);
  if (fresh || previous_count != count) {
    double shift = list_shift(state, previous_count);
    Cells cells = fresh ? initial_cells(state) : current_cells(state);
    if (shift != 0) {
      cells.first += shift;
      cells.last += shift;
      u_set(state, "moving", zxv_boolean(1));
    }
    if (!fresh) {
      cells = constrained(state, cells);
    }
    if (!fresh && count > previous_count && !shift && u_num(state, "velocity") != 0) {
      /* A scroll asked React Native's list for its next rows, and setState finds them
       * while it draws, with the new items. */
      u_number(state, "first", cells.first);
      u_number(state, "last", cells.last);
      cells = next_cells(state);
    }
    u_number(state, "first", cells.first);
    u_number(state, "last", cells.last);
  }
  if (fresh) {
    zx_value outer = zxv_call1(outer_list, list_context);
    int nested = u_is_object(outer) && across == zxv_truth(u_get(outer, "horizontal"));
    u_set(state, "outer", nested ? outer : zxv_undefined());
    u_set(state, "moving",
          zxv_boolean(!nested && list_option(props, "initialScrollIndex", 0) > 0));
  }
  zxv_call3(list_imperative, u_get(props, "ref"), zxv_bind(list_handle, state),
            zxv_list(state));
  zxv_call2(system_effect, zxv_bind(list_mounted, state), zxv_array());
  zxv_call2(system_effect, zxv_bind(list_drawn, state), zxv_undefined());
  return state;
}

static void separator_props(zx_value state, zx_value key, zx_value props) {
  zx_value set =
      zxv_is_string(key) ? zxv_get(u_get(state, "setters"), key) : zxv_undefined();
  if (u_is_function(set)) {
    zxv_call1(set, props);
  }
}

static zx_value highlight_neighbors(zx_value row, int lit) {
  zx_value props = zxv_record("highlighted", zxv_boolean(lit)),
           state = u_get(row, "list");
  separator_props(state, u_get(row, "cellKey"), props);
  separator_props(state, u_get(row, "previousKey"), props);
  return zxv_undefined();
}

static zx_value highlight(zx_value row, zx_value args) {
  (void)args;
  return highlight_neighbors(row, 1);
}

static zx_value unhighlight(zx_value row, zx_value args) {
  (void)args;
  return highlight_neighbors(row, 0);
}

static zx_value separator_update(zx_value props, zx_value args) {
  int before = u_is(u_at(args, 0), "leading");
  separator_props(u_get(props, "list"),
                  u_get(props, before ? "previousKey" : "cellKey"), u_at(args, 1));
  return zxv_undefined();
}

static zx_value separators(zx_value props) {
  return zxv_record("highlight", zxv_bind(highlight, props), "unhighlight",
                    zxv_bind(unhighlight, props), "updateProps",
                    zxv_bind(separator_update, props));
}

static zx_value separator_merge(zx_value more, zx_value args) {
  zx_value next = zxv_object();
  merge(next, u_at(args, 0));
  merge(next, more);
  return next;
}

static zx_value separator_set(zx_value set, zx_value args) {
  return zxv_call1(set, zxv_bind(separator_merge, u_at(args, 0)));
}

static zx_value cell_gone(zx_value props, zx_value args) {
  (void)args;
  zxv_delete_property(u_get(u_get(props, "list"), "setters"), u_get(props, "cellKey"));
  return zxv_undefined();
}

static zx_value cell_mounted(zx_value cell, zx_value args) {
  (void)args;
  zx_value props = u_get(cell, "props");
  zxv_set(u_get(u_get(props, "list"), "setters"), u_get(props, "cellKey"),
          zxv_bind(separator_set, u_get(cell, "set")));
  return zxv_bind(cell_gone, props);
}

/* The row that holds the focus stays, with a viewport of rows on both sides. */
static zx_value cell_focused(zx_value props, zx_value args) {
  (void)args;
  zx_value state = u_get(props, "list");
  Cells before[MAX_REGIONS], after[MAX_REGIONS];
  int amount = list_regions(state, before);
  u_set(state, "focusKey", u_get(props, "cellKey"));
  u_set(state, "focusIndex", u_get(props, "index"));
  if (list_regions(state, after) == amount &&
      !memcmp(before, after, (size_t)amount * sizeof *after)) {
    return zxv_boolean(0);
  }
  draw_list(state);
  return zxv_boolean(1);
}

/* A mirrored list, whose parts are mirrored back, starts at the other end. */
static zx_value mirror(zx_value state) {
  if (!zxv_truth(u_get(u_get(state, "props"), "inverted"))) {
    return zxv_undefined();
  }
  int across = zxv_truth(u_get(state, "horizontal"));
  zx_value turn = zxv_object();
  u_number(turn, across ? "scaleX" : "scaleY", -1);
  return zxv_record("transform", zxv_list(turn));
}

static zx_value stuck_mode(zx_value state, int sticks) {
  if (!sticks) {
    return zxv_undefined();
  }
  zx_value props = u_get(state, "props"), below = u_read(props, "invertStickyHeaders");
  if (u_is_undefined(below)) {
    below = u_get(props, "inverted");
  }
  int hides = zxv_truth(u_read(props, "stickyHeaderHiddenOnScroll"));
  return zxv_number((zxv_truth(below) ? 2 : 1) + (hides ? 4 : 0));
}

static zx_value cell_contents(zx_value props) {
  zx_value item = u_get(props, "item"), between = u_get(props, "separator"),
           component = u_get(props, "component"), render = u_get(props, "render");
  zx_value info = zxv_record("item", item, "index", u_get(props, "index"), "separators",
                             separators(props));
  zx_value element = zxv_truth(component)    ? u_element(component, info, zxv_array())
                     : u_is_function(render) ? zxv_call1(render, info)
                                             : zxv_null();
  zx_value parts = zxv_list(element);
  if (zxv_truth(between)) {
    zx_value hook = zxv_call1(state_hook, zxv_record("highlighted", zxv_boolean(0))),
             look = zxv_object();
    zxv_call2(system_effect,
              zxv_bind(cell_mounted, zxv_record("props", props, "set", u_at(hook, 1))),
              zxv_list(u_get(props, "cellKey")));
    merge(look, u_at(hook, 0));
    u_set(look, "leadingItem", item);
    zxv_append(parts, chrome(between, look));
  }
  return parts;
}

static zx_value cell_style(zx_value state) {
  int across = zxv_truth(u_get(state, "horizontal"));
  zx_value style = mirror(state);
  if (u_is_object(style)) {
    u_set(style, "flexDirection",
          zxv_string(across ? "row-reverse" : "column-reverse"));
  } else if (across) {
    style = zxv_record("flexDirection", zxv_string("row"));
  }
  return style;
}

static zx_value render_cell(zx_value props) {
  zx_value state = u_get(props, "list"), own = u_get(props, "renderer"),
           parts = cell_contents(props), style = cell_style(state),
           stuck = u_get(props, "stuck"), focus = zxv_bind(cell_focused, props);
  int headed = zxv_is_number(stuck) && u_is_object(u_get(state, "sticky"));
  if (headed) {
    /* The program's own header sticks and tells its place. */
    stuck = zxv_undefined();
  }
  zx_value placed = headed || zxv_truth(u_get(state, "layout"))
                        ? zxv_undefined()
                        : zxv_bind(cell_placed, props);
  /* Ordinary rows have only list-owned handlers. Attach them directly, without
   * constructing a View's props and scanning them for app listeners. */
  if (!zxv_truth(own) && u_is_undefined(style) && !zxv_is_number(stuck)) {
    zx_value attrs = zxv_record("onKeyDown", back_callback, "onFocusCapture", focus,
                                "className", zxv_string(box_names[BOX_VIEW]));
    if (!u_is_undefined(placed)) {
      u_set(attrs, "onLayout", placed);
    }
    return native_box("div", attrs, parts);
  }
  zx_value wrapper = zxv_object();
  if (!u_is_undefined(style)) {
    u_set(wrapper, "style", style);
  }
  u_set(wrapper, "children", parts);
  u_set(wrapper, "focusHandler", focus);
  if (!zxv_truth(own)) {
    u_set(wrapper, "stuck", stuck);
    u_set(wrapper, "placeHandler", placed);
    return view(wrapper);
  }
  u_set(wrapper, "cellKey", u_get(props, "cellKey"));
  u_set(wrapper, "index", u_get(props, "index"));
  u_set(wrapper, "item", u_get(props, "item"));
  u_set(wrapper, "placeHandler", placed);
  zx_value element = u_element(own, wrapper, parts);
  return zxv_is_number(stuck) ? view(zxv_record("stuck", stuck, "children", element))
                              : element;
}

static void list_spacer(zx_value rows, zx_value state, double first, double last,
                        int tail) {
  double measured = u_num(state, "highest");
  if (tail && !zxv_truth(u_get(state, "layout"))) {
    /* Without a layout the end of the list is where the rows known so far end. */
    last = fmax(first - 1, fmin(last, measured));
  }
  Frame from = cell_guess(state, first), to = cell_guess(state, fmax(0, last));
  double size = last < first ? 0 : to.offset + to.length - from.offset;
  zx_value spacer = spacer_view(zxv_truth(u_get(state, "horizontal")), fmax(0, size));
  zx_value key = zxv_concat(zxv_string("$spacer-"), zxv_to_string(zxv_number(first)));
  u_set(spacer, "key", key);
  zxv_append(rows, spacer);
}

/* Store one dense array per mounted region. Even far down a long list the
 * storage is proportional to the window, with no string keys for indices.
 * Both passes visit regions in order. A new region can span several old ones. */
static void list_cells(zx_value rows, zx_value state, zx_value next_regions,
                       Cells region) {
  zx_value regions = u_get(state, "rowRegions"), cells = zxv_array();
  size_t cursor = 0, count = u_length(regions);
  zx_value cached = zxv_undefined();
  double first = 0, last = -1;
  zx_value items = u_get(state, "items"), getter = u_get(state, "getter"),
           focus = u_get(state, "focusKey"), previous = zxv_undefined(),
           props = u_get(state, "props"),
           separator = u_get(props, "ItemSeparatorComponent");
  /* Most lists have no sticky rows. Avoid searching for a header and resolving
   * its placement for every retained cell in that case. */
  int sticky = zxv_truth(u_get(props, "stickySections")) ||
               !u_is_undefined(u_get(props, "stickyHeaderIndices"));
  double end = u_num(state, "count") - 1;
  for (double i = region.first; i <= region.last; i++) {
    while (i > last && cursor < count) {
      zx_value old_region = u_at(regions, cursor++);
      cached = u_get(old_region, "cells");
      first = u_num(old_region, "first");
      last = first + u_length(cached) - 1;
    }
    zx_value item = data_item(items, getter, i),
             key = zxv_to_string(item_id(props, item, i));
    if (zxv_equal(key, focus)) {
      u_number(state, "focusIndex", i);
    }
    /* Check each item and key even in the overlap. Opaque getters can return
     * fresh objects and the first row can have a different separator. */
    zx_value cell = i >= first && i <= last ? u_at(cached, i - first) : zxv_undefined(),
             between = i < end ? separator : zxv_undefined(),
             stuck = sticky ? stuck_mode(state, sticky_before(state, i + 1) == i)
                            : zxv_undefined();
    zx_value old = u_is_undefined(cell) ? zxv_undefined() : u_get(cell, "props");
    if (u_is_undefined(old) || zxv_is_number(item) ||
        !zxv_equal(item, u_get(old, "item")) ||
        !zxv_equal(key, u_get(old, "cellKey")) ||
        !zxv_equal(previous, u_get(old, "previousKey")) ||
        !zxv_equal(between, u_get(old, "separator")) ||
        !zxv_equal(stuck, u_get(old, "stuck"))) {
      /* list_cell is a memo component. Calling it describes the keyed element
       * directly, without mounting another component to wrap that description. */
      cell = zxv_call1(
          list_cell,
          zxv_record("list", state, "item", item, "index", zxv_number(i), "cellKey",
                     key, "previousKey", previous, "render", u_get(props, "renderItem"),
                     "component", u_get(props, "ListItemComponent"), "renderer",
                     u_get(props, "CellRendererComponent"), "separator", between,
                     "pass", u_get(state, "pass"), "stuck", stuck));
      u_set(cell, "key", key);
    }
    zxv_append(cells, cell);
    if (zxv_is_number(stuck) && u_is_object(u_get(state, "sticky"))) {
      zx_value place = zxv_truth(u_get(state, "layout"))
                           ? zxv_undefined()
                           : zxv_bind(cell_placed, u_get(cell, "props"));
      cell = sticky_header(u_get(state, "sticky"), i, cell, place);
    }
    zxv_append(rows, cell);
    /* Only the leading separator uses its neighbor's key. Without separators,
     * sliding a region by one row should only render the incoming row. */
    if (zxv_truth(separator)) {
      previous = key;
    }
  }
  zxv_append(next_regions,
             zxv_record("first", zxv_number(region.first), "cells", cells));
}

static void list_rows(zx_value rows, zx_value state) {
  zx_value next_regions = zxv_array();
  Cells regions[MAX_REGIONS];
  double count = u_num(state, "count"), next = 0;
  int amount = list_regions(state, regions),
      spacers = !zxv_truth(u_get(u_get(state, "props"), "disableVirtualization"));
  for (int i = 0; i < amount; i++) {
    if (regions[i].first > next && spacers) {
      list_spacer(rows, state, next, regions[i].first - 1, 0);
    }
    list_cells(rows, state, next_regions, regions[i]);
    next = regions[i].last + 1;
  }
  u_set(state, "rowRegions", next_regions);
  if (next < count && spacers) {
    list_spacer(rows, state, next, count - 1, 1);
  }
}

static void list_component(zx_value rows, zx_value component, const char *key,
                           zx_value style, zx_value placed, zx_value stuck,
                           zx_value sticky) {
  zx_value element = chrome(component, zxv_object());
  if (!u_is_null(element)) {
    element =
        view(zxv_record("style", style, "children", element, "placeHandler", placed,
                        "stuck", u_is_object(sticky) ? zxv_undefined() : stuck));
    u_set(element, "key", zxv_string(key));
    if (zxv_is_number(stuck) && u_is_object(sticky)) {
      element = sticky_header(sticky, -1, element, zxv_undefined());
    }
    zxv_append(rows, element);
  }
}

static zx_value refresh_control(zx_value props);
static zx_value scroll_control(zx_value props);
static int hears_keyboard(zx_value props);

/* The list itself tells the program of a scroll. */
static zx_value list_told(zx_value unused, zx_value args) {
  (void)unused;
  (void)args;
  return zxv_boolean(0);
}

/* The control that a list makes from its own properties, or the one of the program. */
static zx_value list_refresh(zx_value props) {
  zx_value control = u_read(props, "refreshControl"),
           refresh = u_get(props, "onRefresh"), running = u_get(props, "refreshing");
  if (!zxv_truth(refresh)) {
    return control;
  }
  require(zxv_equal(running, zxv_boolean(1)) || zxv_equal(running, zxv_boolean(0)),
          "`refreshing` prop must be set as a boolean in order to use `onRefresh`");
  return is_nothing(control)
             ? refresh_control(zxv_record("refreshing", running, "onRefresh", refresh,
                                          "progressViewOffset",
                                          u_get(props, "progressViewOffset")))
             : control;
}

static zx_value render_list(zx_value props, zx_value items, zx_value getter,
                            double count) {
  zx_value state = list_state(props, items, getter, count), rows = zxv_array(),
           turned = mirror(state), set = u_get(state, "native");
  if (u_is_object(set)) {
    zx_value own = zxv_object();
    merge(own, props);
    merge(own, set);
    u_set(own, "style", zxv_list(u_read(props, "style"), u_get(set, "style")));
    props = own;
  }
  list_component(
      rows, u_get(props, "ListHeaderComponent"), "$header",
      zxv_list(turned, u_get(props, "ListHeaderComponentStyle")), zxv_undefined(),
      stuck_mode(state, includes_number(u_read(props, "stickyHeaderIndices"), 0)),
      u_get(state, "sticky"));
  if (count > 0) {
    list_rows(rows, state);
  } else {
    zx_value empty = chrome(u_get(props, "ListEmptyComponent"), zxv_object());
    if (!u_is_null(empty)) {
      if (u_is_object(turned)) {
        /* The empty component gets the turn with its own style. */
        zx_value look = zxv_list(turned, u_get(u_get(empty, "props"), "style"));
        empty =
            zxv_call3(clone_element, empty, zxv_record("style", look), zxv_undefined());
      }
      zxv_append(rows, empty);
    }
  }
  list_component(rows, u_get(props, "ListFooterComponent"), "$footer",
                 zxv_list(turned, u_get(props, "ListFooterComponentStyle")),
                 zxv_bind(footer_placed, state), zxv_undefined(), zxv_undefined());
  rows = provided(list_context, state, rows);
  if (u_is_object(u_get(state, "outer"))) {
    zx_value own = zxv_object();
    merge(own, props);
    u_set(own, "nativeID", u_get(state, "id"));
    u_set(own, "style", zxv_list(turned, u_read(props, "style")));
    u_set(own, "children", rows);
    u_set(own, "placeHandler", zxv_bind(inner_placed, state));
    return view(own);
  }
  zx_value extra =
      zxv_record("id", u_get(state, "id"), "onScroll", zxv_bind(list_scrolled, state),
                 "onScrollLayout", zxv_bind(list_resized, state), "contentPlaced",
                 zxv_bind(content_placed, state));
  zx_value control = list_refresh(props), make = u_get(props, "renderScrollComponent");
  int whole = u_is_function(make) || zxv_truth(control) || hears_keyboard(props);
  zx_value hold = u_read(props, "maintainVisibleContentPosition");
  int header = u_is_object(hold) && zxv_truth(u_get(props, "ListHeaderComponent"));
  if (u_is_object(turned) || whole || header) {
    zx_value own = zxv_object();
    merge(own, props);
    u_set(own, "style",
          u_is_object(turned) ? zxv_list(turned, u_read(props, "style"))
                              : u_read(props, "style"));
    if (header) {
      /* The scroll view counts the list header as its first child. */
      zx_value adjusted = zxv_object();
      merge(adjusted, hold);
      u_number(adjusted, "minIndexForVisible", u_num(hold, "minIndexForVisible") + 1);
      u_set(own, "maintainVisibleContentPosition", adjusted);
    }
    props = own;
  }
  if (!whole) {
    return scroll_element(props, rows, extra);
  }
  /* What a scroll view does beyond moving its contents takes a whole one. */
  zx_value told = zxv_bind(list_told, zxv_undefined());
  u_set(props, "ref", zxv_undefined());
  u_set(props, "nativeID", u_get(state, "id"));
  u_set(props, "refreshControl", control);
  u_set(props, "onScroll", told);
  u_set(props, "listParts", zxv_record("extra", extra, "told", told));
  if (u_is_function(make)) {
    return zxv_call3(clone_element, u_eval(zxv_call1(make, props)),
                     zxv_record("children", rows), zxv_undefined());
  }
  u_set(props, "children", rows);
  return scroll_control(props);
}
