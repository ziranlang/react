/* The element side of a view reference: React Native gives every mounted host view
 * the read-only DOM interface of ReactNativeElement. All views share one prototype.
 * Parents and children come from the last committed view, positions from the host. */
static zx_value element_prototype, scroll_prototype, field_prototype,
    document_prototype, text_prototype, mounted_ids, layout_requests;

/* A node of the committed view that React Native would call a host view. */
static int element_node(zx_value node) {
  if (!u_is_object(node) || zxv_is_array(node)) {
    return 0;
  }
  zx_value tag = u_get(node, "tag");
  return zxv_is_string(tag) && !u_is(tag, "#fragment");
}

static int root_node(zx_value node) {
  zx_value tag = u_get(node, "tag");
  return u_is(tag, "window") || u_is(tag, "main");
}

/* Lists and fragments add no level. Text stays, numbers become text. */
static void push_children(zx_value out, zx_value content) {
  if (zxv_is_array(content)) {
    for (size_t i = 0; i < u_length(content); i++) {
      push_children(out, u_at(content, i));
    }
  } else if (element_node(content) || zxv_is_string(content)) {
    if (!zxv_is_string(content) || u_length(content)) {
      u_push(out, content);
    }
  } else if (zxv_is_number(content)) {
    u_push(out, zxv_to_string(content));
  } else if (u_is_object(content)) {
    push_children(out, u_get(content, "children"));
  }
}

static zx_value node_children(zx_value node) {
  /* Paint primitives are not child hosts of these native controls. */
  if (zxv_truth(u_get(u_get(node, "props"), "_rnLeaf"))) {
    return zxv_array();
  }
  zx_value out = zxv_array();
  push_children(out, u_get(node, "children"));
  return out;
}

static zx_value node_id(zx_value node) {
  return u_get(u_get(node, "props"), "id");
}

/* The nodes from below the root to the one with ID, or undefined. */
static zx_value trail_to(zx_value nodes, zx_value id) {
  for (size_t i = 0; i < u_length(nodes); i++) {
    zx_value node = u_at(nodes, i);
    if (zxv_is_string(node)) {
      continue;
    }
    zx_value found = zxv_undefined();
    if (zxv_equal(node_id(node), id)) {
      found = zxv_array();
    } else {
      found = trail_to(node_children(node), id);
    }
    if (zxv_is_array(found)) {
      if (!root_node(node)) {
        u_push(found, node);
      }
      return found;
    }
  }
  return zxv_undefined();
}

/* What the root FRAME shows, or is about to. */
static zx_value page_view(zx_value frame) {
  zx_value drawn = u_get(frame, "drawnView");
  return u_is_undefined(drawn) ? u_get(frame, "layoutView") : drawn;
}

/* The trail of HANDLE from its own node outwards, with the root that holds it. */
static zx_value element_trail(zx_value handle) {
  zx_value around = u_get(handle, "_parent");
  if (u_is_object(around)) {
    /* A view without a reference is known by its place in its parent. */
    zx_value outer = element_trail(around);
    if (!u_is_object(outer)) {
      return outer;
    }
    zx_value nodes = u_get(outer, "nodes");
    zx_value list = u_length(nodes) ? node_children(u_at(nodes, 0))
                                    : u_get(u_get(outer, "root"), "top");
    zx_value node = zxv_get(list, u_get(handle, "_place")), trail = zxv_array();
    if (!element_node(node)) {
      return zxv_undefined();
    }
    u_push(trail, node);
    for (size_t i = 0; i < u_length(nodes); i++) {
      u_push(trail, u_at(nodes, i));
    }
    return zxv_record("nodes", trail, "root", u_get(outer, "root"));
  }
  if (!u_is_object(u_get(handle, "_frame")) &&
      !zxv_equal(zxv_get(mounted_ids, zxv_to_string(u_get(handle, "_id"))), handle)) {
    return zxv_undefined();
  }
  zx_value roots = u_get(layout_requests, "roots");
  for (size_t i = 0; i < u_length(roots); i++) {
    zx_value frame = u_at(roots, i), top = zxv_array(), trail = zxv_array();
    if (u_is_object(u_get(handle, "_frame")) &&
        !zxv_equal(u_get(handle, "_frame"), frame)) {
      continue;
    }
    push_children(top, page_view(frame));
    if (!u_is_object(u_get(handle, "_frame"))) {
      trail = trail_to(top, u_get(handle, "_id"));
    }
    if (zxv_is_array(trail)) {
      while (u_length(top) == 1 && element_node(u_at(top, 0)) &&
             root_node(u_at(top, 0))) {
        top = node_children(u_at(top, 0));
      }
      return zxv_record("nodes", trail, "root", zxv_record("frame", frame, "top", top));
    }
  }
  return zxv_undefined();
}

