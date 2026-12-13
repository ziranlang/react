/* A ZX refresh produces a complete view synchronously. Commit the child
 * frames first, clean up stale subscriptions before creating replacements,
 * and repeat the render if committing an effect changed its state. */
static void dirty(zx_value frame) {
  while (u_is_object(frame)) {
    u_set(frame, "dirty", zxv_boolean(1));
    zx_value parent = u_get(frame, "parent");
    if (!u_is_object(parent) && zxv_equal(u_get(frame, "dom"), frame)) {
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

static void dispose(zx_value frame) {
  zx_value hooks = u_get(frame, "hooks");
  for (size_t i = 0; i < u_length(hooks); i++) {
    cleanup(u_at(hooks, i));
  }
  zx_value children = u_get(frame, "children"), keys = zxv_keys(children);
  for (size_t i = 0; i < u_length(keys); i++) {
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
  zx_value keys = zxv_keys(children);
  for (size_t i = 0; i < u_length(keys); i++) {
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
      cleanup(slot);
      u_set(slot, "deps", zxv_undefined());
      u_set(slot, "subscribe", zxv_undefined());
    }
  }
  u_set(frame, "insertion", zxv_undefined());
  u_set(frame, "layout", zxv_undefined());
  u_set(frame, "passive", zxv_undefined());
  u_set(frame, "dirty", zxv_boolean(1));
  zx_value children = u_get(frame, "children"), keys = zxv_keys(children);
  for (size_t i = 0; i < u_length(keys); i++) {
    disconnect_effects(zxv_get(children, u_at(keys, i)));
  }
}

static void commit(zx_value frame, const char *phase) {
  if (zxv_truth(u_get(frame, "hidden"))) {
    if (!strcmp(phase, "insertion")) {
      disconnect_effects(frame);
    }
    return;
  }
  zx_value children = u_get(frame, "children"), keys = zxv_keys(children);
  for (size_t i = 0; i < u_length(keys); i++) {
    commit(zxv_get(children, u_at(keys, i)), phase);
  }
  zx_value pending = u_get(frame, phase);
  if (u_is_undefined(pending)) {
    return;
  }
  for (size_t i = 0; i < u_length(pending); i++) {
    cleanup(u_at(pending, i));
  }
  for (size_t i = 0; i < u_length(pending); i++) {
    zx_value slot = u_at(pending, i);
    zx_value stop = zxv_call0(u_get(slot, "setup"));
    if (u_is_function(stop)) {
      u_set(slot, "cleanup", stop);
    }
  }
  u_set(frame, phase, zxv_undefined());
}

static void enqueue(zx_value slot, const char *phase, zx_value setup) {
  zx_value pending = u_get(active, phase);
  if (u_is_undefined(pending)) {
    pending = zxv_array();
    u_set(active, phase, pending);
  }
  u_set(slot, "setup", setup);
  u_push(pending, slot);
}
