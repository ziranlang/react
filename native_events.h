/* Both public device emitter names address a single bus. Replace the array on
 * removal so an in-flight emit still sees its original registrations. */
static zx_value remove_registration(zx_value entry, zx_value args) {
  (void)args;
  zx_value bus = u_get(entry, "bus"), entries = u_get(bus, "entries");
  zx_value keep = zxv_array();
  for (size_t i = 0; i < u_length(entries); i++) {
    zx_value item = u_at(entries, i);
    if (!zxv_equal(entry, item)) {
      u_push(keep, item);
    }
  }
  u_set(bus, "entries", keep);
  return zxv_undefined();
}

static zx_value add_listener(zx_value bus, zx_value args) {
  zx_value listener = u_at(args, 1);
  if (!u_is_function(listener)) {
    zxv_throw(zxv_error(zxv_string("Expected an event listener function")));
    return zxv_undefined();
  }
  zx_value context = u_at(args, 2);
  if (!u_is_undefined(context)) {
    listener = zxv_method1(listener, "bind", context);
  }
  zx_value entry = zxv_record("bus", bus, "name", u_at(args, 0), "fn", listener);
  u_push(u_get(bus, "entries"), entry);
  return zxv_record("remove", zxv_bind(remove_registration, entry));
}

static zx_value listener_count(zx_value bus, zx_value args) {
  zx_value entries = u_get(bus, "entries"), name = u_at(args, 0);
  size_t count = 0;
  for (size_t i = 0; i < u_length(entries); i++) {
    if (zxv_equal(name, u_get(u_at(entries, i), "name"))) {
      count++;
    }
  }
  return zxv_number(count);
}

static zx_value remove_listeners(zx_value bus, zx_value args) {
  zx_value entries = u_get(bus, "entries"), name = u_at(args, 0), keep = zxv_array();
  if (!u_is_undefined(name) && !u_is_null(name)) {
    for (size_t i = 0; i < u_length(entries); i++) {
      zx_value item = u_at(entries, i);
      if (!zxv_equal(name, u_get(item, "name"))) {
        u_push(keep, item);
      }
    }
  }
  u_set(bus, "entries", keep);
  return zxv_undefined();
}

/* JavaScript passes undefined for the parameters a caller leaves out. */
static zx_value call_listener(zx_value listener, zx_value payload) {
  double declared = u_num(listener, "length");
  if (u_length(payload) < declared) {
    payload = zxv_method0(payload, "slice");
    while (u_length(payload) < declared) {
      u_push(payload, zxv_undefined());
    }
  }
  return zxv_call(listener, payload);
}

static zx_value emit_event(zx_value bus, zx_value args) {
  zx_value entries = u_get(bus, "entries"), name = u_at(args, 0), payload = zxv_array();
  for (size_t i = 1; i < u_length(args); i++) {
    u_push(payload, u_at(args, i));
  }
  size_t length = u_length(entries);
  for (size_t i = 0; i < length; i++) {
    zx_value item = u_at(entries, i);
    if (zxv_equal(name, u_get(item, "name"))) {
      call_listener(u_get(item, "fn"), payload);
    }
  }
  return zxv_undefined();
}

static zx_value device_events(void) {
  zx_value bus = zxv_record("entries", zxv_array());
  return zxv_record("addListener", zxv_bind(add_listener, bus), "emit",
                    zxv_bind(emit_event, bus), "listenerCount",
                    zxv_bind(listener_count, bus), "removeAllListeners",
                    zxv_bind(remove_listeners, bus));
}

/* A plain emitter owns a private bus. Native emitters share device events but
 * inform the provider when subscriptions are added and removed. */
static zx_value new_emitter(void) {
  return device_events();
}

static zx_value native_unsubscribe(zx_value binding, zx_value args) {
  (void)args;
  zx_value subscription = u_get(binding, "subscription");
  if (u_is_object(subscription)) {
    u_set(binding, "subscription", zxv_undefined());
    zxv_method1(u_get(binding, "module"), "removeListeners", zxv_number(1));
    zxv_call0(u_get(subscription, "remove"));
  }
  return zxv_undefined();
}

static zx_value native_listen(zx_value binding, zx_value args) {
  zx_value module = u_get(binding, "module");
  zxv_method1(module, "addListener", u_at(args, 0));
  zx_value subscription =
      zxv_call(u_get(u_get(binding, "events"), "addListener"), args);
  return zxv_record(
      "remove", zxv_bind(native_unsubscribe,
                         zxv_record("module", module, "subscription", subscription)));
}

static zx_value native_remove_all(zx_value binding, zx_value args) {
  zx_value events = u_get(binding, "events"), name = u_at(args, 0);
  if (u_is_undefined(name) || u_is_null(name)) {
    zxv_throw(zxv_error(zxv_string("NativeEventEmitter requires an event name")));
    return zxv_undefined();
  }
  zxv_method1(u_get(binding, "module"), "removeListeners",
              zxv_call1(u_get(events, "listenerCount"), name));
  return zxv_call1(u_get(events, "removeAllListeners"), name);
}

static zx_value new_native_emitter(zx_value events, zx_value args) {
  zx_value module = u_at(args, 0), api = zxv_object();
  merge(api, events);
  if (u_is_object(module)) {
    zx_value binding = zxv_record("module", module, "events", events);
    u_set(api, "addListener", zxv_bind(native_listen, binding));
    u_set(api, "removeAllListeners", zxv_bind(native_remove_all, binding));
  }
  return api;
}