static zx_value with_prototype(zx_value object, zx_value prototype) {
  zxv_set_prototype(object, prototype);
  return object;
}

static zx_value document_element(zx_value frame) {
  zx_value document = u_get(frame, "document");
  if (!u_is_object(document)) {
    zx_value element = with_prototype(zxv_record("_frame", frame), element_prototype);
    document =
        with_prototype(zxv_record("documentElement", element), document_prototype);
    u_set(frame, "document", document);
  }
  return u_get(document, "documentElement");
}

/* The public instance of the child at PLACE. A child without a reference gets one
 * that its parent keeps. */
static zx_value child_instance(zx_value parent, zx_value list, size_t place) {
  zx_value node = u_at(list, place);
  if (element_node(node)) {
    zx_value handle = zxv_get(mounted_ids, zxv_to_string(node_id(node)));
    if (u_is_object(handle)) {
      return handle;
    }
  }
  zx_value kept = u_get(parent, "_children");
  if (!u_is_object(kept)) {
    kept = zxv_object();
    u_set(parent, "_children", kept);
  }
  zx_value name = zxv_concat(zxv_string(element_node(node) ? "view" : "text"),
                             zxv_to_string(zxv_number(place)));
  zx_value child = zxv_get(kept, name);
  if (!u_is_object(child)) {
    child = with_prototype(zxv_record("_parent", parent, "_place", zxv_number(place)),
                           element_node(node) ? element_prototype : text_prototype);
    if (element_node(node) && zxv_is_string(node_id(node))) {
      u_set(child, "id", node_id(node));
    }
    zxv_set(kept, name, child);
  }
  return child;
}

static zx_value trail_children(zx_value trail) {
  zx_value nodes = u_get(trail, "nodes");
  return u_length(nodes) ? node_children(u_at(nodes, 0))
                         : u_get(u_get(trail, "root"), "top");
}

/* The parent of the node that starts TRAIL, as a public instance. */
static zx_value outer_instance(zx_value trail, size_t depth) {
  zx_value nodes = u_get(trail, "nodes"), root = u_get(trail, "root");
  if (depth >= u_length(nodes)) {
    return document_element(u_get(root, "frame"));
  }
  zx_value node = u_at(nodes, depth), parent = outer_instance(trail, depth + 1),
           list = depth + 1 < u_length(nodes) ? node_children(u_at(nodes, depth + 1))
                                              : u_get(root, "top");
  for (size_t i = 0; i < u_length(list); i++) {
    if (zxv_equal(u_at(list, i), node)) {
      return child_instance(parent, list, i);
    }
  }
  return zxv_null();
}

static zx_value instance_children(zx_value handle, int elements) {
  zx_value trail = element_trail(handle), out = zxv_array();
  if (u_is_object(trail)) {
    zx_value list = trail_children(trail);
    for (size_t i = 0; i < u_length(list); i++) {
      if (!elements || element_node(u_at(list, i))) {
        u_push(out, child_instance(handle, list, i));
      }
    }
  }
  return out;
}

static zx_value parent_instance(zx_value handle) {
  zx_value parent = u_get(handle, "_parent");
  if (u_is_object(parent)) {
    return parent;
  }
  zx_value trail = element_trail(handle);
  if (!u_is_object(trail)) {
    return zxv_null();
  }
  zx_value frame = u_get(handle, "_frame");
  return u_is_object(frame) ? u_get(frame, "document") : outer_instance(trail, 1);
}

static zx_value sibling(zx_value handle, int step, int elements) {
  zx_value parent = parent_instance(handle);
  if (!u_is_object(parent) || u_is_object(u_get(handle, "_frame"))) {
    return zxv_null();
  }
  zx_value list = instance_children(parent, 0);
  for (size_t i = 0; i < u_length(list); i++) {
    if (zxv_equal(u_at(list, i), handle)) {
      for (int j = (int)i + step; j >= 0 && (size_t)j < u_length(list); j += step) {
        zx_value found = u_at(list, j);
        if (!elements || u_num(found, "nodeType") == 1) {
          return found;
        }
      }
      return zxv_null();
    }
  }
  return zxv_null();
}

