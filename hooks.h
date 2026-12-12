static void schedule(const char *phase, zx_value setup, zx_value deps) {
  zx_value slot = hook(phase);
  if (!same_deps(u_get(slot, "deps"), deps)) {
    u_set(slot, "deps", deps);
    enqueue(slot, phase, setup);
  }
}

void react_effect(zx_value setup, zx_value deps) {
  schedule("passive", setup, deps);
}

void react_layout(zx_value setup, zx_value deps) {
  schedule("layout", setup, deps);
}

void react_insert(zx_value setup, zx_value deps) {
  schedule("insertion", setup, deps);
}

static zx_value invoke_event(zx_value slot, zx_value args) {
  return zxv_call(u_get(slot, "handler"), args);
}

zx_value react_effect_event(zx_value handler) {
  zx_value slot = hook("effectEvent");
  u_set(slot, "handler", handler);
  if (u_is_undefined(u_get(slot, "event"))) {
    u_set(slot, "event", zxv_bind(invoke_event, slot));
  }
  return u_get(slot, "event");
}

static zx_value clear_handle(zx_value ref, zx_value args) {
  (void)args;
  if (u_is_function(ref)) {
    zxv_call1(ref, zxv_null());
  } else {
    u_set(ref, "current", zxv_null());
  }
  return zxv_undefined();
}

static zx_value assign_handle(zx_value slot, zx_value args) {
  (void)args;
  zx_value ref = u_get(slot, "target");
  if (u_is_null(ref) || u_is_undefined(ref)) {
    return zxv_undefined();
  }
  zx_value value = zxv_call0(u_get(slot, "create"));
  if (u_is_function(ref)) {
    zx_value stop = zxv_call1(ref, value);
    if (u_is_function(stop)) {
      return stop;
    }
  } else {
    u_set(ref, "current", value);
  }
  return zxv_bind(clear_handle, ref);
}

void react_imperative(zx_value target, zx_value create, zx_value deps) {
  zx_value slot = hook("imperative");
  if (!same_value(target, u_get(slot, "target")) ||
      !same_deps(deps, u_get(slot, "deps"))) {
    u_set(slot, "deps", deps);
    u_set(slot, "target", target);
    u_set(slot, "create", create);
    enqueue(slot, "layout", zxv_bind(assign_handle, slot));
  }
}

static zx_value store_change(zx_value slot, zx_value args) {
  (void)args;
  zx_value next = zxv_call0(u_get(slot, "snapshot"));
  if (!same_value(next, u_get(slot, "value"))) {
    u_set(slot, "value", next);
    dirty(u_get(slot, "owner"));
  }
  return zxv_undefined();
}

static zx_value subscribe_store(zx_value slot, zx_value args) {
  zx_value stop = zxv_call1(u_get(slot, "subscribe"), zxv_bind(store_change, slot));
  /* Catch changes between reading the value and installing the observer. */
  store_change(slot, args);
  return stop;
}

zx_value react_store(zx_value subscribe, zx_value snapshot) {
  zx_value slot = hook("store"), value = zxv_call0(snapshot);
  u_set(slot, "snapshot", snapshot);
  u_set(slot, "value", value);
  if (!same_value(subscribe, u_get(slot, "subscribe"))) {
    u_set(slot, "subscribe", subscribe);
    enqueue(slot, "passive", zxv_bind(subscribe_store, slot));
  }
  return value;
}

/* Production client rendering has no server cache scope or DevTools formatter. */
static zx_value client_call(zx_value fn, zx_value args) {
  return zxv_call(fn, args);
}

zx_value react_cache(zx_value fn) {
  return zxv_bind(client_call, fn);
}

zx_value react_cache_signal(void) {
  return zxv_null();
}

void react_debug(zx_value value, zx_value format) {
  (void)value;
  (void)format;
}
