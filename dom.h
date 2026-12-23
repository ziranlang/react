/* A DOM root reuses the hook frames of the ZX adapter. Host elements, arrays
 * and portals also have frames so keys are local to each sibling list. Build
 * the tree before mutating the document: a suspended branch has no DOM work. */
static int missing(zx_value value) {
  return u_is_undefined(value) || u_is_null(value);
}

static void require_container(zx_value container) {
  if (u_is_object(container)) {
    double kind = u_num(container, "nodeType");
    if (kind == 1 || kind == 11) {
      return;
    }
  }
  zxv_throw(zxv_string("Expected an element or document fragment container"));
}

zx_value react_portal(zx_value children, zx_value container, zx_value key) {
  require_container(container);
  zx_value portal = zxv_object();
  u_set(portal, "container", container);
  u_set(portal, "key", key);
  u_set(portal, "children", children);
  return portal;
}

static void dom_children(zx_value content);
static int event_name(zx_value key);

/* JSX binds dynamic attributes to functions. Read them once per render so the
 * attribute pass compares values. Handlers, refs and actions stay functions. */
static zx_value host_props(zx_value source) {
  zx_value props = zxv_object(), keys = zxv_keys(source);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(source, key);
    if (!event_name(key) && !u_is(key, "ref") && !u_is(key, "action") &&
        !u_is(key, "formAction") && !u_is(key, "children")) {
      value = u_eval(value);
    }
    zxv_set(props, key, value);
  }
  return props;
}

static void dom_child(zx_value node) {
  if (u_is_function(node)) {
    node = zxv_call0(node);
  }
  if (missing(node) || u_is(zxv_typeof(node), "boolean")) {
    u_number(active, "ordinal", u_num(active, "ordinal") + 1);
    return;
  }
  if (zxv_is_string(node) || zxv_is_number(node)) {
    zx_value frame = mount_child(zxv_string("#text"), zxv_undefined(), zxv_null());
    u_set(frame, "text", zxv_to_string(node));
    return;
  }
  zx_value key = zxv_null(), type = zxv_string("#fragment"), props = zxv_undefined();
  zx_value children = node;
  if (!zxv_is_array(node)) {
    if (!u_is_object(node)) {
      zxv_throw(zxv_string("Invalid DOM child"));
    }
    key = u_get(node, "key");
    if (u_is_object(u_get(node, "component"))) {
      draw_component(u_get(node, "component"), u_get(node, "props"), key);
      return;
    }
    children = u_get(node, "children");
    type = u_get(node, "container");
    if (u_is_undefined(type)) {
      type = u_get(node, "tag");
      props = u_get(node, "props");
      if (!valid_element(node)) {
        zxv_throw(zxv_string("Invalid DOM element"));
      }
      if (missing(key)) {
        key = u_get(props, "key");
      }
      if (u_is_function(type)) {
        zx_value input = zxv_object();
        copy_props(input, props, key);
        if (u_length(children) && u_is_undefined(u_get(node, "type"))) {
          u_set(input, "children",
                u_length(children) == 1 ? u_at(children, 0) : children);
        }
        draw(mount_child(type, type, key), input, input, 0);
        return;
      }
      if (!u_length(children) && !u_is_undefined(u_get(props, "children"))) {
        children = u_get(props, "children");
      }
      props = host_props(props);
      if (!missing(u_get(props, "dangerouslySetInnerHTML"))) {
        if (u_length(children)) {
          zxv_throw(zxv_error(zxv_string("Can only set one of `children` or "
                                         "`props.dangerouslySetInnerHTML`.")));
        }
        children = zxv_undefined();
      }
    }
  }
  zx_value parent = active, frame = mount_child(type, zxv_undefined(), key);
  if (u_is_object(type)) {
    u_set(frame, "container", type);
  }
  u_set(frame, "props", props);
  u_set(frame, "next", zxv_object());
  u_set(frame, "order", zxv_array());
  u_number(frame, "ordinal", 0);
  u_number(frame, "cursor", 0);
  active = frame;
  dom_children(children);
  active = parent;
  finish_children(frame);
}