static zx_value node_text(zx_value node) {
  if (zxv_is_string(node)) {
    return node;
  }
  zx_value list = node_children(node), out = zxv_string("");
  for (size_t i = 0; i < u_length(list); i++) {
    out = zxv_concat(out, node_text(u_at(list, i)));
  }
  return out;
}

static int has_class(zx_value node, const char *name) {
  zx_value props = u_get(node, "props"), list = u_get(props, "className");
  if (!zxv_is_string(list)) {
    list = u_get(props, "class");
  }
  return zxv_is_string(list) &&
         zxv_truth(zxv_method1(zxv_method1(list, "split", zxv_string(" ")), "includes",
                               zxv_string(name)));
}

/* The names of ReactCommon/react/renderer/components, as dom::getTagName gives them.
 * Text inside text is a span of the paragraph around it. */
static zx_value element_name(zx_value handle) {
  if (u_is_object(u_get(handle, "_frame"))) {
    return zxv_string("RN:RootView");
  }
  zx_value trail = element_trail(handle);
  if (!u_is_object(trail)) {
    return zxv_string("");
  }
  zx_value nodes = u_get(trail, "nodes"), node = u_at(nodes, 0),
           name = u_get(handle, "_name");
  int text =
      u_is(name, "RCTText") || (!zxv_is_string(name) && has_class(node, "rn-text"));
  if (text) {
    int nested = u_length(nodes) > 1 && has_class(u_at(nodes, 1), "rn-text");
    return zxv_string(nested ? "RN:Text" : "RN:Paragraph");
  }
  static const char *const names[][2] = {
      {"RCTImageView", "RN:Image"},
      {"AndroidTextInput", "RN:TextInput"},
      {"AndroidSwitch", "RN:Switch"},
      {"RCTSafeAreaView", "RN:View"},
      {"RCTActivityIndicatorView", "RN:AndroidProgressBar"}};
  if (!zxv_is_string(name)) {
    zx_value tag = u_get(node, "tag");
    return zxv_string(u_is(tag, "img")                              ? "RN:Image"
                      : u_is(tag, "input") || u_is(tag, "textarea") ? "RN:TextInput"
                      : has_class(node, "rn-scroll")                ? "RN:ScrollView"
                      : has_class(node, "rn-switch-view")           ? "RN:Switch"
                                                                    : "RN:View");
  }
  for (size_t i = 0; i < u_count(names); i++) {
    if (u_is(name, names[i][0])) {
      return zxv_string(names[i][1]);
    }
  }
  if (zxv_truth(zxv_method1(name, "startsWith", zxv_string("RCT")))) {
    name = zxv_method1(name, "slice", zxv_number(3));
  }
  return zxv_concat(zxv_string("RN:"), name);
}

/* Where HANDLE is, or undefined once it has left the screen. */
static zx_value element_box(zx_value handle) {
  if (u_is_object(u_get(handle, "_frame"))) {
    zx_value view = zxv_viewport();
    return zxv_record("x", zxv_number(0), "y", zxv_number(0), "width",
                      u_get(view, "width"), "height", u_get(view, "height"), "offsetX",
                      zxv_number(0), "offsetY", zxv_number(0), "borderTop",
                      zxv_number(0), "borderRight", zxv_number(0), "borderBottom",
                      zxv_number(0), "borderLeft", zxv_number(0), "scrollX",
                      zxv_number(0), "scrollY", zxv_number(0), "scrollWidth",
                      u_get(view, "width"), "scrollHeight", u_get(view, "height"));
  }
  zx_value id = u_get(handle, "_id");
  if (zxv_is_string(id)) {
    return zxv_equal(zxv_get(mounted_ids, id), handle) ? window_sized(zxv_bounds(id))
                                                       : zxv_undefined();
  }
  zxv_throw(zxv_error(zxv_string("Give this view a ref to measure it")));
  return zxv_undefined();
}

