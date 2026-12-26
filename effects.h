/* A ZX refresh produces a complete view synchronously. Commit the child
 * frames first, clean up stale subscriptions before creating replacements,
 * and repeat the render if committing an effect changed its state. */
static double updates;

/* Native frame callbacks compare this count to learn whether they caused an
 * update that needs a render. */
zx_value react_update_count(void) {
  return zxv_number(updates);
}

/* The component itself has to be called again. The frames above it are only on the
 * way to it. */
/* The parent remembers which child to draw again, or that there are several. */
static void stir(zx_value parent, zx_value child) {
  zx_value stirred = u_get(parent, "stirred");
  if (u_is_undefined(stirred)) {
    u_set(parent, "stirred", child);
  } else if (!zxv_equal(stirred, child)) {
    u_set(parent, "stirred", zxv_boolean(1));
  }
}

static void dirty(zx_value frame) {
  updates++;
  u_set(frame, "changed", zxv_boolean(1));
  while (u_is_object(frame)) {
    u_set(frame, "dirty", zxv_boolean(1));
    zx_value parent = u_get(frame, "parent");
    if (u_is_object(parent)) {
      stir(parent, frame);
    } else if (zxv_equal(u_get(frame, "dom"), frame)) {
      zxv_call0(u_get(frame, "schedule"));
    }
    frame = parent;
  }
}

static void cleanup(zx_value slot) {
  zx_value stop = u_get(slot, "cleanup");
  if (u_is_function(stop)) {
    u_set(slot, "cleanup", zxv_undefined());
    zxv_call0(stop);
  }
}

static zx_value root_frame(zx_value frame) {
  while (u_is_object(u_get(frame, "parent"))) {
    frame = u_get(frame, "parent");
  }
  return frame;
}

/* Removed components lose their refs and layout effects immediately. Run
 * passive cleanup after the new layout, before subscribing the replacements.
 * Keep the callbacks on the owning root so nested roots commit independently. */
static void detach_effect(zx_value frame, zx_value slot) {
  zx_value stop = u_get(slot, "cleanup");
  if (!u_is_function(stop)) {
    return;
  }
  u_set(slot, "cleanup", zxv_undefined());
  zx_value kind = u_get(slot, "kind");
  if (!u_is(kind, "passive") && !u_is(kind, "store")) {
    zxv_call0(stop);
    return;
  }
  zx_value root = root_frame(frame), pending = u_get(root, "removedEffects");
  if (u_is_undefined(pending)) {
    pending = zxv_array();
    u_set(root, "removedEffects", pending);
  }
  u_push(pending, stop);
}

static void flush_removed_effects(zx_value root) {
  zx_value pending = u_get(root, "removedEffects");
  if (u_is_undefined(pending)) {
    return;
  }
  u_set(root, "removedEffects", zxv_undefined());
  for (size_t i = 0; i < u_length(pending); i++) {
    zxv_call0(u_at(pending, i));
  }
}

/* Leaf frames share a read-only marker. There are no keys to snapshot on
 * them. For other frames keep traversal order stable across callbacks. */
static zx_value child_keys(zx_value children) {
  return zxv_equal(children, empty_children) ? zxv_undefined() : zxv_keys(children);
}

/* A pending callback may keep a setter alive after its row leaves the list.
 * Release its frame, state and reducer only on permanent removal. */
static void dispose_hook(zx_value frame, zx_value slot) {
  zx_value kind = u_get(slot, "kind");
  if (u_is(kind, "state") || u_is(kind, "reducer") || u_is(kind, "action")) {
    u_set(slot, "owner", zxv_undefined());
    u_set(slot, "value", zxv_undefined());
    u_set(slot, "reducer", zxv_undefined());
  } else {
    detach_effect(frame, slot);
  }
}

static void dispose(zx_value frame) {
  zx_value hooks = u_get(frame, "hooks");
  for (size_t i = 0, count = u_length(hooks); i < count; i++) {
    dispose_hook(frame, u_at(hooks, i));
  }
  zx_value children = u_get(frame, "children"), keys = child_keys(children);
  for (size_t i = 0, count = u_length(keys); i < count; i++) {
    dispose(zxv_get(children, u_at(keys, i)));
  }
  zx_value dom = u_get(frame, "dom");
  if (u_is_object(dom)) {
    zxv_call1(u_get(dom, "release"), frame);
    u_set(frame, "dom", zxv_undefined());
  }
  u_set(frame, "parent", zxv_undefined());
  u_set(frame, "mounted", zxv_boolean(0));
}

