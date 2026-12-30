/* A transition collects updates synchronously. Each affected root consumes its
 * own ordered queue on the next rendered frame, after urgent work can paint. */
static zx_value transition;

/* An act scope lists the document roots it must finish. */
static zx_value act_roots;

static void join_roots(zx_value roots, zx_value root) {
  if (!zxv_is_array(roots)) {
    return;
  }
  for (size_t i = 0; i < u_length(roots); i++) {
    if (zxv_equal(root, u_at(roots, i))) {
      return;
    }
  }
  u_push(roots, root);
}

static void queue_update(zx_value slot, zx_value action, zx_value types) {
  zx_value owner = u_get(slot, "owner"), root = root_frame(owner);
  zx_value work = u_get(root, "work");
  if (!zxv_is_array(work)) {
    work = zxv_array();
    u_set(root, "work", work);
  }
  zx_value entry = zxv_object();
  u_set(entry, "slot", slot);
  u_set(entry, "action", action);
  u_set(entry, "types", types);
  u_push(work, entry);
  updates++;
  u_number(slot, "pending", u_num(slot, "pending") + 1);
  /* Window roots read their queue on each frame. Document roots ask for a turn. */
  if (u_is_function(u_get(root, "defer"))) {
    zxv_call0(u_get(root, "defer"));
  }
}

static void append_type(zx_value types, zx_value name) {
  for (size_t i = 0; i < u_length(types); i++) {
    if (zxv_equal(u_at(types, i), name)) {
      return;
    }
  }
  u_push(types, name);
}

void react_add_transition_type(zx_value name) {
  if (zxv_is_array(transition)) {
    append_type(transition, name);
  }
}

#include "pending.h"

static zx_value dispatch(zx_value slot, zx_value args) {
  if (u_is_undefined(u_get(slot, "owner"))) {
    return zxv_undefined();
  }
  if (zxv_is_array(transition)) {
    queue_update(slot, u_at(args, 0), transition);
    if (u_is(u_get(slot, "kind"), "action")) {
      dirty(u_get(slot, "owner"));
    }
    return zxv_undefined();
  }
  return apply_action(slot, args);
}

zx_value react_deferred(zx_value value, zx_value initial) {
  zx_value slot = hook("deferred");
  if (!zxv_truth(u_get(slot, "initialized"))) {
    u_set(slot, "initialized", zxv_boolean(1));
    u_set(slot, "value", u_is_undefined(initial) ? value : initial);
  }
  /* Rapid updates replace the target without enqueuing intermediate values. */
  u_set(slot, "target", value);
  if (!same_value(value, u_get(slot, "value")) && !u_num(slot, "pending")) {
    queue_update(slot, zxv_undefined(), zxv_undefined());
  }
  return u_get(slot, "value");
}

static zx_value advance(zx_value binding, zx_value args) {
  zx_value root = u_get(binding, "root"), work = u_get(root, "work");
  u_set(root, "work", zxv_undefined());
  for (size_t i = 0; i < u_length(work); i++) {
    zx_value entry = u_at(work, i), slot = u_get(entry, "slot");
    zx_value owner = u_get(slot, "owner");
    u_number(slot, "pending", u_num(slot, "pending") - 1);
    if (u_is_undefined(owner) || !zxv_truth(u_get(owner, "mounted")) ||
        !zxv_equal(root_frame(owner), root)) {
      continue;
    }
    if (u_is(u_get(slot, "kind"), "deferred")) {
      u_set(slot, "value", u_get(slot, "target"));
    } else if (!u_is(u_get(slot, "kind"), "transition")) {
      apply_action(slot, u_children(u_get(entry, "action")));
    }
    dirty(owner);
  }
  zx_value handler = u_get(binding, "handler");
  if (u_is_function(handler)) {
    zxv_call(handler, args);
  }
  return zxv_boolean(1);
}

/* The native adapter samples system state between renders. Its callback runs with
 * the frames of a mounted root and returns when it wants to run again. It costs a
 * render only when one of its listeners updates a component. */
static zx_value system_watch;

void react_watch(zx_value watch) {
  system_watch = watch;
}

/* A picture that arrived is in the window already and only has to be drawn. */
static int paints;

void react_paint(void) {
  paints = 1;
}

