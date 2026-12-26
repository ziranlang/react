#include "../ui/components.h"
#include "later.h"

#include <stdlib.h>
#include <string.h>

/* A root is a ZX child binding. The UI host evaluates it on refresh. Each
 * mounted instance owns its hooks, never the view or process as a whole. */
static zx_value active;
/* A frame with no mounted children needs no private key table. Only mount_child
 * writes to a table, replacing this marker before inserting the first key. */
static zx_value empty_children;
static unsigned next_id, next_serial;

#include "effects.h"
#include "tree_ids.h"

static int same_value(zx_value a, zx_value b) {
  if (zxv_is_number(a) && zxv_is_number(b)) {
    double x = zxv_as_number(a), y = zxv_as_number(b);
    if (x == 0 && y == 0) {
      return 1.0 / x == 1.0 / y;
    }
    return x == y || (x != x && y != y);
  }
  return zxv_equal(a, b);
}

static zx_value instance(zx_value render) {
  if (!u_is_object(empty_children)) {
    empty_children = zxv_object();
  }
  return zxv_record("render", render, "hooks", zxv_array(), "children", empty_children,
                    "cursor", zxv_number(0));
}

/* Where the view renderer stands inside the active component: a path of child
 * positions. Empty children and host elements count, so a sibling that comes or
 * goes does not move the state of the others. Positions stay plain integers from
 * `first` up to `depth`, after the text in `base`, and become text only when a
 * component mounts. */
#define PLACE_DEPTH 1024
static int place_path[PLACE_DEPTH];
static int place_first, place_depth;
static zx_value place_base;

static zx_value place_text(int end) {
  zx_value text = place_base;
  for (int i = place_first; i < end; i++) {
    text = u_number_suffix(text, place_path[i], ".");
  }
  return text;
}

static void enter_place(zx_value base) {
  place_base = base;
  place_first = place_depth;
}

static int no_key(zx_value key) {
  return u_is_undefined(key) || u_is_null(key);
}

/* A key replaces the position within its sibling group. Its length keeps any text
 * in it from reading as part of a longer path. */
static zx_value named_place(zx_value key) {
  if (no_key(key)) {
    return place_text(place_depth);
  }
  key = zxv_to_string(key);
  int end = place_depth > place_first ? place_depth - 1 : place_depth;
  zx_value mark = zxv_concat(place_text(end), zxv_string("$"));
  return zxv_concat(u_number_suffix(mark, zxv_length(key), ":"), key);
}

/* The list, and the place in it, that the view renderer is filling. */
static zx_value list_filled;
static size_t list_place;

static zx_value mount_child(zx_value type, zx_value render, zx_value key);
static zx_value draw(zx_value frame, zx_value props, zx_value source, int root);
static int valid_element(zx_value node);
static zx_value copy_props(zx_value props, zx_value source, zx_value key);
static void finish_children(zx_value frame);
static zx_value snapshot_children(zx_value child);
static zx_value draw_component(zx_value descriptor, zx_value props, zx_value key);

static zx_value element_key(zx_value node) {
  zx_value key = u_get(node, "key");
  return u_eval(no_key(key) ? u_get(u_get(node, "props"), "key") : key);
}

/* Children of a keyed group belong to its own frame, so a new key remounts them. */
static zx_value snapshot_group(zx_value node) {
  zx_value parent = active, base = place_base;
  int first = place_first;
  zx_value frame =
      mount_child(zxv_string("#fragment"), zxv_undefined(), element_key(node));
  enter_place(zxv_string(""));
  u_set(frame, "next", empty_children);
  active = frame;
  zx_value view = snapshot_children(u_get(node, "children"));
  active = parent;
  place_base = base;
  place_first = first;
  finish_children(frame);
  return view;
}

/* An element created with a component type renders as that component. */
static zx_value snapshot_component(zx_value node) {
  zx_value type = u_get(node, "tag"), key = element_key(node);
  zx_value props = zxv_object(), children = u_get(node, "children");
  copy_props(props, u_get(node, "props"), key);
  if (u_length(children) && u_is_undefined(u_get(props, "children"))) {
    u_set(props, "children", u_length(children) == 1 ? u_at(children, 0) : children);
  }
  return draw(mount_child(type, type, key), props, node, 0);
}

#include "styles.h"
#include "view_props.h"