static void dom_children(zx_value content) {
  if (zxv_is_array(content)) {
    unsigned path = tree_path;
    zx_value overflow = tree_overflow;
    size_t length = u_length(content);
    for (size_t i = 0; i < length; i++) {
      if (length > 1) {
        tree_fork((unsigned)length, (unsigned)i);
      }
      dom_child(u_at(content, i));
      tree_path = path;
      tree_overflow = overflow;
    }
  } else {
    dom_child(content);
  }
}

static zx_value dom_render_children(zx_value root, zx_value args) {
  (void)root;
  dom_children(u_at(args, 0));
  return zxv_undefined();
}

#include "dom_names.h"
#include "dom_resources.h"
#include "dom_forms.h"
#include "dom_events.h"
#include "dom_props.h"

static void detach_ref(zx_value frame) {
  zx_value ref = u_get(frame, "attached"), stop = u_get(frame, "detach");
  if (u_is_function(stop)) {
    zxv_call0(stop);
  } else if (u_is_function(ref)) {
    zxv_call1(ref, zxv_null());
  } else if (u_is_object(ref) &&
             zxv_equal(u_get(ref, "current"), u_get(frame, "node"))) {
    u_set(ref, "current", zxv_null());
  }
  u_set(frame, "attached", zxv_undefined());
  u_set(frame, "detach", zxv_undefined());
}

static zx_value dom_release(zx_value root, zx_value args) {
  (void)root;
  zx_value frame = u_at(args, 0), node = u_get(frame, "node");
  if (!missing(node)) {
    detach_ref(frame);
    zxv_method0(node, "remove");
  }
  if (!missing(u_get(frame, "container"))) {
    dom_unlisten(frame);
    u_set(frame, "container", zxv_undefined());
    u_set(frame, "listener", zxv_undefined());
  }
  u_set(frame, "children", zxv_undefined());
  u_set(frame, "next", zxv_undefined());
  u_set(frame, "order", zxv_undefined());
  u_set(frame, "node", zxv_undefined());
  return zxv_undefined();
}

static void attach_refs(zx_value refs) {
  for (size_t i = 0; i < u_length(refs); i++) {
    zx_value frame = u_at(refs, i), node = u_get(frame, "node");
    zx_value ref = u_get(u_get(frame, "props"), "ref");
    u_set(frame, "attached", ref);
    if (u_is_function(ref)) {
      u_set(frame, "detach", zxv_call1(ref, node));
    } else {
      u_set(ref, "current", node);
    }
  }
}

/* Claim matching server nodes in document order before the regular placement
 * pass attaches handlers and refs. Components and fragments share the same
 * sibling cursor. A portal never owns existing nodes in its target. */
static zx_value claim_children(zx_value frame, zx_value parent, zx_value cursor,
                               int svg) {
  zx_value order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    zx_value child = u_at(order, i), type = u_get(child, "type");
    if (!missing(u_get(child, "container"))) {
      continue;
    }
    if (!zxv_is_string(type) || u_is(type, "#fragment")) {
      cursor = claim_children(child, parent, cursor, svg);
      continue;
    }
    while (!missing(cursor) && u_num(cursor, "nodeType") == 8) {
      zx_value next = u_get(cursor, "nextSibling");
      zxv_method1(parent, "removeChild", cursor);
      cursor = next;
    }
    if (missing(cursor)) {
      break;
    }
    zx_value next = u_get(cursor, "nextSibling");
    int text = u_is(type, "#text"), vector = svg || u_is(type, "svg");
    if (text ? u_num(cursor, "nodeType") == 3
             : zxv_equal(type, u_get(cursor, "localName")) &&
                   vector == u_is(u_get(cursor, "namespaceURI"),
                                  "http://www.w3.org/2000/svg")) {
      u_set(child, "node", cursor);
      if (!text) {
        zx_value rest = claim_children(child, cursor, u_get(cursor, "firstChild"),
                                       vector && !u_is(type, "foreignObject"));
        while (!missing(rest)) {
          zx_value after = u_get(rest, "nextSibling");
          zxv_method1(cursor, "removeChild", rest);
          rest = after;
        }
      }
    } else {
      zxv_method1(parent, "removeChild", cursor);
    }
    cursor = next;
  }
  return cursor;
}