static zx_value element_relation(zx_value name, zx_value args) {
  zx_value handle = u_at(args, 0);
  if (u_is(name, "parentNode")) {
    return parent_instance(handle);
  }
  if (u_is(name, "parentElement")) {
    return u_is_object(u_get(handle, "_frame")) ? zxv_null() : parent_instance(handle);
  }
  if (u_is(name, "ownerDocument")) {
    zx_value trail = element_trail(handle);
    if (!u_is_object(trail)) {
      return zxv_null();
    }
    zx_value frame = u_get(u_get(trail, "root"), "frame");
    document_element(frame);
    return u_get(frame, "document");
  }
  if (u_is(name, "nextSibling") || u_is(name, "previousSibling")) {
    return sibling(handle, u_is(name, "nextSibling") ? 1 : -1, 0);
  }
  if (u_is(name, "nextElementSibling") || u_is(name, "previousElementSibling")) {
    return sibling(handle, u_is(name, "nextElementSibling") ? 1 : -1, 1);
  }
  int elements = u_is(name, "children") || u_is(name, "childElementCount") ||
                 u_is(name, "firstElementChild") || u_is(name, "lastElementChild");
  zx_value list = instance_children(handle, elements);
  size_t count = u_length(list);
  if (u_is(name, "childElementCount")) {
    return zxv_number(count);
  }
  if (u_is(name, "childNodes") || u_is(name, "children")) {
    return list;
  }
  int last = u_is(name, "lastChild") || u_is(name, "lastElementChild");
  return count ? u_at(list, last ? count - 1 : 0) : zxv_null();
}

static zx_value element_fact(zx_value name, zx_value args) {
  zx_value handle = u_at(args, 0);
  if (u_is(name, "nodeName") || u_is(name, "tagName")) {
    return element_name(handle);
  }
  if (u_is(name, "nodeType")) {
    return zxv_number(1);
  }
  if (u_is(name, "nodeValue")) {
    return zxv_null();
  }
  if (u_is(name, "isConnected")) {
    return zxv_boolean(u_is_object(element_trail(handle)));
  }
  zx_value trail = element_trail(handle);
  if (!u_is_object(trail)) {
    return zxv_string("");
  }
  zx_value list = trail_children(trail), out = zxv_string("");
  for (size_t i = 0; i < u_length(list); i++) {
    out = zxv_concat(out, node_text(u_at(list, i)));
  }
  return out;
}

static zx_value element_size(zx_value name, zx_value args) {
  zx_value handle = u_at(args, 0), box = element_box(handle);
  if (u_is(name, "offsetParent")) {
    if (!u_is_object(box) || u_is_object(u_get(handle, "_frame"))) {
      return zxv_null();
    }
    zx_value parent = parent_instance(handle);
    return u_is_object(u_get(parent, "_frame")) ? zxv_null() : parent;
  }
  if (!u_is_object(box)) {
    return zxv_number(0);
  }

  static const struct {
    const char *name, *part, *less, *also;
  } sizes[] = {{"offsetWidth", "width", NULL, NULL},
               {"offsetHeight", "height", NULL, NULL},
               {"offsetLeft", "offsetX", NULL, NULL},
               {"offsetTop", "offsetY", NULL, NULL},
               {"clientLeft", "borderLeft", NULL, NULL},
               {"clientTop", "borderTop", NULL, NULL},
               {"clientWidth", "width", "borderLeft", "borderRight"},
               {"clientHeight", "height", "borderTop", "borderBottom"},
               {"scrollLeft", "scrollX", NULL, NULL},
               {"scrollTop", "scrollY", NULL, NULL},
               {"scrollWidth", "scrollWidth", NULL, NULL},
               {"scrollHeight", "scrollHeight", NULL, NULL}};

  for (size_t i = 0; i < u_count(sizes); i++) {
    if (u_is(name, sizes[i].name)) {
      double value = u_num(box, sizes[i].part);
      if (sizes[i].less) {
        value -= u_num(box, sizes[i].less) + u_num(box, sizes[i].also);
      }
      return zxv_number(round(value));
    }
  }
  return zxv_undefined();
}

static zx_value element_rect(zx_value unused, zx_value args) {
  (void)unused;
  zx_value box = element_box(u_at(args, 0));
  int found = u_is_object(box);
  double x = found ? u_num(box, "x") : 0, y = found ? u_num(box, "y") : 0,
         width = found ? u_num(box, "width") : 0,
         height = found ? u_num(box, "height") : 0;
  return zxv_record("x", zxv_number(x), "y", zxv_number(y), "width", zxv_number(width),
                    "height", zxv_number(height), "top", zxv_number(y), "left",
                    zxv_number(x), "bottom", zxv_number(y + height), "right",
                    zxv_number(x + width));
}