static zx_value snapshot_list(zx_value children) {
  zx_value result = zxv_array(), outer = place_base;
  int outer_first = place_first, outer_depth = place_depth, slot = place_depth;
  if (slot == PLACE_DEPTH) {
    /* A full path moves into the text, and its last slot serves this group. */
    place_base = place_text(slot);
    place_first = --slot;
  }
  zx_value base = place_base;
  int first = place_first;
  place_depth = slot + 1;
  for (size_t i = 0; i < (size_t)zxv_length(children); i++) {
    place_path[slot] = (int)i;
    list_filled = result;
    list_place = i;
    u_push(result, snapshot_children(u_at(children, i)));
    place_base = base;
    place_first = first;
  }
  place_base = outer;
  place_first = outer_first;
  place_depth = outer_depth;
  return result;
}

/* A lazy child belongs to the last call of its component. While that call still
 * stands, its children do too, in the order in which they were resolved. */
static zx_value lazy_child(zx_value child) {
  zx_value frame = active;
  while (u_is(u_get(frame, "type"), "#fragment")) {
    frame = u_get(frame, "parent");
  }
  zx_value known = u_get(frame, "lazy");
  if (u_is_null(known)) {
    known = zxv_array();
    u_set(frame, "lazy", known);
  } else if (!zxv_is_array(known)) {
    return zxv_call0(child);
  }
  if (zxv_truth(u_get(frame, "kept"))) {
    double at = zxv_as_number(u_get(frame, "lazyAt"));
    u_number(frame, "lazyAt", at + 1);
    return u_at(known, (size_t)at);
  }
  child = zxv_call0(child);
  u_push(known, child);
  return child;
}

/* Tells one mounted component from the next in its place. */
static double serial_of(zx_value frame) {
  double serial = u_num(frame, "serial");
  if (!serial) {
    serial = ++next_serial;
    u_number(frame, "serial", serial);
  }
  return serial;
}

/* The outer elements of a component carry its number, so the host starts them afresh
 * when another component takes the place. A component inside has marked its own. */
static void mark_mounted(zx_value frame, zx_value view) {
  if (zxv_is_array(view)) {
    for (size_t i = 0; i < u_length(view); i++) {
      mark_mounted(frame, u_at(view, i));
    }
  } else if (u_is_object(view) && zxv_is_array(u_get(view, "children")) &&
             u_is_undefined(u_get(view, "mount"))) {
    u_number(view, "mount", serial_of(frame));
  }
}

/* The host keeps the focus, the text and the choice of a control by its name. One
 * without an id is named by its component and its place there. */
static void name_control(zx_value result, zx_value tag, zx_value props, zx_value key) {
  static const char *const controls[] = {"input",    "button", "select",
                                         "textarea", "dialog", "a"};
  size_t i = 0, count = sizeof controls / sizeof *controls;
  while (i < count && !u_is(tag, controls[i])) {
    i++;
  }
  if (i == count && no_key(u_get(props, "tabIndex"))) {
    return;
  }
  zx_value name = u_number_suffix(zxv_string("ziran-react-"), serial_of(active), "-");
  u_set(result, "place", zxv_concat(name, named_place(key)));
}

/* An intrinsic TSX child is a lazy binding. Resolve children in the owning
 * render before memoizing its result, leaving event callbacks in props intact. */