/* A hidden Activity keeps its nodes. Only its topmost host nodes are hidden, so
 * the styles inside the subtree stay untouched. */
static int hidden_content(zx_value frame) {
  for (frame = u_get(frame, "parent"); u_is_object(frame);
       frame = u_get(frame, "parent")) {
    if (zxv_truth(u_get(frame, "hidden"))) {
      return 1;
    }
    zx_value type = u_get(frame, "type");
    if (zxv_is_string(type) && !u_is(type, "#fragment")) {
      return 0;
    }
  }
  return 0;
}

static void dom_visibility(zx_value frame, zx_value node) {
  int hidden = hidden_content(frame);
  if (hidden) {
    zxv_method3(u_get(node, "style"), "setProperty", zxv_string("display"),
                zxv_string("none"), zxv_string("important"));
  } else if (zxv_truth(u_get(frame, "concealed"))) {
    zxv_method1(u_get(node, "style"), "removeProperty", zxv_string("display"));
    set_attribute(frame, zxv_string("style"), u_get(u_get(frame, "props"), "style"));
  }
  u_set(frame, "concealed", zxv_boolean(hidden));
}

/* Insert only new or moved nodes. Carry the next physical sibling across
 * fragments and components. A portal owns only the nodes it inserted. */
static zx_value place_children(zx_value frame, zx_value parent, zx_value before,
                               int svg) {
  zx_value order = u_get(frame, "order"), root = u_get(frame, "dom");
  for (size_t i = u_length(order); i > 0; i--) {
    zx_value child = u_at(order, i - 1), type = u_get(child, "type");
    zx_value target = u_get(child, "container");
    if (!missing(target)) {
      zx_value portals = u_get(root, "portals"), anchor = zxv_null();
      for (size_t j = u_length(portals); j > 0; j--) {
        zx_value sibling = u_at(portals, j - 1);
        if (zxv_equal(u_get(sibling, "container"), target)) {
          anchor = u_get(sibling, "first");
          break;
        }
      }
      u_set(child, "first", place_children(child, target, anchor, 0));
      u_push(portals, child);
      continue;
    }
    if (!zxv_is_string(type) || u_is(type, "#fragment")) {
      before = place_children(child, parent, before, svg);
      continue;
    }
    zx_value node = u_get(child, "node"), document = u_get(parent, "ownerDocument");
    int text = u_is(type, "#text"), vector = svg || u_is(type, "svg");
    if (missing(node)) {
      if (text) {
        node = zxv_method1(document, "createTextNode", u_get(child, "text"));
      } else if (vector) {
        node = zxv_method2(document, "createElementNS",
                           zxv_string("http://www.w3.org/2000/svg"), type);
      } else {
        node = zxv_method1(document, "createElement", type);
      }
      u_set(child, "node", node);
    }
    if (text) {
      zx_value content = hidden_content(child) ? zxv_string("") : u_get(child, "text");
      if (!zxv_equal(u_get(node, "textContent"), content)) {
        u_set(node, "textContent", content);
      }
    } else {
      dom_attributes(child);
      place_children(child, node, zxv_null(), vector && !u_is(type, "foreignObject"));
      dom_control(child);
      dom_visibility(child, node);
      zx_value ref = u_get(u_get(child, "props"), "ref");
      if (!zxv_equal(ref, u_get(child, "attached"))) {
        detach_ref(child);
        if (!missing(ref)) {
          u_push(u_get(root, "refs"), child);
        }
      }
    }
    if (!zxv_equal(u_get(node, "parentNode"), parent) ||
        !zxv_equal(u_get(node, "nextSibling"), before)) {
      zxv_method2(parent, "insertBefore", node, before);
    }
    before = node;
  }
  return before;
}

