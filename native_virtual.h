/* React Native's virtual views. A view inside a scroll view learns when it
 * enters or leaves the viewport and keeps only its size while hidden. A
 * collection mounts items as its spacer comes near the viewport.
 *
 * The scroll view must offer itself to its children for this. That costs a
 * component per scroll view, so it starts with the first virtual view. */
static zx_value scroll_context, text_context, place_context, read_context,
    begin_transition, virtual_scroll, virtual_component, virtual_spacer;
static int scroll_shared, text_shared, place_shared;

enum { VIRTUAL_VISIBLE, VIRTUAL_PRERENDER, VIRTUAL_HIDDEN };

/* Android renders this many viewports ahead of the visible part. */
static const double virtual_prerender = 5;
static const double virtual_initial = 7;

static zx_value share_scroll(void) {
  int first = !scroll_shared;
  scroll_shared = 1;
  return zxv_boolean(first);
}

static zx_value share_text(void) {
  int first = !text_shared;
  text_shared = 1;
  return zxv_boolean(first);
}

/* ScrollView.Context tells whether the scroll view around moves sideways. */
static zx_value share_place(void) {
  int first = !place_shared;
  place_shared = 1;
  return zxv_boolean(first);
}

static zx_value provided(zx_value context, zx_value value, zx_value children) {
  return zxv_list(
      u_element(u_get(context, "Provider"), zxv_record("value", value), children));
}

static zx_value text_content(zx_value props) {
  zx_value children = link_content(props);
  return text_shared ? provided(text_context, zxv_boolean(1), children) : children;
}

/* The virtual views in a scroll view find it through its context. */
static zx_value around_views(zx_value props, zx_value children) {
  zx_value scroll = u_get(props, "around");
  return u_is_object(scroll) ? provided(scroll_context, scroll, children) : children;
}

static zx_value placed_content(int horizontal, zx_value children) {
  return place_shared
             ? provided(place_context,
                        zxv_record("horizontal", zxv_boolean(horizontal)), children)
             : children;
}

static double box_edge(zx_value box, int horizontal, int end) {
  double start = u_num(box, horizontal ? "x" : "y");
  return end ? start + u_num(box, horizontal ? "width" : "height") : start;
}

static zx_value grown_box(zx_value box, double ratio, int horizontal) {
  double x = u_num(box, "x"), y = u_num(box, "y"), width = u_num(box, "width"),
         height = u_num(box, "height"), dx = horizontal ? width * ratio : 0,
         dy = horizontal ? 0 : height * ratio;
  return zxv_record("x", zxv_number(x - dx), "y", zxv_number(y - dy), "width",
                    zxv_number(width + 2 * dx), "height", zxv_number(height + 2 * dy));
}

static int boxes_meet(zx_value a, zx_value b) {
  for (int horizontal = 0; horizontal < 2; horizontal++) {
    if (box_edge(a, horizontal, 0) >= box_edge(b, horizontal, 1) ||
        box_edge(b, horizontal, 0) >= box_edge(a, horizontal, 1)) {
      return 0;
    }
  }
  return 1;
}

/* BOX of the window inside the contents of the scroll view at VIEWPORT, where the
 * scrolling doesn't move it. */
static zx_value content_box(zx_value box, zx_value viewport) {
  return zxv_record(
      "x",
      zxv_number(u_num(box, "x") - u_num(viewport, "x") + u_num(viewport, "scrollX")),
      "y",
      zxv_number(u_num(box, "y") - u_num(viewport, "y") + u_num(viewport, "scrollY")),
      "width", u_get(box, "width"), "height", u_get(box, "height"));
}

static void queue_scan(zx_value scroll);