static zx_value snapshot_children(zx_value child) {
  if (u_is_function(child)) {
    child = lazy_child(child);
    /* A TSX binding can return an already resolved memo component. Its
     * children must stay owned by that component, including hook slots. */
    if (u_is_object(child) && zxv_equal(child, u_get(active, "memoView"))) {
      u_set(active, "memoView", zxv_undefined());
      return child;
    }
  }
  if (zxv_is_array(child)) {
    return snapshot_list(child);
  }
  if (u_is_object(child) && zxv_is_array(u_get(child, "children"))) {
    if (u_is_object(u_get(child, "component"))) {
      return draw_component(u_get(child, "component"), u_get(child, "props"),
                            u_get(child, "key"));
    }
    zx_value tag = u_get(child, "tag");
    if (u_is(tag, "#fragment") && valid_element(child)) {
      return snapshot_group(child);
    }
    if (u_is_function(tag) && valid_element(child)) {
      return snapshot_component(child);
    }
    zx_value own = element_key(child), base = place_base, result = zxv_object();
    int first = place_first;
    name_control(result, tag, u_get(child, "props"), own);
    zx_value keys = zxv_keys(child);
    for (size_t i = 0; i < (size_t)zxv_length(keys); i++) {
      zx_value key = u_at(keys, i), value = zxv_get(child, key);
      if (u_is(key, "children")) {
        /* A leaf needs its own control name but has no descendant paths to
         * build. Keep the snapshot independent of the source child array. */
        if (zxv_value_type(value) == ZXV_ARRAY && !zxv_length(value)) {
          value = zxv_array();
        } else {
          if (!no_key(own) || !u_is(tag, "div")) {
            zx_value name = zxv_is_string(tag) ? tag : zxv_string("#");
            enter_place(zxv_concat(named_place(own), name));
          }
          value = snapshot_children(value);
        }
      } else if (u_is(key, "props")) {
        value = view_props(tag, value);
      }
      zxv_set(result, key, value);
    }
    place_base = base;
    place_first = first;
    return result;
  }
  return child;
}

/* As in React, a component is called again only for its own state, a context it
 * reads or a new element. Otherwise its last output stands, and only the changed
 * components below it are drawn. Boundaries draw their children themselves. */
static int output_stands(zx_value frame, zx_value source) {
  return zxv_truth(u_get(frame, "mounted")) && !zxv_truth(u_get(frame, "changed")) &&
         !u_is_object(u_get(frame, "dom")) &&
         !zxv_truth(u_get(frame, "boundaryDraws")) &&
         zxv_truth(u_get(frame, "drawn")) && zxv_equal(u_get(frame, "source"), source);
}

/* Every drawing of a component gets a new mark. The host keeps what it made of an
 * element for as long as it finds the same mark. */
static void mark_drawn(zx_value view) {
  if (!u_is_object(view)) {
    return;
  }
  zx_value children = u_get(view, "children");
  if (u_length(children) > 1 || (zxv_is_array(children) && u_length(children) &&
                                 !zxv_is_string(u_at(children, 0)))) {
    u_set(view, "drawn", zxv_array());
  }
}

/* Off while a layout transition compares the views of two commits. */
static int in_place;

static void draw_stirred(zx_value owner, zx_value frame);

static void draw_again(zx_value owner, zx_value child) {
  if (!zxv_truth(u_get(child, "dirty"))) {
    return;
  }
  if (u_is(u_get(child, "type"), "#fragment")) {
    u_set(child, "dirty", zxv_boolean(0));
    draw_stirred(owner, child);
    return;
  }
  active = u_get(child, "parent");
  zx_value view = draw(child, u_get(child, "args"), u_get(child, "source"), 0);
  zx_value list = u_get(child, "list");
  if (zxv_is_array(list)) {
    zxv_set(list, u_get(child, "at"), view);
  } else {
    u_set(owner, "view", view);
  }
}

/* The output of OWNER stands, so only the changed components below FRAME, which is
 * itself or a keyed group in it, are drawn. Each puts its view where the last was. */
static void draw_stirred(zx_value owner, zx_value frame) {
  zx_value stirred = u_get(frame, "stirred");
  u_set(frame, "stirred", zxv_undefined());
  if (u_is_object(stirred)) {
    draw_again(owner, stirred);
  } else if (zxv_truth(stirred)) {
    zx_value children = u_get(frame, "children"), keys = child_keys(children);
    for (size_t i = 0, count = u_length(keys); i < count; i++) {
      draw_again(owner, zxv_get(children, u_at(keys, i)));
    }
  }
}

/* A new child has no previous pass to clear. Roots can be invalidated before
 * their first draw. A failed draw also leaves a mark, so retries reset it. */
static void begin_draw(zx_value frame, int kept, int root) {
  if (root || !u_is_undefined(u_get(frame, "drawn"))) {
    u_set(frame, "stirred", zxv_undefined());
    u_set(frame, "dirty", zxv_boolean(0));
    u_set(frame, "kept", zxv_boolean(kept));
    if (kept) {
      u_number(frame, "lazyAt", 0);
    } else {
      u_number(frame, "cursor", 0);
      u_set(frame, "changed", zxv_boolean(0));
      u_set(frame, "contexts", zxv_undefined());
    }
  }
  u_set(frame, "drawn", zxv_boolean(0));
  u_set(frame, "next", empty_children);
  if (u_is_object(u_get(frame, "dom"))) {
    u_number(frame, "ordinal", 0);
    u_set(frame, "order", zxv_array());
  }
}