/* The places of HANDLE from the root down, for document order. */
static zx_value element_places(zx_value handle) {
  zx_value out = zxv_array();
  while (u_is_object(handle) && !u_is_object(u_get(handle, "_frame"))) {
    zx_value parent = parent_instance(handle);
    if (!u_is_object(parent)) {
      return zxv_undefined();
    }
    zx_value list = instance_children(parent, 0);
    for (size_t i = 0; i < u_length(list); i++) {
      if (zxv_equal(u_at(list, i), handle)) {
        zxv_method1(out, "unshift", zxv_number(i));
      }
    }
    handle = parent;
  }
  return zxv_record("root", handle, "places", out);
}

static zx_value compare_position(zx_value unused, zx_value args) {
  (void)unused;
  zx_value a = u_at(args, 0), b = u_at(args, 1);
  if (zxv_equal(a, b)) {
    return zxv_number(0);
  }
  zx_value first = element_places(a), second = element_places(b);
  if (!u_is_object(first) || !u_is_object(second) ||
      !zxv_equal(u_get(first, "root"), u_get(second, "root"))) {
    return zxv_number(1);
  }
  first = u_get(first, "places");
  second = u_get(second, "places");
  size_t depth = 0;
  while (depth < u_length(first) && depth < u_length(second) &&
         zxv_equal(u_at(first, depth), u_at(second, depth))) {
    depth++;
  }
  if (depth == u_length(first)) {
    return zxv_number(20);
  }
  if (depth == u_length(second)) {
    return zxv_number(10);
  }
  return zxv_number(
      u_value_number(u_at(first, depth)) < u_value_number(u_at(second, depth)) ? 4 : 2);
}

static zx_value element_contains(zx_value unused, zx_value args) {
  double position = u_value_number(compare_position(unused, args));
  return zxv_boolean(position == 0 || position == 20);
}

static zx_value element_root(zx_value unused, zx_value args) {
  (void)unused;
  zx_value document = element_relation(zxv_string("ownerDocument"), args);
  return u_is_object(document) ? document : u_at(args, 0);
}

static zx_value element_has_children(zx_value unused, zx_value args) {
  (void)unused;
  return zxv_boolean(u_length(instance_children(u_at(args, 0), 0)) > 0);
}

static zx_value text_data(zx_value unused, zx_value args) {
  (void)unused;
  zx_value handle = u_at(args, 0), trail = element_trail(u_get(handle, "_parent"));
  zx_value text = u_is_object(trail)
                      ? zxv_get(trail_children(trail), u_get(handle, "_place"))
                      : zxv_undefined();
  return zxv_is_string(text) ? text : zxv_string("");
}

static zx_value text_length(zx_value unused, zx_value args) {
  return zxv_number(zxv_length(text_data(unused, args)));
}

static zx_value text_substring(zx_value unused, zx_value args) {
  zx_value data = text_data(unused, args);
  double offset = u_at_number(args, 1), count = u_at_number(args, 2);
  double length = zxv_length(data);
  if (offset < 0 || offset > length) {
    zx_value message = zxv_concat(
        zxv_string("Failed to execute 'substringData' on 'CharacterData': The offset "),
        zxv_to_string(zxv_number(offset)));
    if (offset < 0) {
      message = u_suffix(message, " is negative.");
    } else {
      message = u_suffix(message, " is greater than the node's length (");
      message = u_suffix(zxv_concat(message, zxv_to_string(zxv_number(length))), ").");
    }
    zxv_throw(zxv_type_error(message));
  }
  return zxv_method2(data, "slice", zxv_number(offset),
                     zxv_number(count < 0 || count > length ? length : offset + count));
}

static zx_value text_connected(zx_value unused, zx_value args) {
  (void)unused;
  zx_value handle = u_at(args, 0), outer = element_trail(u_get(handle, "_parent"));
  return zxv_boolean(
      u_is_object(outer) &&
      zxv_is_string(zxv_get(trail_children(outer), u_get(handle, "_place"))));
}