static zx_value watch_frame(zx_value binding, zx_value args) {
  zx_value root = u_get(binding, "root"), waiting = u_get(root, "waiting");
  for (size_t i = 0; i < u_length(waiting); i++) {
    if (!pending_info(zxv_promise_info(u_get(u_at(waiting, i), "promise")))) {
      return zxv_boolean(1);
    }
  }
  double before = u_num(root, "counted");
  zx_value handler = u_get(binding, "handler"), result = zxv_undefined(),
           next = u_is_function(system_watch) ? zxv_call(system_watch, args)
                                              : zxv_number(9007199254740991.0);
  if (u_is_function(handler)) {
    result = zxv_call(handler, args);
  }
  int painted = paints;
  paints = 0;
  if (updates != before) {
    return zxv_boolean(1);
  }
  if (!u_is_function(handler)) {
    return painted ? zxv_record("nextFrame", next, "paint", zxv_boolean(1))
                   : zxv_record("nextFrame", next);
  }
  if (painted) {
    return zxv_boolean(1);
  }
  zx_value wanted = u_is_object(result) ? u_get(result, "nextFrame") : zxv_undefined();
  return zxv_is_number(wanted)
             ? zxv_record("nextFrame", zxv_number(u_min(u_value_number(wanted),
                                                        u_value_number(next))))
             : result;
}

/* The native adapter draws whole windows, and nothing but React changes them. */
static int native_pages(void);

/* Install a frame callback on a fresh copy of the root element's props.
 * A memoized view can be shared by several refreshes. Never modify its props. */
static int attach_frame(zx_value node, zx_value binding, zx_value frame) {
  if (zxv_is_array(node)) {
    for (size_t i = 0; i < u_length(node); i++) {
      if (attach_frame(u_at(node, i), binding, frame)) {
        return 1;
      }
    }
  } else if (valid_element(node)) {
    if (u_is(u_get(node, "tag"), "window")) {
      return attach_frame(u_get(node, "children"), binding, frame);
    }
    if (zxv_equal(u_get(u_get(node, "props"), "onFrame"), frame)) {
      return 1; /* the same view as before */
    }
    zx_value props = zxv_object();
    zx_value source = u_get(node, "props"), keys = zxv_keys(source);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      zxv_set(props, key, zxv_get(source, key));
    }
    /* Events of the native adapter still know the attributes of the first one. */
    u_set(props, "_from", source);
    /* A view that was not drawn again has a callback of an earlier frame. Only the
     * program's own runs with the new one. */
    zx_value own = u_get(props, "_ownFrame");
    if (u_is_undefined(own)) {
      own = u_get(props, "onFrame");
      own = u_is_function(own) ? own : zxv_null();
      u_set(props, "_ownFrame", own);
    }
    u_set(binding, "handler", own);
    u_set(props, "onFrame", frame);
    if (native_pages()) {
      u_set(props, "data-frame-tells", zxv_string("true"));
    }
    zx_value types = u_get(binding, "types");
    if (zxv_is_array(types)) {
      u_set(props, "viewTransitionTypes", types);
    }
    u_set(node, "props", props);
    return 1;
  }
  return 0;
}

static void schedule_frame(zx_value root, zx_value view) {
  zx_value work = u_get(root, "work");
  if (!zxv_is_array(work) || !u_length(work)) {
    if (native_pages()) {
      zx_value binding = u_get(root, "watch");
      if (!u_is_object(binding)) {
        binding = zxv_record("root", root);
        u_set(binding, "frame", zxv_bind(watch_frame, binding));
        u_set(root, "watch", binding);
      }
      attach_frame(view, binding, u_get(binding, "frame"));
    }
    return;
  }
  zx_value binding = zxv_object(), types = zxv_undefined();
  u_set(binding, "root", root);
  for (size_t i = 0; i < u_length(work); i++) {
    zx_value names = u_get(u_at(work, i), "types");
    if (zxv_is_array(names)) {
      if (!zxv_is_array(types)) {
        types = zxv_array();
      }
      for (size_t j = 0; j < u_length(names); j++) {
        append_type(types, u_at(names, j));
      }
    }
  }
  u_set(binding, "types", types);
  if (!attach_frame(view, binding, zxv_bind(advance, binding))) {
    zxv_throw(zxv_string("Deferred work requires a rendered ZX element"));
  }
}