static zx_value draw(zx_value frame, zx_value props, zx_value source, int root) {
  int kept = output_stands(frame, source);
  if (kept && !zxv_truth(u_get(frame, "dirty"))) {
    if (!root || zxv_truth(u_get(frame, "resolvedRoot"))) {
      return u_get(frame, "view");
    }
    /* The program around a plain root may read variables that are not state. In a
     * React Native program only state, a context or new properties draw again. */
    kept = 0;
  }
  zx_value parent = root ? zxv_undefined() : active;
  if (kept && in_place) {
    u_set(frame, "dirty", zxv_boolean(0));
    u_set(frame, "drawn", zxv_boolean(0));
    draw_stirred(frame, frame);
    mark_drawn(u_get(frame, "view"));
    u_set(frame, "drawn", zxv_boolean(1));
    active = parent;
    return u_get(frame, "view");
  }
  zx_value base = place_base;
  int first = place_first, depth = place_depth;
  active = frame;
  list_filled = zxv_undefined();
  enter_place(zxv_string(""));
  begin_draw(frame, kept, root);
  zx_value view;
  if (kept) {
    view = u_get(frame, "output");
  } else {
    u_set(frame, "lazy",
          u_is_object(u_get(frame, "dom")) ? zxv_undefined() : zxv_null());
    zx_value render = u_get(frame, "render");
    view = root ? zxv_call0(render) : zxv_call1(render, props);
    u_set(frame, "output", view);
  }
  zx_value dom = u_get(frame, "dom");
  if (u_is_object(dom)) {
    unsigned path = tree_path;
    zx_value overflow = tree_overflow;
    if (u_num(frame, "ids")) {
      tree_fork(1, 0);
    }
    zxv_call1(u_get(dom, "renderChildren"), view);
    tree_path = path;
    tree_overflow = overflow;
    view = zxv_undefined();
  } else if (root && zxv_truth(u_get(frame, "resolvedRoot"))) {
    /* The component resolves its own children and event props. */
    if (u_is_object(view) && u_is_object(u_get(view, "component"))) {
      view = draw_component(u_get(view, "component"), u_get(view, "props"),
                            u_get(view, "key"));
    }
  } else if (!u_is_object(view) || !zxv_equal(view, u_get(frame, "memoView"))) {
    view = snapshot_children(view);
  }
  if (!root) {
    mark_mounted(frame, view);
  }
  if (!u_is_object(dom)) {
    mark_drawn(view);
  }
  u_set(frame, "memoView", zxv_undefined());
  active = parent;
  place_base = base;
  place_first = first;
  place_depth = depth;
  if (zxv_as_number(u_get(frame, "cursor")) != zxv_length(u_get(frame, "hooks"))) {
    zxv_throw(zxv_string("Fewer hooks than the previous render"));
  }
  u_set(frame, "mounted", zxv_boolean(1));
  u_set(frame, "drawn", zxv_boolean(1));
  u_set(frame, "args", props);
  u_set(frame, "source", source);
  u_set(frame, "view", view);
  finish_children(frame);
  return view;
}

static void schedule_frame(zx_value root, zx_value view);
static void wake_settled(zx_value root);

/* Only the native adapter asks for layout snapshots. A scheduled transition
 * belongs to the next committing root, including plain createRoot apps. */
static zx_value layout_queue;

void react_layout_queue(zx_value queue) {
  layout_queue = queue;
}

static int native_pages(void) {
  return u_is_object(layout_queue);
}

static zx_value committed_layout(zx_value frame, zx_value view) {
  if (!u_is_object(layout_queue) || u_is_object(u_get(frame, "dom"))) {
    return view;
  }
  if (!zxv_truth(u_get(frame, "listed"))) {
    /* View references look their parents and children up in these roots. */
    u_set(frame, "listed", zxv_boolean(1));
    u_push(u_get(layout_queue, "roots"), frame);
  }
  zx_value next = u_get(layout_queue, "next"), run = u_get(frame, "layoutRun");
  if (u_is_object(next)) {
    u_set(layout_queue, "next", zxv_undefined());
    u_set(next, "before", u_get(frame, "layoutView"));
    u_number(next, "start", zxv_now());
    run = next;
    u_set(frame, "layoutRun", run);
  }
  if (u_is_object(run)) {
    view = zxv_call2(u_get(layout_queue, "render"), run, view);
    if (zxv_truth(u_get(run, "finished"))) {
      u_set(frame, "layoutRun", zxv_undefined());
    }
  }
  u_set(frame, "layoutView", view);
  return view;
}