static zx_value scan_virtual(zx_value scroll, zx_value args) {
  (void)args;
  u_set(scroll, "queued", zxv_boolean(0));
  zx_value viewport = zxv_bounds(u_get(scroll, "id")),
           entries = u_get(scroll, "entries");
  int horizontal = zxv_truth(u_get(scroll, "horizontal")), again = 0;
  zx_value ahead = zxv_undefined(), shown = zxv_undefined(), moved = zxv_array(),
           none = zxv_number(0);
  if (u_is_object(viewport)) {
    shown = content_box(viewport, viewport);
    ahead = grown_box(shown, virtual_prerender, horizontal);
  }
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value entry = u_at(entries, i), box = handle_bounds(u_get(entry, "handle"));
    if (!u_is_object(viewport) || !u_is_object(box)) {
      again = 1; /* The host has not laid this view out yet. */
      continue;
    }
    box = content_box(box, viewport);
    int mode = boxes_meet(box, shown)   ? VIRTUAL_VISIBLE
               : boxes_meet(box, ahead) ? VIRTUAL_PRERENDER
                                        : VIRTUAL_HIDDEN,
        before = zxv_truth(u_get(entry, "seen")) ? (int)u_num(entry, "mode") : -1,
        drawn = u_is_null(u_get(entry, "state"));
    u_number(entry, "mode", mode);
    u_set(entry, "seen", zxv_boolean(1));
    /* As ReactVirtualView of Android: what is drawn already isn't told again. */
    if (mode == before || (mode == VIRTUAL_PRERENDER && before == VIRTUAL_VISIBLE) ||
        (mode == VIRTUAL_VISIBLE && before == VIRTUAL_PRERENDER && drawn)) {
      continue;
    }
    zx_value threshold =
        mode == VIRTUAL_VISIBLE ? shown
        : mode == VIRTUAL_PRERENDER
            ? ahead
            : zxv_record("x", none, "y", none, "width", none, "height", none);
    u_push(moved, zxv_record("entry", entry, "targetRect", box, "thresholdRect",
                             threshold, "mode", zxv_number(mode)));
  }
  /* Handlers mount and remove entries, so call them after the walk. */
  for (size_t i = 0; i < u_length(moved); i++) {
    zx_value change = u_at(moved, i);
    zxv_call1(u_get(u_get(change, "entry"), "change"), change);
  }
  double tries = again ? u_num(scroll, "tries") + 1 : 0;
  u_number(scroll, "tries", tries);
  if (u_length(moved) || (again && tries < 30)) {
    queue_scan(scroll);
  }
  return zxv_undefined();
}

/* Bounds belong to the last drawn frame. Look after the next one. */
static void queue_scan(zx_value scroll) {
  if (u_is_object(scroll) && !zxv_truth(u_get(scroll, "queued"))) {
    u_set(scroll, "queued", zxv_boolean(1));
    after_delay(16, scan_virtual, scroll);
  }
}

static zx_value scroll_moved(zx_value scroll, zx_value args) {
  zx_value handler = u_get(scroll, "handler");
  queue_scan(scroll);
  return u_is_function(handler) ? zxv_call(handler, args) : zxv_undefined();
}

static zx_value shared_scroll(zx_value props) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null()), scroll = u_get(slot, "current");
  if (u_is_null(scroll)) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    scroll =
        zxv_record("entries", zxv_array(), "generated",
                   zxv_concat(zxv_string("rn-scroll-"), zxv_to_string(last_handle)));
    u_set(slot, "current", scroll);
  }
  zx_value input = zxv_object(), id = view_id(props);
  merge(input, props);
  if (!zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  if (!zxv_is_string(id)) {
    id = u_get(scroll, "generated");
  }
  u_set(scroll, "id", id);
  u_set(scroll, "horizontal", u_read(props, "horizontal"));
  u_set(scroll, "handler", u_get(props, "onScroll"));
  u_set(input, "nativeID", id);
  u_set(input, "onScroll", zxv_bind(scroll_moved, scroll));
  u_set(input, "around", scroll);
  return managed_scroll(input);
}

static zx_value scroll_entry(zx_value props) {
  return scroll_shared ? zxv_call1(virtual_scroll, props) : managed_scroll(props);
}

static zx_value leave_scroll(zx_value entry, zx_value args) {
  (void)args;
  zx_value scroll = u_get(entry, "scroll"), kept = zxv_array(),
           entries = u_get(scroll, "entries");
  for (size_t i = 0; i < u_length(entries); i++) {
    if (!zxv_equal(u_at(entries, i), entry)) {
      u_push(kept, u_at(entries, i));
    }
  }
  u_set(scroll, "entries", kept);
  return zxv_undefined();
}

static zx_value enter_scroll(zx_value entry, zx_value args) {
  (void)args;
  zx_value scroll = u_get(entry, "scroll");
  if (!u_is_object(scroll)) {
    return zxv_undefined();
  }
  u_push(u_get(scroll, "entries"), entry);
  queue_scan(scroll);
  return zxv_bind(leave_scroll, entry);
}