/* A pointer has at most one capture owner in its mounted surface. */
static zx_value pointer_capture(zx_value action, zx_value args) {
  zx_value handle = u_at(args, 0), trail = element_trail(handle);
  int query = u_is(action, "hasPointerCapture");
  if (!u_is_object(trail)) {
    return query ? zxv_boolean(0) : zxv_undefined();
  }
  zx_value frame = u_get(u_get(trail, "root"), "frame");
  zx_value owners = u_get(frame, "pointerCaptures"), id = zxv_to_string(u_at(args, 1));
  if (u_is(action, "setPointerCapture")) {
    if (!u_is_object(owners)) {
      owners = zxv_object();
      u_set(frame, "pointerCaptures", owners);
    }
    zxv_set(owners, id, handle);
    u_set(handle, "_captures", owners);
  } else {
    int held = u_is_object(owners) && zxv_equal(zxv_get(owners, id), handle);
    if (query) {
      return zxv_boolean(held);
    }
    if (held) {
      zxv_delete_property(owners, id);
    }
  }
  return zxv_undefined();
}

static void define_getter(zx_value prototype, zx_value key, zx_value get) {
  zxv_define_property(prototype, key,
                      zxv_record("get", get, "enumerable", zxv_boolean(1),
                                 "configurable", zxv_boolean(1)));
}

static int same_element(zx_value node, zx_value wanted) {
  zx_value attrs = u_get(node, "props");
  if (zxv_is_string(wanted)) {
    /* The host knows a focused element by its id, or by the name it gave it. */
    return zxv_equal(u_get(attrs, "id"), wanted) ||
           zxv_equal(u_get(node, "place"), wanted);
  }
  while (u_is_object(attrs) && !zxv_equal(attrs, wanted)) {
    attrs = u_get(attrs, "_from");
  }
  return u_is_object(attrs);
}

static int holds_element(zx_value content, zx_value wanted) {
  zx_value nodes = zxv_array();
  push_children(nodes, content);
  for (size_t i = 0; i < u_length(nodes); i++) {
    zx_value node = u_at(nodes, i);
    if (!zxv_is_string(node) && (same_element(node, wanted) ||
                                 holds_element(u_get(node, "children"), wanted))) {
      return 1;
    }
  }
  return 0;
}

/* The public instance of the element with the attributes WANTED among NODES, the
 * children of PARENT. What a control paints with counts as the control. */
static zx_value instance_of(zx_value parent, zx_value nodes, zx_value wanted) {
  for (size_t i = 0; i < u_length(nodes); i++) {
    zx_value node = u_at(nodes, i);
    if (zxv_is_string(node)) {
      continue;
    }
    if (root_node(node)) {
      zx_value found = instance_of(parent, node_children(node), wanted);
      if (u_is_object(found)) {
        return found;
      }
    } else if (same_element(node, wanted) ||
               (zxv_truth(u_get(u_get(node, "props"), "_rnLeaf")) &&
                holds_element(u_get(node, "children"), wanted))) {
      return child_instance(parent, nodes, i);
    } else {
      zx_value list = node_children(node);
      if (u_length(list)) {
        zx_value found = instance_of(child_instance(parent, nodes, i), list, wanted);
        if (u_is_object(found)) {
          return found;
        }
      }
    }
  }
  return zxv_null();
}

/* Programs read these seldom, so the view is looked up then. It is the one of the page
 * that the event met, also when the program has drawn another page since. */
static zx_value event_view(zx_value name, zx_value args) {
  zx_value views = u_get(u_at(args, 0), "_views");
  if (!u_is_object(views)) {
    return zxv_null();
  }
  zx_value found = zxv_get(views, name);
  if (!u_is_undefined(found)) {
    return found;
  }
  zx_value wanted = u_get(views, u_is(name, "target") ? "hit" : "own"),
           pages = u_get(views, "pages");
  found = zxv_null();
  for (size_t i = 0;
       i < u_length(pages) && !u_is_object(found) && !u_is_undefined(wanted); i++) {
    zx_value page = u_at(pages, i), top = zxv_array();
    push_children(top, u_at(page, 1));
    found = instance_of(document_element(u_at(page, 0)), top, wanted);
  }
  if (u_is_null(found) && u_is(name, "target")) {
    found = event_view(zxv_string("currentTarget"), args);
  }
  zxv_set(views, name, found);
  return found;
}

static zx_value node_handle(zx_value ref);

/* The host of React Native names the view of an event by its number. */
static zx_value event_number(zx_value event, zx_value args) {
  (void)args;
  return node_handle(event_view(zxv_string("target"), zxv_list(event)));
}

