/* Keep listeners and callback values inside ZX. A request polls only while
 * outstanding, and delivers headers, body and completion in wire order. */
static zx_value network_events, network_pending;

static int network_active(zx_value id) {
  return u_value_number(zxv_method1(network_pending, "indexOf", id)) >= 0;
}

static void network_forget(zx_value id) {
  zx_value keep = zxv_array();
  for (size_t i = 0; i < u_length(network_pending); i++) {
    if (!zxv_equal(id, u_at(network_pending, i))) {
      u_push(keep, u_at(network_pending, i));
    }
  }
  network_pending = keep;
}

static zx_value network_poll(zx_value id, zx_value args) {
  (void)args;
  if (!network_active(id)) {
    return zxv_undefined();
  }
  zx_value batch = host_sync(zxv_string("networkPoll"), zxv_list(id));
  if (u_is_null(batch)) {
    network_forget(id);
    return zxv_undefined();
  }
  for (size_t i = 0; i < u_length(batch); i++) {
    zx_value packet = u_at(batch, i), name = u_at(packet, 0);
    if (u_is(name, "didCompleteNetworkResponse")) {
      network_forget(id);
    }
    zxv_method2(network_events, "emit", name, u_at(packet, 1));
    if (!network_active(id)) {
      return zxv_undefined();
    }
  }
  zxv_method1(zxv_delay(zxv_number(40)), "then", zxv_bind(network_poll, id));
  return zxv_undefined();
}

static zx_value network_send(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value payload =
      zxv_list(u_at(args, 0), u_at(args, 2), u_at(args, 3), u_at(args, 4),
               u_at(args, 5), u_at(args, 6), u_at(args, 7), u_at(args, 9));
  zx_value id = host_sync(zxv_string("networkStart"), payload);
  u_push(network_pending, id);
  zxv_method1(zxv_delay(zxv_number(1)), "then", zxv_bind(network_poll, id));
  zxv_call1(u_at(args, 8), id);
  return zxv_undefined();
}

static zx_value network_abort(zx_value id) {
  network_forget(id);
  return host_sync(zxv_string("networkAbort"), zxv_list(id));
}

static zx_value network_clear(zx_value callback) {
  zxv_method1(host_async(zxv_string("networkClear"), zxv_array()), "then", callback);
  return zxv_undefined();
}

static zx_value networking(zx_value events) {
  network_events = events;
  network_pending = zxv_array();
  return zxv_record("addListener", u_get(events, "addListener"), "sendRequest",
                    zxv_bind(network_send, zxv_null()), "abortRequest",
                    zxv_callback(network_abort), "clearCookies",
                    zxv_callback(network_clear));
}