static zx_value dom_content(zx_value root, zx_value args) {
  (void)args;
  return u_get(root, "content");
}

static zx_value dom_commit(zx_value root, zx_value args) {
  (void)args;
  wake_settled(root);
  for (unsigned pass = 0; pass < 25; pass++) {
    tree_reset();
    draw(root, zxv_undefined(), zxv_undefined(), 1);
    commit(root, "insertion");
    zx_value container = u_get(root, "container");
    if (!zxv_truth(u_get(root, "started"))) {
      if (zxv_truth(u_get(root, "hydrate"))) {
        zx_value rest =
            claim_children(root, container, u_get(container, "firstChild"), 0);
        while (!missing(rest)) {
          zx_value next = u_get(rest, "nextSibling");
          zxv_method1(container, "removeChild", rest);
          rest = next;
        }
      } else {
        u_set(container, "textContent", zxv_string(""));
      }
      u_set(root, "started", zxv_boolean(1));
    }
    u_set(root, "refs", zxv_array());
    u_set(root, "portals", zxv_array());
    u_set(root, "events", zxv_object());
    place_children(root, container, zxv_null(), 0);
    dom_listen(root);
    zx_value portals = u_get(root, "portals");
    for (size_t i = 0; i < u_length(portals); i++) {
      dom_listen(u_at(portals, i));
    }
    attach_refs(u_get(root, "refs"));
    u_set(root, "refs", zxv_undefined());
    u_set(root, "portals", zxv_undefined());
    commit(root, "layout");
    flush_removed_effects(root);
    commit(root, "passive");
    if (!zxv_truth(u_get(root, "dirty"))) {
      return zxv_undefined();
    }
  }
  zxv_throw(zxv_string("Too many updates during DOM commit"));
  return zxv_undefined();
}

static void render_dom(zx_value root) {
  zx_value parent = active;
  u_set(root, "busy", zxv_boolean(1));
  zx_value result = zxv_protect(zxv_bind(dom_commit, root));
  u_set(root, "busy", zxv_boolean(0));
  active = parent;
  if (!zxv_truth(u_at(result, 0))) {
    zxv_throw(u_at(result, 1));
  }
}

static zx_value dom_flush(zx_value root, zx_value args) {
  (void)args;
  u_set(root, "queued", zxv_boolean(0));
  if (!zxv_truth(u_get(root, "closed")) && zxv_truth(u_get(root, "dirty"))) {
    render_dom(root);
  }
  return zxv_undefined();
}

/* Collect roots touched by this callback, even if an earlier update already
 * queued their microtask. Never keep roots alive after the callback exits. */
static zx_value sync_roots;

zx_value react_flush_sync(zx_value callback) {
  zx_value previous = sync_roots;
  zx_value roots = zxv_array();
  sync_roots = roots;
  zx_value result = zxv_protect(callback);
  sync_roots = previous;
  for (size_t i = 0; i < u_length(roots); i++) {
    zx_value root = u_at(roots, i);
    if (!zxv_truth(u_get(root, "closed")) && zxv_truth(u_get(root, "dirty"))) {
      render_dom(root);
    }
  }
  if (!zxv_truth(u_at(result, 0))) {
    zxv_throw(u_at(result, 1));
  }
  return u_at(result, 1);
}

