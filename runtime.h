/* Entry points used by compiled code, test tools and libraries that reach into
 * React. They expose the state of this renderer, not a second dispatcher. */
static zx_value registered_symbol(const char *name) {
  /* The registry is a member of every symbol's constructor, and the iterator of
   * the array prototype is always at hand. */
  zx_value array = zxv_get(zxv_array(), zxv_string("constructor"));
  zx_value keys = zxv_property_keys(u_get(array, "prototype"));
  for (size_t i = 0; i < u_length(keys); i++) {
    if (u_is(zxv_typeof(u_at(keys, i)), "symbol")) {
      return zxv_method1(u_get(u_at(keys, i), "constructor"), "for", zxv_string(name));
    }
  }
  zxv_throw(zxv_error(zxv_string("No symbol registry")));
  return zxv_undefined();
}

/* The compiler stores one array of slots per call. Slots start with a shared
 * marker that compiled code compares before it reads a cached value. */
zx_value react_memo_cache(zx_value count) {
  double size = zxv_as_number(count);
  zx_value slot = hook("memoCache"), data = u_get(slot, "data");
  if (!zxv_is_array(data)) {
    data = zxv_array();
    zx_value marker = registered_symbol("react.memo_cache_sentinel");
    for (double i = 0; i < size; i++) {
      u_push(data, marker);
    }
    u_set(slot, "data", data);
  }
  return data;
}

static zx_value refresh_cache(zx_value context, zx_value args) {
  (void)context;
  (void)args;
  return zxv_undefined();
}

/* Client caches hold nothing between calls, so a refresh has nothing to drop. */
zx_value react_cache_refresh(void) {
  zx_value slot = hook("cacheRefresh");
  if (u_is_undefined(u_get(slot, "refresh"))) {
    u_set(slot, "refresh", zxv_bind(refresh_cache, zxv_undefined()));
  }
  return u_get(slot, "refresh");
}

static zx_value current_dispatcher(zx_value dispatcher, zx_value args) {
  (void)args;
  return u_is_object(active) ? dispatcher : zxv_null();
}

static zx_value current_transition(zx_value context, zx_value args) {
  (void)args;
  (void)context;
  return zxv_is_array(transition) ? zxv_record("types", transition) : zxv_null();
}

static void live_property(zx_value object, const char *name, zx_value read) {
  zxv_define_property(object, zxv_string(name),
                      zxv_record("get", read, "enumerable", zxv_boolean(1),
                                 "configurable", zxv_boolean(1)));
}

zx_value react_internals(zx_value hooks) {
  zx_value internals = zxv_object();
  live_property(internals, "H", zxv_bind(current_dispatcher, hooks));
  u_set(internals, "A", zxv_null());
  live_property(internals, "T", zxv_bind(current_transition, zxv_undefined()));
  u_set(internals, "S", zxv_null());
  return internals;
}

/* Finish everything the callback caused before the test continues: renders,
 * effects and transitions of each root that it touched. */
static void settle_roots(zx_value roots) {
  for (unsigned pass = 0; pass < 50; pass++) {
    int worked = 0;
    for (size_t i = 0; i < u_length(roots); i++) {
      worked |= zxv_truth(zxv_call0(u_get(u_at(roots, i), "settle")));
    }
    if (!worked) {
      return;
    }
  }
  zxv_throw(zxv_error(zxv_string("Too many updates inside act")));
}

static zx_value act_settle(zx_value scope, zx_value args) {
  (void)args;
  settle_roots(u_get(scope, "roots"));
  return zxv_undefined();
}

static void act_leave(zx_value scope) {
  if (zxv_equal(act_roots, u_get(scope, "roots"))) {
    act_roots = u_get(scope, "previous");
  }
}

/* A resolved promise wakes its component in a later turn, so settle twice. */
static zx_value act_finish(zx_value scope, zx_value args) {
  (void)args;
  zx_value result = zxv_protect(zxv_bind(act_settle, scope));
  act_leave(scope);
  if (!zxv_truth(u_at(result, 0))) {
    zxv_throw(u_at(result, 1));
  }
  return u_get(scope, "value");
}

static zx_value act_resolve(zx_value scope, zx_value args) {
  u_set(scope, "value", u_at(args, 0));
  settle_roots(u_get(scope, "roots"));
  return zxv_method1(zxv_delay(zxv_number(0)), "then", zxv_bind(act_finish, scope));
}

static zx_value act_reject(zx_value scope, zx_value args) {
  act_leave(scope);
  zxv_throw(u_at(args, 0));
  return zxv_undefined();
}

zx_value react_act(zx_value callback) {
  zx_value scope = zxv_object(), previous = act_roots;
  int outer = !zxv_is_array(previous);
  zx_value roots = outer ? zxv_array() : previous;
  u_set(scope, "previous", previous);
  u_set(scope, "roots", roots);
  act_roots = roots;
  zx_value result = zxv_protect(callback), value = u_at(result, 1);
  if (!zxv_truth(u_at(result, 0))) {
    act_leave(scope);
    zxv_throw(value);
  }
  if (zxv_is_array(zxv_promise_info(value))) {
    return zxv_method2(value, "then", zxv_bind(act_resolve, scope),
                       zxv_bind(act_reject, scope));
  }
  if (outer) {
    u_set(scope, "value", value);
    act_finish(scope, zxv_undefined());
  }
  return zxv_promise_resolve(value);
}