static zx_value hold_handle(zx_value entry, zx_value args) {
  zx_value handle = u_at(args, 0);
  if (u_is_object(handle)) {
    u_set(handle, "scrollParent", u_get(entry, "scroll"));
  }
  u_set(entry, "handle", handle);
  assign_handle(u_get(u_get(entry, "props"), "ref"), handle);
  return zxv_undefined();
}

static zx_value apply_mode(zx_value change, zx_value args) {
  (void)args;
  zx_value entry = u_get(change, "entry"), props = u_get(entry, "props");
  zx_value handler = u_get(props, "onModeChange"), next = zxv_null();
  int hidden = !u_is_null(u_get(entry, "state"));
  if (u_num(change, "mode") == VIRTUAL_HIDDEN) {
    zx_value style = u_get(props, "hiddenStyle"), box = u_get(change, "targetRect");
    next = u_is_function(style) ? zxv_call1(style, box)
                                : zxv_record("minHeight", u_get(box, "height"),
                                             "minWidth", u_get(box, "width"));
    if (!u_is_object(next)) {
      next = zxv_object();
    }
  }
  /* A view that is already shown or hidden keeps its state. */
  if (hidden != !u_is_null(next)) {
    zxv_call1(u_get(entry, "set"), next);
  }
  if (u_is_function(handler)) {
    zxv_call1(handler,
              zxv_record("mode", u_get(change, "mode"), "renderState",
                         zxv_number(hidden ? 2 : 1), "target", u_get(entry, "handle"),
                         "targetRect", u_get(change, "targetRect"), "thresholdRect",
                         u_get(change, "thresholdRect")));
  }
  return zxv_undefined();
}

static zx_value virtual_changed(zx_value entry, zx_value args) {
  (void)entry;
  zx_value apply = zxv_bind(apply_mode, u_at(args, 0));
  if (u_num(u_at(args, 0), "mode") == VIRTUAL_VISIBLE) {
    return zxv_call0(apply);
  }
  zxv_call1(begin_transition, apply);
  return zxv_undefined();
}

/* The initial style is null for a view that starts out rendered. */
static zx_value render_virtual(zx_value props, zx_value initial) {
  zx_value hook = zxv_call1(state_hook, initial), state = u_at(hook, 0),
           slot = zxv_call1(gesture_ref, zxv_null()), entry = u_get(slot, "current"),
           scroll = zxv_call1(read_context, scroll_context);
  if (u_is_null(entry)) {
    entry = zxv_object();
    u_set(entry, "change", zxv_bind(virtual_changed, entry));
    u_set(entry, "ref", zxv_bind(hold_handle, entry));
    u_number(entry, "mode", u_is_null(initial) ? VIRTUAL_VISIBLE : VIRTUAL_HIDDEN);
    u_set(slot, "current", entry);
  }
  u_set(entry, "props", props);
  u_set(entry, "state", state);
  u_set(entry, "set", u_at(hook, 1));
  u_set(entry, "scroll", scroll);
  zxv_call2(manager_layout, zxv_bind(enter_scroll, entry), zxv_list(scroll));
  int hidden = !u_is_null(state);
  zx_value style = u_read(props, "style");
  zx_value input = zxv_record("ref", u_get(entry, "ref"), "nativeID", view_id(props),
                              "testID", u_read(props, "testID"), "style",
                              hidden ? compose(style, state) : style, "children",
                              hidden ? zxv_array() : content(props));
  return zxv_call1(plain_view, input);
}

static zx_value virtual_view(zx_value props) {
  return render_virtual(props, zxv_null());
}

/* A collection's spacer starts hidden with the size of the missing items. */
static zx_value spacer_component(zx_value props) {
  return render_virtual(props, u_get(props, "initialStyle"));
}

static zx_value virtual_at(zx_value items, zx_value index) {
  double size = u_length(items), at = u_value_number(index);
  if (!(at >= 0) || at >= size) {
    zx_value text = zxv_concat(zxv_string("Cannot get index "), zxv_to_string(index));
    zxv_throw(zxv_range_error(zxv_concat(u_suffix(text, " from a collection of size "),
                                         zxv_to_string(zxv_number(size)))));
  }
  return zxv_get(items, index);
}

static zx_value virtual_item(zx_value items, zx_value args) {
  return virtual_at(items, u_at(args, 0));
}

static zx_value virtual_array(zx_value input) {
  zx_value items = zxv_array();
  for (size_t i = 0; i < u_length(input); i++) {
    u_push(items, u_at(input, i));
  }
  return zxv_record("size", zxv_number(u_length(items)), "at",
                    zxv_bind(virtual_item, items));
}