static void event_views(zx_value event, zx_value hit, zx_value own) {
  zx_value roots = u_get(layout_requests, "roots"), pages = zxv_array();
  for (size_t i = 0; i < u_length(roots); i++) {
    zx_value frame = u_at(roots, i);
    u_push(pages, zxv_list(frame, page_view(frame)));
  }
  zxv_define_property(event, zxv_string("_views"),
                      zxv_record("value",
                                 zxv_record("hit", hit, "own", own, "pages", pages),
                                 "configurable", zxv_boolean(1)));
  zx_value data = u_get(event, "nativeEvent");
  if (u_is_object(data) && !zxv_is_number(u_get(data, "target"))) {
    define_getter(data, zxv_string("target"), zxv_bind(event_number, event));
  }
}

/* A bound function has to be named where it is bound. */
#define element_getter(prototype, name, fn)                                            \
  define_getter(                                                                       \
      (prototype), zxv_string(name),                                                   \
      zxv_bind_receiver(fn, zxv_string(name), zxv_string(name), zxv_number(0)))
#define element_method(prototype, name, fn)                                            \
  u_set((prototype), name,                                                             \
        zxv_bind_receiver(fn, zxv_undefined(), zxv_string(name), zxv_number(0)))

static void install_elements(void) {
  static const char *const relations[] = {"parentNode",
                                          "parentElement",
                                          "ownerDocument",
                                          "nextSibling",
                                          "previousSibling",
                                          "nextElementSibling",
                                          "previousElementSibling",
                                          "childNodes",
                                          "children",
                                          "childElementCount",
                                          "firstChild",
                                          "lastChild",
                                          "firstElementChild",
                                          "lastElementChild"};
  static const char *const facts[] = {"nodeName",    "tagName",   "nodeType",
                                      "isConnected", "nodeValue", "textContent"};
  static const char *const sizes[] = {
      "offsetWidth", "offsetHeight", "offsetLeft",  "offsetTop",    "offsetParent",
      "clientLeft",  "clientTop",    "clientWidth", "clientHeight", "scrollLeft",
      "scrollTop",   "scrollWidth",  "scrollHeight"};
  mounted_ids = zxv_object();
  element_prototype = zxv_object();
  text_prototype = zxv_object();
  document_prototype = zxv_record("nodeName", zxv_string("#document"), "nodeType",
                                  zxv_number(9), "nodeValue", zxv_null());
  for (size_t i = 0; i < u_count(relations); i++) {
    element_getter(element_prototype, relations[i], element_relation);
  }
  for (size_t i = 0; i < u_count(facts); i++) {
    element_getter(element_prototype, facts[i], element_fact);
  }
  for (size_t i = 0; i < u_count(sizes); i++) {
    element_getter(element_prototype, sizes[i], element_size);
  }
  element_method(element_prototype, "getBoundingClientRect", element_rect);
  element_method(element_prototype, "compareDocumentPosition", compare_position);
  element_method(element_prototype, "contains", element_contains);
  element_method(element_prototype, "getRootNode", element_root);
  element_method(element_prototype, "hasChildNodes", element_has_children);
  static const char *const capture[] = {"hasPointerCapture", "setPointerCapture",
                                        "releasePointerCapture"};
  for (size_t i = 0; i < u_count(capture); i++) {
    zx_value name = zxv_string(capture[i]);
    zxv_set(element_prototype, name,
            zxv_bind_receiver(pointer_capture, name, name, zxv_number(1)));
  }
  u_set(element_prototype, "id", zxv_string(""));
  u_set(text_prototype, "nodeName", zxv_string("#text"));
  u_number(text_prototype, "nodeType", 3);
  static const char *const near[] = {
      "parentNode",      "parentElement",      "ownerDocument",          "nextSibling",
      "previousSibling", "nextElementSibling", "previousElementSibling", "childNodes",
      "firstChild",      "lastChild"};
  element_getter(text_prototype, "length", text_length);
  element_getter(text_prototype, "isConnected", text_connected);
  element_method(text_prototype, "substringData", text_substring);
  element_method(text_prototype, "compareDocumentPosition", compare_position);
  element_method(text_prototype, "contains", element_contains);
  element_method(text_prototype, "getRootNode", element_root);
  element_method(text_prototype, "hasChildNodes", element_has_children);
  for (size_t i = 0; i < u_count(near); i++) {
    element_getter(text_prototype, near[i], element_relation);
  }
  static const char *const words[] = {"data", "nodeValue", "textContent"};
  for (size_t i = 0; i < u_count(words); i++) {
    element_getter(text_prototype, words[i], text_data);
  }
}