static zx_value refresh(zx_value frame, zx_value args) {
  (void)args;
  /* AppRegistry caches the resolved component tree. A resized surface is a
   * new render input even when no hook or property changed. */
  if (zxv_truth(u_get(frame, "resolvedRoot")) &&
      zxv_truth(u_get(zxv_ui_capabilities(), "viewport"))) {
    zx_value size = zxv_viewport(), previous = u_get(frame, "surfaceSize");
    if (!u_is_object(previous) ||
        !zxv_equal(u_get(size, "width"), u_get(previous, "width")) ||
        !zxv_equal(u_get(size, "height"), u_get(previous, "height"))) {
      u_set(frame, "surfaceSize", size);
      u_set(frame, "changed", zxv_boolean(1));
    }
  }
  wake_settled(frame);
  in_place = !u_is_object(layout_queue) || (!u_is_object(u_get(layout_queue, "next")) &&
                                            !u_is_object(u_get(frame, "layoutRun")));
  for (unsigned pass = 0; pass < 25; pass++) {
    zx_value view = draw(frame, zxv_undefined(), zxv_undefined(), 1);
    commit(frame, "insertion");
    commit(frame, "layout");
    flush_removed_effects(frame);
    commit(frame, "passive");
    if (!zxv_truth(u_get(frame, "dirty"))) {
      schedule_frame(frame, view);
      u_number(frame, "counted", updates);
      return committed_layout(frame, view);
    }
  }
  zxv_throw(zxv_string("Too many updates during ZX commit"));
  return zxv_undefined();
}

zx_value react_root(zx_value render) {
  return zxv_bind(refresh, instance(render));
}

/* Registry changes happen outside the tree. Mark the root now, but leave
 * rendering to the host after it has established the surface bounds. */
static zx_value invalidate_surface(zx_value frame, zx_value args) {
  (void)args;
  dirty(frame);
  return zxv_undefined();
}

/* AppRegistry always renders one wrapped component. Its child frame resolves lazy
 * children and adapts event props, so the root must not do that again. */
zx_value react_native_root(zx_value render, zx_value context, zx_value tag) {
  zx_value frame = instance(render);
  u_set(frame, "provider", context);
  u_set(frame, "provided", tag);
  u_set(frame, "resolvedRoot", zxv_boolean(1));
  return zxv_record("refresh", zxv_bind(refresh, frame), "invalidate",
                    zxv_bind(invalidate_surface, frame));
}

static void require_render(void) {
  if (!u_is_object(active)) {
    zxv_throw(zxv_string("Hooks and components require an active ZX render"));
  }
}

static int same_props(zx_value previous, zx_value next, zx_value compare) {
  if (u_is_function(compare)) {
    return zxv_truth(zxv_call2(compare, previous, next));
  }
  if (zxv_equal(previous, next)) {
    return 1;
  }
  zx_value keys = zxv_keys(previous), names = zxv_keys(next);
  size_t count = (size_t)zxv_length(keys);
  if (count != (size_t)zxv_length(names)) {
    return 0;
  }
  for (size_t i = 0; i < count; i++) {
    zx_value key = u_at(keys, i), a = zxv_get(previous, key), b = zxv_get(next, key);
    /* A childless TSX invocation carries an empty ZX child list. */
    if (u_is(key, "children") && zxv_is_array(a) && !u_length(a) && zxv_is_array(b) &&
        !u_length(b)) {
      continue;
    }
    if (!same_value(a, b)) {
      return 0;
    }
    /* A missing property also reads as undefined. Usually the same key is
     * in the same position, even when several optional props are absent. */
    if (u_is_undefined(a) && !zxv_equal(key, u_at(names, i))) {
      size_t j = 0;
      while (j < count && !zxv_equal(key, u_at(names, j))) {
        j++;
      }
      if (j == count) {
        return 0;
      }
    }
  }
  return 1;
}