static void finish_children(zx_value frame) {
  zx_value children = u_get(frame, "children"), next = u_get(frame, "next");
  if (zxv_equal(children, next)) {
    return;
  }
  if (zxv_equal(children, empty_children)) {
    u_set(frame, "children", next);
    return;
  }
  zx_value keys = zxv_keys(children);
  for (size_t i = 0; i < (size_t)zxv_length(keys); i++) {
    zx_value key = u_at(keys, i), child = zxv_get(children, key);
    if (!zxv_equal(child, zxv_get(next, key))) {
      dispose(child);
    }
  }
  u_set(frame, "children", next);
}

/* A hidden activity disconnects effects but retains its component frames. Clear
 * dependencies so effect setup runs again when the subtree becomes visible. */
static void disconnect_effects(zx_value frame) {
  zx_value hooks = u_get(frame, "hooks");
  for (size_t i = 0; i < u_length(hooks); i++) {
    zx_value slot = u_at(hooks, i);
    if (u_is_function(u_get(slot, "setup"))) {
      detach_effect(frame, slot);
      u_set(slot, "deps", zxv_undefined());
      u_set(slot, "subscribe", zxv_undefined());
    }
  }
  u_number(frame, "effectMask", 0);
  u_set(frame, "insertion", zxv_undefined());
  u_set(frame, "layout", zxv_undefined());
  u_set(frame, "passive", zxv_undefined());
  u_set(frame, "dirty", zxv_boolean(1));
  u_set(frame, "changed", zxv_boolean(1));
  zx_value children = u_get(frame, "children"), keys = child_keys(children);
  for (size_t i = 0, count = u_length(keys); i < count; i++) {
    disconnect_effects(zxv_get(children, u_at(keys, i)));
  }
}

/* The low bits mark phases pending anywhere in this subtree. The next
 * three flag work below this frame. An effect on the list itself need not visit
 * every row. Keep the tree as the source of child order and membership. */
enum { INSERTION = 1, LAYOUT = 2, PASSIVE = 4, CHILD_SHIFT = 3 };

static int phase_bit(const char *phase) {
  return !strcmp(phase, "insertion") ? INSERTION
         : !strcmp(phase, "layout")  ? LAYOUT
                                     : PASSIVE;
}

static int effect_mask(zx_value frame) {
  zx_value value = u_get(frame, "effectMask");
  return zxv_is_number(value) ? (int)zxv_as_number(value) : 0;
}

static void mark_effects(zx_value frame, const char *phase) {
  int bit = phase_bit(phase), mark = bit;
  while (u_is_object(frame)) {
    int mask = effect_mask(frame);
    if ((mask & mark) == mark) {
      break;
    }
    u_number(frame, "effectMask", mask | mark);
    mark = bit | (bit << CHILD_SHIFT);
    frame = u_get(frame, "parent");
  }
}

static void commit_effects(zx_value frame, const char *phase, int bit, int mask) {
  int below = bit << CHILD_SHIFT;
  u_number(frame, "effectMask", mask & ~(bit | below));
  if (zxv_truth(u_get(frame, "hidden"))) {
    if (bit == INSERTION) {
      disconnect_effects(frame);
    }
    return;
  }
  if (mask & below) {
    zx_value children = u_get(frame, "children"), keys = child_keys(children);
    for (size_t i = 0, count = u_length(keys); i < count; i++) {
      zx_value child = zxv_get(children, u_at(keys, i));
      int child_mask = effect_mask(child);
      if (child_mask & bit) {
        commit_effects(child, phase, bit, child_mask);
      }
    }
  }
  zx_value pending = u_get(frame, phase);
  if (u_is_undefined(pending)) {
    return;
  }
  for (size_t i = 0; i < (size_t)zxv_length(pending); i++) {
    cleanup(u_at(pending, i));
  }
  for (size_t i = 0; i < (size_t)zxv_length(pending); i++) {
    zx_value slot = u_at(pending, i);
    zx_value stop = zxv_call0(u_get(slot, "setup"));
    if (u_is_function(stop)) {
      u_set(slot, "cleanup", stop);
    }
  }
  u_set(frame, phase, zxv_undefined());
}

static void commit(zx_value frame, const char *phase) {
  int bit = phase_bit(phase), mask = effect_mask(frame);
  if (mask & bit) {
    commit_effects(frame, phase, bit, mask);
  }
}

static void enqueue(zx_value slot, const char *phase, zx_value setup) {
  zx_value pending = u_get(active, phase);
  if (u_is_undefined(pending)) {
    pending = zxv_array();
    u_set(active, phase, pending);
    mark_effects(active, phase);
  }
  u_set(slot, "setup", setup);
  u_push(pending, slot);
}
