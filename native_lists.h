static zx_value list_ref_hook, list_imperative, scroll_place;
static unsigned list_id;

/* Moves the contents of the scroll view ID along one axis. */
static void scroll_view_to(zx_value id, int sideways, double offset) {
  zx_value place = zxv_number(round(fmin(fmax(offset, 0), 2147483647)));
  zxv_call3(scroll_place, id, sideways ? place : zxv_null(),
            sideways ? zxv_null() : place);
}

static zx_value list_move(zx_value state, zx_value args) {
  zx_value options = u_at(args, 0), props = u_get(state, "props"),
           index = u_get(options, "index");
  double offset = u_num(options, "offset"), viewport = u_num(state, "viewport");
  if (zxv_is_number(index)) {
    double n = u_value_number(index);
    if (n < 0 || n >= u_num(state, "count") || floor(n) != n) {
      zxv_throw(zxv_error(zxv_string("scrollToIndex out of range")));
      return zxv_undefined();
    }
    if (!zxv_truth(u_get(state, "layout"))) {
      zx_value failure = u_get(props, "onScrollToIndexFailed");
      if (u_is_function(failure)) {
        return zxv_call1(failure,
                         zxv_record("index", index, "averageItemLength", zxv_number(0),
                                    "highestMeasuredFrameIndex", zxv_number(-1)));
      }
      zxv_throw(zxv_error(zxv_string("scrollToIndex requires getItemLayout")));
      return zxv_undefined();
    }
    zx_value layout = list_frame(props, u_get(state, "items"), n);
    offset = u_num(layout, "offset") -
             u_num(options, "viewPosition") * (viewport - u_num(layout, "length")) -
             u_num(options, "viewOffset");
  }
  scroll_view_to(u_get(state, "id"), zxv_truth(u_get(state, "horizontal")), offset);
  return zxv_undefined();
}

static zx_value list_end(zx_value state, zx_value args) {
  (void)args;
  double end = u_num(state, "size") - u_num(state, "viewport");
  return list_move(state, zxv_list(zxv_record("offset", zxv_number(end))));
}

static zx_value list_to_item(zx_value state, zx_value args) {
  zx_value options = zxv_object(), getter = u_get(state, "getter"),
           items = u_get(state, "items"), item = u_get(u_at(args, 0), "item");
  merge(options, u_at(args, 0));
  for (size_t i = 0; i < u_num(state, "count"); i++) {
    zx_value found = u_is_function(getter) ? zxv_call2(getter, items, zxv_number(i))
                                           : u_at(items, i);
    if (zxv_equal(found, item)) {
      u_number(options, "index", i);
      return list_move(state, zxv_list(options));
    }
  }
  return zxv_undefined();
}

/* A section occupies its header, its items and its footer. */
static zx_value list_to_location(zx_value state, zx_value args) {
  zx_value options = zxv_object();
  merge(options, u_at(args, 0));
  double section = u_num(options, "sectionIndex");
  u_number(options, "index",
           u_num(options, "itemIndex") + u_at_number(u_get(state, "offsets"), section));
  return list_move(state, zxv_list(options));
}

static zx_value list_handle(zx_value state, zx_value args) {
  (void)args;
  zx_value move = zxv_bind(list_move, state);
  if (zxv_is_array(u_get(state, "offsets"))) {
    return zxv_record("scrollToLocation", zxv_bind(list_to_location, state));
  }
  return zxv_record("scrollToIndex", move, "scrollToOffset", move, "scrollToEnd",
                    zxv_bind(list_end, state), "scrollToItem",
                    zxv_bind(list_to_item, state));
}