static zx_value grow_items(zx_value extra, zx_value args) {
  return zxv_number(u_value_number(u_at(args, 0)) + u_value_number(extra));
}

static zx_value spacer_moved(zx_value state, zx_value args) {
  zx_value event = u_at(args, 0);
  if (u_num(event, "mode") == VIRTUAL_HIDDEN) {
    return zxv_undefined();
  }
  zx_value next =
      zxv_method1(u_get(u_get(state, "binding"), "generator"), "next", event);
  double count = ceil(u_num(next, "itemCount")), rest = u_num(state, "rest");
  u_set(state, "spacerStyle", u_get(next, "spacerStyle"));
  zxv_call1(u_get(state, "grow"),
            zxv_bind(grow_items, zxv_number(count > rest ? rest : count)));
  return zxv_undefined();
}

static zx_value item_key(zx_value props, zx_value item) {
  zx_value custom = u_get(props, "itemToKey");
  if (u_is_function(custom)) {
    return zxv_call1(custom, item);
  }
  zx_value key = u_get(item, "key");
  if (!zxv_is_string(key)) {
    zxv_throw(zxv_type_error(zxv_concat(
        zxv_string("Expected 'id' of item to be a string, got: "), zxv_typeof(key))));
  }
  return key;
}

static zx_value collection_view(zx_value binding, zx_value args) {
  zx_value props = u_at(args, 0), items = u_get(props, "items"),
           initial = u_get(u_get(binding, "generator"), "initial"),
           slot = zxv_call1(gesture_ref, zxv_null()), state = u_get(slot, "current"),
           hook = zxv_call1(state_hook, zxv_number(ceil(u_num(initial, "itemCount"))));
  double size = u_num(items, "size"), wanted = u_value_number(u_at(hook, 0)),
         mounted = wanted < size ? wanted : size;
  if (u_is_null(state)) {
    state = zxv_record("binding", binding, "spacerStyle", u_get(initial, "spacerStyle"),
                       "moved", zxv_undefined());
    u_set(state, "moved", zxv_bind(spacer_moved, state));
    u_set(slot, "current", state);
  }
  u_set(state, "grow", u_at(hook, 1));
  u_number(state, "rest", size - mounted);
  zx_value render = u_get(props, "children"), views = zxv_array(), spacer = zxv_null();
  if (zxv_is_array(render)) {
    render = u_at(render, 0);
  }
  /* JSX puts the function behind a getter, which takes nothing. createElement doesn't.
   */
  if (u_is_function(render) && u_num(render, "length") == 0) {
    render = zxv_call0(render);
  }
  for (double i = 0; i < mounted; i++) {
    zx_value item = zxv_method1(items, "at", zxv_number(i)),
             key = item_key(props, item);
    zx_value view = u_element(
        virtual_component,
        zxv_record("nativeID", key, "key", key, "removeClippedSubviews",
                   u_get(props, "removeClippedSubviews")),
        u_children(u_is_function(render) ? zxv_call2(render, item, key) : render));
    u_set(view, "key", key);
    u_push(views, view);
  }
  if (mounted < size) {
    zx_value rest = zxv_number(size - mounted), test = u_read(props, "testID");
    /* A new count remounts the spacer, hidden again at its new size. */
    zx_value key = zxv_concat(zxv_string("spacer:"), zxv_to_string(rest));
    zx_value id = u_suffix(zxv_is_string(test) ? test : zxv_string(""), ":Spacer");
    spacer = u_element(virtual_spacer,
                       zxv_record("key", key, "nativeID", id, "initialStyle",
                                  zxv_call1(u_get(state, "spacerStyle"), rest),
                                  "onModeChange", u_get(state, "moved")),
                       zxv_array());
    u_set(spacer, "key", key);
  }
  zx_value layout = zxv_object();
  merge(layout, props);
  const char *own[] = {"items", "itemToKey", "removeClippedSubviews", "testID", "key"};
  for (size_t i = 0; i < u_count(own); i++) {
    zxv_delete_property(layout, zxv_string(own[i]));
  }
  u_set(layout, "spacer", spacer);
  u_set(layout, "children", views);
  return zxv_call1(u_get(binding, "layout"), layout);
}

static zx_value create_collection(zx_value layout, zx_value generator) {
  return zxv_call1(
      wrap_component,
      zxv_bind(collection_view, zxv_record("layout", layout, "generator", generator)));
}