/* Positional children retain their slots. Keyed siblings can change order.
 * Only children visited this pass survive to the next one. */
static zx_value mount_child(zx_value type, zx_value render, zx_value key) {
  zx_value next = u_get(active, "next"), previous = u_get(active, "children");
  zx_value dom = u_get(active, "dom"), identity;
  int in_dom = u_is_object(dom);
  if (!in_dom) {
    /* Native child positions already come from the snapshot path. */
    identity = named_place(u_eval(key));
  } else {
    double ordinal = u_num(active, "ordinal");
    u_number(active, "ordinal", ordinal + 1);
    key = u_eval(key);
    /* Distinct prefixes keep an explicit key such as "0" separate from slot 0. */
    identity = no_key(key) ? u_number_suffix(zxv_string("slot:"), ordinal, "")
                           : zxv_concat(zxv_string("key:"), zxv_to_string(key));
  }
  if (zxv_equal(next, empty_children)) {
    next = zxv_object();
    u_set(active, "next", next);
  } else if (!u_is_undefined(zxv_get(next, identity))) {
    zxv_throw(zxv_string("Duplicate component key"));
  }
  zx_value frame = zxv_get(previous, identity);
  if (u_is_undefined(frame) || !zxv_equal(u_get(frame, "type"), type)) {
    frame = instance(render);
    u_set(frame, "type", type);
    u_set(frame, "parent", active);
  }
  zxv_set(next, identity, frame);
  u_set(frame, "list", list_filled);
  u_number(frame, "at", list_place);
  if (in_dom) {
    u_set(frame, "dom", dom);
    u_set(frame, "slot", identity);
    u_push(u_get(active, "order"), frame);
  }
  return frame;
}

static zx_value child(zx_value descriptor, zx_value args);
static zx_value element(zx_value tag, zx_value original, zx_value key,
                        zx_value overrides, zx_value children);

/* Elements name their component by one function, whichever way they are made. */
static zx_value component_function(zx_value descriptor) {
  zx_value self = zxv_bind(child, descriptor);
  u_set(descriptor, "self", self);
  return self;
}

static zx_value child(zx_value descriptor, zx_value args) {
  zx_value props = u_at(args, 0);
  /* JSX evaluates a component before its parent, and outside a render before
   * there is a root. Describe it here. The renderer draws it in place, where it
   * sees the context and the keys of its real parent. */
  zx_value node = element(u_get(descriptor, "self"), zxv_undefined(), zxv_null(), props,
                          zxv_undefined());
  u_set(node, "component", descriptor);
  return node;
}

static zx_value draw_component(zx_value descriptor, zx_value props, zx_value key) {
  zx_value frame = mount_child(descriptor, u_get(descriptor, "render"), key);
  if (!zxv_truth(u_get(descriptor, "memo"))) {
    return draw(frame, props, props, 0);
  }
  zx_value source = props, before = u_get(frame, "props");
  if (zxv_truth(u_get(frame, "mounted")) &&
      same_props(before, props, u_get(descriptor, "compare"))) {
    source = props = before;
    if (!zxv_truth(u_get(frame, "dirty"))) {
      u_set(active, "memoView", u_get(frame, "view"));
      return u_get(frame, "view");
    }
  }
  zx_value view = draw(frame, props, source, 0);
  u_set(frame, "props", source);
  u_set(active, "memoView", view);
  return view;
}

zx_value react_component(zx_value render) {
  zx_value descriptor = zxv_object();
  u_set(descriptor, "render", render);
  return component_function(descriptor);
}

zx_value react_pure(zx_value render, zx_value compare) {
  zx_value descriptor = zxv_object();
  u_set(descriptor, "render", render);
  u_set(descriptor, "memo", zxv_boolean(1));
  u_set(descriptor, "compare", compare);
  return component_function(descriptor);
}

static zx_value hook(const char *kind) {
  require_render();
  zx_value hooks = u_get(active, "hooks");
  size_t index = (size_t)u_value_number(u_get(active, "cursor"));
  u_number(active, "cursor", index + 1);
  if (index < (size_t)zxv_length(hooks)) {
    zx_value slot = u_at(hooks, index);
    if (!u_is(u_get(slot, "kind"), kind)) {
      zxv_throw(zxv_string("Hook order changed"));
    }
    return slot;
  }
  if (zxv_truth(u_get(active, "mounted"))) {
    zxv_throw(zxv_string("More hooks than the previous render"));
  }
  zx_value slot = zxv_record("kind", zxv_string(kind), "owner", active);
  u_push(hooks, slot);
  return slot;
}

