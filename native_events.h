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

static zx_value emit_event(zx_value bus, zx_value args) {
  zx_value entries = u_get(bus, "entries"), name = u_at(args, 0), payload = zxv_array();
  for (size_t i = 1; i < u_length(args); i++) {
    u_push(payload, u_at(args, i));
  }
  size_t length = u_length(entries);
  for (size_t i = 0; i < length; i++) {
    zx_value item = u_at(entries, i);
    if (zxv_equal(name, u_get(item, "name"))) {
      zxv_call(u_get(item, "fn"), payload);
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