static zx_value list_bind(zx_value binding, zx_value props, zx_value items,
                          zx_value getter, double count) {
  zx_value ref = zxv_call1(list_ref_hook, zxv_null()), state = u_get(ref, "current");
  if (u_is_null(state)) {
    state = zxv_record(
        "key", zxv_concat(zxv_string("rn-list-"), zxv_to_string(zxv_number(++list_id))),
        "visible", zxv_array());
    u_set(ref, "current", state);
  }
  zx_value id = u_read(props, "nativeID");
  if (!zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  u_set(state, "id", zxv_is_string(id) ? id : u_get(state, "key"));
  u_set(state, "props", props);
  u_set(state, "items", items);
  u_set(state, "getter", getter);
  u_set(state, "offsets", u_get(props, "sectionOffsets"));
  u_number(state, "count", count);
  u_set(state, "layout", u_get(binding, "layout"));
  u_set(state, "horizontal", u_get(binding, "horizontal"));
  u_set(binding, "state", state);
  zxv_call3(list_imperative, u_get(props, "ref"), zxv_bind(list_handle, state),
            zxv_list(state));
  return state;
}

static zx_value list_token(zx_value state, size_t i) {
  zx_value items = u_get(state, "items"), getter = u_get(state, "getter"),
           index = zxv_number(i),
           item =
               u_is_function(getter) ? zxv_call2(getter, items, index) : u_at(items, i);
  zx_value extract = u_get(u_get(state, "props"), "keyExtractor"),
           key = u_is_function(extract) ? zxv_call2(extract, item, index)
                                        : zxv_undefined();
  if (u_is_object(item) && u_is_undefined(key)) {
    key = u_get(item, "key");
  }
  if (u_is_object(item) && u_is_undefined(key)) {
    key = u_get(item, "id");
  }
  return zxv_record("item", item, "index", index, "key",
                    zxv_to_string(u_is_undefined(key) ? index : key), "isViewable",
                    zxv_boolean(1));
}

static void list_visible(zx_value binding, zx_value target) {
  zx_value state = u_get(binding, "state"), props = u_get(state, "props"),
           end = u_get(props, "onEndReached"),
           changed = u_get(props, "onViewableItemsChanged");
  int x = zxv_truth(u_get(state, "horizontal"));
  double offset = u_num(target, x ? "scrollLeft" : "scrollTop"),
         viewport = u_num(target, x ? "clientWidth" : "clientHeight"),
         size = u_num(target, x ? "scrollWidth" : "scrollHeight"),
         count = u_num(state, "count");
  u_number(state, "offset", offset);
  u_number(state, "viewport", viewport);
  if (viewport <= 0 || count <= 0) {
    return;
  }
  int laid_out = zxv_truth(u_get(state, "layout"));
  zx_value items = u_get(state, "items");
  if (laid_out) {
    size = fmax(size, list_extent(props, items, count));
  }
  u_number(state, "size", size);
  double distance = size - viewport - offset;
  zx_value threshold = u_get(props, "onEndReachedThreshold");
  if (distance >
      (zxv_is_number(threshold) ? u_value_number(threshold) * viewport : 2)) {
    u_set(state, "end", zxv_undefined());
  } else if (u_is_function(end) && !zxv_equal(u_get(state, "end"), zxv_number(size))) {
    u_number(state, "end", size);
    zxv_call1(end, zxv_record("distanceFromEnd", zxv_number(distance)));
  }
  if (!u_is_function(changed) || !laid_out) {
    return;
  }
  double first = list_boundary(props, items, count, offset, 1);
  double last = list_boundary(props, items, count, offset + viewport, 0);
  /* Scrolling within the same rows should not allocate a new set of tokens. */
  zx_value keys = u_get(props, "keyExtractor");
  if (zxv_equal(items, u_get(state, "visibleItems")) &&
      zxv_equal(keys, u_get(state, "visibleKeys")) &&
      zxv_equal(u_get(state, "first"), zxv_number(first)) &&
      zxv_equal(u_get(state, "last"), zxv_number(last))) {
    return;
  }
  u_set(state, "visibleItems", items);
  u_set(state, "visibleKeys", keys);
  u_number(state, "first", first);
  u_number(state, "last", last);
  zx_value previous = u_get(state, "visible"), next = zxv_array(), diff = zxv_array();
  for (size_t i = 0; i < u_length(previous); i++) {
    zx_value token = u_at(previous, i);
    double n = u_num(token, "index");
    if (n < first || n >= last) {
      zx_value old = zxv_object();
      merge(old, token);
      u_set(old, "isViewable", zxv_boolean(0));
      u_push(diff, old);
    }
  }
  double prior = u_length(previous) ? u_num(u_at(previous, 0), "index") : 0;
  for (double n = first; n < last; n++) {
    zx_value token = list_token(state, (size_t)n);
    u_push(next, token);
    if (n < prior || n >= prior + u_length(previous) ||
        !zxv_equal(u_get(u_at(previous, (size_t)(n - prior)), "key"),
                   u_get(token, "key"))) {
      u_push(diff, token);
    }
  }
  u_set(state, "visible", next);
  if (u_length(diff)) {
    zxv_call1(changed, zxv_record("viewableItems", next, "changed", diff));
  }
}