static zx_value apply_action(zx_value slot, zx_value args) {
  zx_value action = u_at(args, 0), value = u_get(slot, "value");
  zx_value reducer = u_get(slot, "reducer");
  if (u_is_function(reducer)) {
    value = zxv_call2(reducer, value, action);
  } else {
    value = u_is_function(action) ? zxv_call1(action, value) : action;
  }
  if (!same_value(u_get(slot, "value"), value)) {
    u_set(slot, "value", value);
    dirty(u_get(slot, "owner"));
  }
  return zxv_undefined();
}

#include "elements.h"
#include "schedule.h"

static zx_value state(zx_value slot, zx_value initial, zx_value init,
                      zx_value reducer) {
  u_set(slot, "reducer", reducer);
  if (u_is_undefined(u_get(slot, "dispatch"))) {
    zx_value value = initial;
    if (u_is_function(init)) {
      value = zxv_call1(init, initial);
    } else if (u_is_undefined(reducer)) {
      value = u_eval(initial);
    }
    u_set(slot, "value", value);
    u_set(slot, "dispatch", zxv_bind(dispatch, slot));
  }
  zx_value pair = zxv_array();
  u_push(pair, u_get(slot, "value"));
  u_push(pair, u_get(slot, "dispatch"));
  return pair;
}

zx_value react_action_state(zx_value action, zx_value initial) {
  zx_value slot = hook("action");
  zx_value result = state(slot, initial, zxv_undefined(), action);
  u_push(result, zxv_boolean(u_num(slot, "pending") > 0));
  return result;
}

zx_value react_state(zx_value initial) {
  return state(hook("state"), initial, zxv_undefined(), zxv_undefined());
}

zx_value react_reducer(zx_value reducer, zx_value initial, zx_value init) {
  return state(hook("reducer"), initial, init, reducer);
}

static zx_value ref(zx_value initial) {
  zx_value result = zxv_object();
  u_set(result, "current", initial);
  return result;
}

zx_value react_create_ref(void) {
  return ref(zxv_null());
}

zx_value react_ref(zx_value initial) {
  zx_value slot = hook("ref");
  if (u_is_undefined(u_get(slot, "ref"))) {
    u_set(slot, "ref", ref(initial));
  }
  return u_get(slot, "ref");
}

zx_value react_id(void) {
  zx_value slot = hook("id");
  if (u_is_undefined(u_get(slot, "id"))) {
    zx_value root = u_get(active, "dom");
    if (u_is_object(root) && zxv_truth(u_get(root, "treeIds"))) {
      double local = u_num(active, "ids");
      u_number(active, "ids", local + 1);
      u_set(slot, "id", tree_name(root, (unsigned)local));
    } else {
      u_set(slot, "id", u_number_suffix(zxv_string("zx-"), ++next_id, ""));
    }
  }
  return u_get(slot, "id");
}

static int same_deps(zx_value a, zx_value b) {
  if (!zxv_is_array(a) || !zxv_is_array(b) || u_length(a) != u_length(b)) {
    return 0;
  }
  for (size_t i = 0; i < u_length(a); i++) {
    if (!same_value(u_at(a, i), u_at(b, i))) {
      return 0;
    }
  }
  return 1;
}

static zx_value memo(zx_value slot, zx_value fn, zx_value deps, int compute) {
  if (!same_deps(u_get(slot, "deps"), deps)) {
    u_set(slot, "value", compute ? zxv_call0(fn) : fn);
    u_set(slot, "deps", deps);
  }
  return u_get(slot, "value");
}

zx_value react_memo(zx_value fn, zx_value deps) {
  return memo(hook("memo"), fn, deps, 1);
}

zx_value react_callback(zx_value fn, zx_value deps) {
  return memo(hook("callback"), fn, deps, 0);
}

#include "hooks.h"
#include "boundaries.h"
#include "context.h"
#include "classes.h"
#include "suspense.h"

#include "dom.h"
#include "server.h"
#include "runtime.h"