static zx_value dom_schedule(zx_value root, zx_value args) {
  (void)args;
  if (zxv_truth(u_get(root, "busy")) || zxv_truth(u_get(root, "closed"))) {
    return zxv_undefined();
  }
  join_roots(sync_roots, root);
  join_roots(act_roots, root);
  if (!zxv_truth(u_get(root, "queued"))) {
    u_set(root, "queued", zxv_boolean(1));
    zx_value document = u_get(u_get(root, "container"), "ownerDocument");
    zxv_method1(u_get(document, "defaultView"), "queueMicrotask",
                zxv_bind(dom_flush, root));
  }
  return zxv_undefined();
}

static zx_value dom_advance(zx_value root, zx_value args) {
  (void)args;
  u_set(root, "deferred", zxv_boolean(0));
  if (!zxv_truth(u_get(root, "closed")) && u_length(u_get(root, "work"))) {
    advance(zxv_record("root", root), zxv_undefined());
  }
  return zxv_undefined();
}

/* Transition work waits for a later task, so urgent updates render first. */
static zx_value dom_defer(zx_value root, zx_value args) {
  (void)args;
  join_roots(act_roots, root);
  if (!zxv_truth(u_get(root, "deferred"))) {
    u_set(root, "deferred", zxv_boolean(1));
    zx_value document = u_get(u_get(root, "container"), "ownerDocument");
    zxv_method2(u_get(document, "defaultView"), "setTimeout",
                zxv_bind(dom_advance, root), zxv_number(0));
  }
  return zxv_undefined();
}

/* Run what is ready now. The result tells an act scope whether to look again. */
static zx_value dom_settle(zx_value root, zx_value args) {
  (void)args;
  int worked = 0;
  if (!zxv_truth(u_get(root, "closed"))) {
    if (u_length(u_get(root, "work"))) {
      dom_advance(root, zxv_undefined());
      worked = 1;
    }
    if (zxv_truth(u_get(root, "dirty"))) {
      render_dom(root);
      worked = 1;
    }
  }
  return zxv_boolean(worked);
}

static zx_value dom_render(zx_value root, zx_value args) {
  if (zxv_truth(u_get(root, "closed"))) {
    zxv_throw(zxv_string("Cannot update an unmounted root"));
  }
  u_set(root, "content", u_at(args, 0));
  render_dom(root);
  return zxv_undefined();
}

static zx_value dom_unmount(zx_value root, zx_value args) {
  (void)args;
  if (!zxv_truth(u_get(root, "closed"))) {
    u_set(root, "closed", zxv_boolean(1));
    dispose(root);
    flush_removed_effects(root);
    u_set(root, "waiting", zxv_undefined());
    u_set(root, "content", zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value dom_root(zx_value container, int hydrate, zx_value content) {
  require_container(container);
  zx_value root = instance(zxv_undefined()), api = zxv_object();
  /* Keep the DOM renderer reachable only through the client entry point.
     ZX view bindings share the hook lifecycle without linking DOM services. */
  u_set(root, "dom", root);
  u_set(root, "schedule", zxv_bind(dom_schedule, root));
  u_set(root, "defer", zxv_bind(dom_defer, root));
  u_set(root, "settle", zxv_bind(dom_settle, root));
  u_set(root, "release", zxv_bind(dom_release, root));
  u_set(root, "renderChildren", zxv_bind(dom_render_children, root));
  u_set(root, "container", container);
  u_set(root, "render", zxv_bind(dom_content, root));
  u_set(api, "render", zxv_bind(dom_render, root));
  u_set(api, "unmount", zxv_bind(dom_unmount, root));
  if (hydrate) {
    u_set(root, "hydrate", zxv_boolean(1));
    u_set(root, "treeIds", zxv_boolean(1));
    u_set(root, "content", content);
    render_dom(root);
  }
  return api;
}

zx_value react_dom_root(zx_value container) {
  return dom_root(container, 0, zxv_undefined());
}

zx_value react_hydrate_root(zx_value container, zx_value content) {
  return dom_root(container, 1, content);
}
