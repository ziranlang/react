/* Keep listeners and callback values inside ZX. A request polls only while
 * outstanding, and delivers headers, body and completion in wire order. */
static zx_value network_events, network_pending, network_requests;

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
  zxv_set(network_requests, zxv_to_string(id), zxv_undefined());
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
    zx_value request = zxv_get(network_requests, zxv_to_string(id)),
             fields = u_at(packet, 1);
    zxv_set(fields, zxv_number(0), u_get(request, "id"));
    if (u_is(name, "didReceiveNetworkData") && zxv_truth(u_get(request, "blob"))) {
      zxv_set(fields, zxv_number(1),
              zxv_method1(blob_codec, "decode", u_at(fields, 1)));
    }
    if (u_is(name, "didCompleteNetworkResponse")) {
      network_forget(id);
    }
    zxv_method2(network_events, "emit", name, u_at(packet, 1));
    if (!network_active(id)) {
      return zxv_undefined();
    }
  }
  after_delay(40, network_poll, id);
  return zxv_undefined();
}

static zx_value network_body(zx_value value) {
  if (!u_is_object(value)) {
    return value;
  }
  zx_value blob = u_get(value, "blob"), parts = u_get(value, "formData");
  if (u_is_object(blob)) {
    return zxv_record("base64", zxv_method1(blob_codec, "encode", blob), "headers",
                      u_get(value, "headers"));
  }
  if (zxv_is_array(parts)) {
    zx_value body = zxv_array();
    for (size_t i = 0; i < u_length(parts); i++) {
      u_push(body, network_body(u_at(parts, i)));
    }
    return zxv_record("formData", body);
  }
  return value;
}

static zx_value network_send(zx_value native, zx_value args) {
  int raw = zxv_truth(native);
  zx_value headers = u_at(args, 3), type = u_at(args, 5);
  if (zxv_is_array(headers)) {
    zx_value result = zxv_object();
    for (size_t i = 0; i < u_length(headers); i++) {
      zx_value pair = u_at(headers, i);
      zxv_set(result, u_at(pair, 0), u_at(pair, 1));
    }
    headers = result;
  }
  zx_value payload = zxv_list(u_at(args, 0), u_at(args, raw ? 1 : 2), headers,
                              network_body(u_at(args, 4)),
                              u_is(type, "blob") ? zxv_string("base64") : type,
                              u_at(args, 6), u_at(args, 7), u_at(args, raw ? 8 : 9));
  zx_value id = host_sync(zxv_string("networkStart"), payload);
  zxv_set(network_requests, zxv_to_string(id),
          zxv_record("id", raw ? u_at(args, 2) : id, "native", native, "blob",
                     zxv_boolean(u_is(type, "blob"))));
  u_push(network_pending, id);
  after_delay(1, network_poll, id);
  if (!raw) {
    zxv_call1(u_at(args, 8), id);
  }
  return zxv_undefined();
}

static zx_value network_abort(zx_value id) {
  network_forget(id);
  return host_sync(zxv_string("networkAbort"), zxv_list(id));
}

static zx_value native_network_abort(zx_value external) {
  for (size_t i = 0; i < u_length(network_pending); i++) {
    zx_value id = u_at(network_pending, i),
             request = zxv_get(network_requests, zxv_to_string(id));
    if (zxv_truth(u_get(request, "native")) &&
        zxv_equal(external, u_get(request, "id"))) {
      return network_abort(id);
    }
  }
  return zxv_undefined();
}

static zx_value network_cleared(zx_value callback, zx_value value) {
  return zxv_call1(callback, value);
}

static zx_value network_clear(zx_value callback) {
  on_value(host_async(zxv_string("networkClear"), zxv_array()), network_cleared,
           callback);
  return zxv_undefined();
}

static zx_value networking(zx_value events) {
  network_events = events;
  network_pending = zxv_array();
  network_requests = zxv_object();
  return zxv_record("addListener", u_get(events, "addListener"), "sendRequest",
                    zxv_bind(network_send, zxv_null()), "abortRequest",
                    zxv_callback(network_abort), "clearCookies",
                    zxv_callback(network_clear));
}