static zx_value line_layout(zx_value props) {
  zx_value children = zxv_array(), views = u_get(props, "children");
  for (size_t i = 0; i < u_length(views); i++) {
    u_push(children, u_at(views, i));
  }
  if (u_is_object(u_get(props, "spacer"))) {
    u_push(children, u_get(props, "spacer"));
  }
  return u_element(zxv_string("#fragment"), zxv_object(), children);
}

static zx_value known_window(zx_value context, zx_value args) {
  (void)context;
  (void)args;
  return zxv_viewport();
}

/* Without a measured item, assume seven items fill the window. A browser page
 * renders once before it has a window. Its spacer is then thin until the first
 * scan measures real items. */
static double fallback_size(int horizontal) {
  zx_value result = zxv_protect(zxv_bind(known_window, zxv_undefined()));
  return zxv_truth(u_at(result, 0))
             ? u_num(u_at(result, 1), horizontal ? "width" : "height") / virtual_initial
             : 1 / virtual_initial;
}

static zx_value line_spacer(zx_value line, zx_value args) {
  int horizontal = zxv_truth(u_get(line, "horizontal"));
  double item = u_num(line, "size");
  if (item <= 0) {
    item = fallback_size(horizontal);
  }
  zx_value size = zxv_number(item * u_value_number(u_at(args, 0)));
  return horizontal ? zxv_record("width", size) : zxv_record("height", size);
}

/* Estimate from up to three items in front of the spacer. */
static zx_value line_next(zx_value line, zx_value args) {
  zx_value event = u_at(args, 0), target = u_get(event, "targetRect"),
           threshold = u_get(event, "thresholdRect"),
           scroll = u_get(u_get(event, "target"), "scrollParent"),
           entries = u_is_object(scroll) ? u_get(scroll, "entries") : zxv_array();
  int horizontal = zxv_truth(u_get(line, "horizontal")), count = 0;
  double start = box_edge(target, horizontal, 0), end = box_edge(target, horizontal, 1),
         first = box_edge(threshold, horizontal, 0),
         last = box_edge(threshold, horizontal, 1);
  zx_value own = handle_bounds(u_get(event, "target"));
  double here = u_is_object(own) ? box_edge(own, horizontal, 0) : start, edge = here;
  while (count < 3) {
    double before = edge;
    int found = 0;
    for (size_t i = 0; i < u_length(entries); i++) {
      zx_value box = handle_bounds(u_get(u_at(entries, i), "handle"));
      double at = u_is_object(box) ? box_edge(box, horizontal, 0) : edge;
      if (at < edge && (!found || at > before)) {
        before = at;
        found = 1;
      }
    }
    if (!found) {
      break;
    }
    edge = before;
    count++;
  }
  double size = count ? (here - edge) / count : fallback_size(horizontal);
  double fill = (end < last ? end : last) - (start > first ? start : first);
  return zxv_record(
      "itemCount", zxv_number(fill / size), "spacerStyle",
      zxv_bind(line_spacer, zxv_record("horizontal", zxv_boolean(horizontal), "size",
                                       zxv_number(size))));
}

static zx_value line_generator(int horizontal) {
  zx_value line =
      zxv_record("horizontal", zxv_boolean(horizontal), "size", zxv_number(0));
  return zxv_record("initial",
                    zxv_record("itemCount", zxv_number(virtual_initial), "spacerStyle",
                               zxv_bind(line_spacer, line)),
                    "next", zxv_bind(line_next, line));
}

/* The nearest scroll view of a mounted virtual view, or the scroll view itself. */
static zx_value scroll_parent(zx_value node) {
  if (!u_is_object(node)) {
    return zxv_null();
  }
  if (zxv_is_array(u_get(node, "entries"))) {
    return node;
  }
  zx_value scroll = u_get(node, "scrollParent");
  while (!u_is_object(scroll) && u_is_object(node)) {
    if (u_is_function(u_get(node, "getScrollResponder"))) {
      return node;
    }
    node = zxv_get(node, zxv_string("parentElement"));
  }
  return u_is_object(scroll) ? scroll : zxv_null();
}

/* ZX already lays out by the CSS rules that the strict mode asks for. */
static zx_value layout_conformance(zx_value props) {
  return view(zxv_record("style", zxv_record("display", zxv_string("contents")),
                         "children", content(props)));
}
