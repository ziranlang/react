/* Binary data stays in ZX. Only HTTP's JSON transport needs base64. */
static zx_value byte_buffer, blobs, sockets, socket_blobs, binary_events;
static unsigned blob_serial;

static zx_value binary_data(zx_value descriptor) {
  zx_value data = zxv_get(blobs, u_get(descriptor, "blobId"));
  double offset = anim_num(descriptor, "offset", 0),
         size = anim_num(descriptor, "size",
                         (u_is_undefined(data) ? 0 : zxv_length(data)) - offset);
  if (u_is_undefined(data) || offset < 0 || size < 0 ||
      offset + size > (u_is_undefined(data) ? 0 : zxv_length(data))) {
    zxv_throw(zxv_error(zxv_string("Unknown blob or invalid range")));
    return zxv_undefined();
  }
  return zxv_call2(u_get(data, "subarray"), zxv_number(offset),
                   zxv_number(offset + size));
}

static zx_value binary_store(zx_value bytes) {
  zx_value key =
      zxv_concat(zxv_string("zx-"), zxv_to_string(zxv_number(++blob_serial)));
  zxv_set(blobs, key, bytes);
  return zxv_record("blobId", key, "offset", zxv_number(0), "size",
                    zxv_number(zxv_length(bytes)));
}

static zx_value binary_from(zx_value text, const char *encoding) {
  return zxv_method2(byte_buffer, "from", text, zxv_string(encoding));
}

static zx_value binary_text(zx_value bytes, const char *encoding) {
  return zxv_call1(u_get(bytes, "toString"), zxv_string(encoding));
}

static zx_value blob_create(zx_value parts, zx_value id) {
  zx_value list = zxv_array();
  for (size_t i = 0; i < u_length(parts); i++) {
    zx_value part = u_at(parts, i), type = u_get(part, "type"),
             data = u_get(part, "data");
    if (u_is(type, "blob")) {
      u_push(list, binary_data(data));
    } else if (u_is(type, "string")) {
      u_push(list, binary_from(data, "utf8"));
    } else {
      zxv_throw(zxv_type_error(zxv_string("Invalid blob part")));
      return zxv_undefined();
    }
  }
  zxv_set(blobs, id,
          zxv_call1(zxv_import("ziran/bytes/buffer.c", "zx_buffer_concat"), list));
  return zxv_undefined();
}

static zx_value blob_release(zx_value id) {
  zxv_set(blobs, id, zxv_undefined());
  return zxv_undefined();
}

static zx_value blob_read(zx_value url, zx_value args) {
  zx_value descriptor = u_at(args, 0), encoding = u_at(args, 1),
           promise = zxv_promise_with_resolvers();
  zx_value data = zxv_get(blobs, u_get(descriptor, "blobId"));
  double offset = anim_num(descriptor, "offset", 0),
         length = anim_num(descriptor, "size",
                           (u_is_undefined(data) ? 0 : zxv_length(data)) - offset);
  if (u_is_undefined(data) || offset < 0 || length < 0 ||
      offset + length > (u_is_undefined(data) ? 0 : zxv_length(data))) {
    zxv_call1(u_get(promise, "reject"), zxv_error(zxv_string("Invalid blob")));
  } else {
    zx_value bytes = binary_data(descriptor), result;
    if (zxv_truth(url)) {
      zx_value type = u_get(descriptor, "type");
      result = zxv_concat(
          zxv_concat(zxv_string("data:"),
                     zxv_truth(type) ? type : zxv_string("application/octet-stream")),
          zxv_concat(zxv_string(";base64,"), binary_text(bytes, "base64")));
    } else if (!zxv_truth(encoding) ||
               u_is(zxv_method0(encoding, "toLowerCase"), "utf-8") ||
               u_is(encoding, "utf8")) {
      result = binary_text(bytes, "utf8");
    } else {
      return host_async(zxv_string("decodeText"),
                        zxv_list(binary_text(bytes, "base64"), encoding));
    }
    zxv_call1(u_get(promise, "resolve"), result);
  }
  return u_get(promise, "promise");
}

static zx_value socket_request(zx_value request) {
  zx_value raw = zxv_call1(zxv_service("websocket"), zxv_json_stringify(request));
  zx_value parsed = zxv_json_parse_safe(raw);
  return zxv_truth(u_get(parsed, "ok"))
             ? u_get(parsed, "value")
             : zxv_record("state", zxv_string("error"), "error",
                          zxv_string("WebSocket service unavailable"));
}

static void socket_emit(const char *name, zx_value id, zx_value payload) {
  u_set(payload, "id", id);
  zxv_method2(binary_events, "emit", zxv_string(name), payload);
}

static zx_value socket_error(zx_value id, zx_value reason) {
  socket_emit("websocketFailed", id, zxv_record("message", reason));
  return zxv_undefined();
}

static zx_value socket_poll(zx_value link, zx_value ignored) {
  (void)ignored;
  zx_value id = u_get(link, "id"), key = zxv_to_string(id);
  if (!zxv_equal(zxv_get(sockets, key), link)) {
    return zxv_undefined();
  }
  zx_value result = socket_request(
               zxv_record("op", zxv_string("poll"), "id", u_get(link, "handle"))),
           state = u_get(result, "state");
  if (u_is(state, "open")) {
    socket_emit("websocketOpen", id, zxv_record("protocol", zxv_string("")));
  }
  zx_value messages = u_get(result, "messages");
  for (size_t i = 0; i < u_length(messages); i++) {
    zx_value item = u_at(messages, i), data = u_get(item, "text"),
             type = zxv_string("text");
    if (zxv_is_string(u_get(item, "bytes"))) {
      zx_value bytes = binary_from(u_get(item, "bytes"), "hex");
      int as_blob = zxv_truth(zxv_get(socket_blobs, key));
      data = as_blob ? binary_store(bytes) : binary_text(bytes, "base64");
      type = zxv_string(as_blob ? "blob" : "binary");
    }
    socket_emit("websocketMessage", id, zxv_record("type", type, "data", data));
  }
  if (u_is(state, "error") || zxv_truth(u_get(result, "closed"))) {
    zxv_set(sockets, key, zxv_undefined());
    zxv_set(socket_blobs, key, zxv_undefined());
    if (u_is(state, "error")) {
      return socket_error(id, u_get(result, "error"));
    }
    socket_emit("websocketClosed", id,
                zxv_record("code", u_get(result, "closed"), "reason", zxv_string("")));
  } else {
    zxv_method1(zxv_delay(zxv_number(32)), "then", zxv_bind(socket_poll, link));
  }
  return zxv_undefined();
}

static int header_valid(zx_value value, int name) {
  if (!zxv_is_string(value) || (name && !u_length(value))) {
    return 0;
  }
  for (size_t i = 0; i < u_length(value); i++) {
    int ch = (int)zxv_char_code(value, i);
    if (ch < 32 || ch == 127 || (name && (ch == 32 || ch == ':' || ch > 126))) {
      return 0;
    }
  }
  return 1;
}

static zx_value socket_open(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value id = u_at(args, 3), key = zxv_to_string(id), protocols = u_at(args, 1),
           headers = u_get(u_at(args, 2), "headers"), list = zxv_array();
  if (u_is_object(zxv_get(sockets, key))) {
    return socket_error(id, zxv_string("Duplicate WebSocket id"));
  }
  if (u_length(protocols)) {
    zx_value value = zxv_method1(protocols, "join", zxv_string(", "));
    if (!header_valid(value, 0)) {
      return socket_error(id, zxv_string("Invalid protocol"));
    }
    u_push(list,
           zxv_record("name", zxv_string("Sec-WebSocket-Protocol"), "value", value));
  }
  if (u_is_object(headers)) {
    zx_value keys = zxv_keys(headers);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value name = u_at(keys, i), value = zxv_get(headers, name);
      if (!header_valid(name, 1) || !header_valid(value, 0)) {
        return socket_error(id, zxv_string("Invalid WebSocket header"));
      }
      u_push(list, zxv_record("name", name, "value", value));
    }
  }
  zx_value result = socket_request(
      zxv_record("op", zxv_string("connect"), "url", u_at(args, 0), "headers", list));
  if (!u_is(u_get(result, "state"), "started")) {
    return socket_error(id, u_get(result, "error"));
  }
  zx_value link = zxv_record("id", id, "handle", u_get(result, "id"));
  zxv_set(sockets, key, link);
  return socket_poll(link, zxv_undefined());
}

static zx_value socket_write(zx_value kind, zx_value args) {
  int close = u_is(kind, "close"), ping = u_is(kind, "ping");
  zx_value id = u_at(args, close  ? 2
                           : ping ? 0
                                  : 1),
           handle = u_get(zxv_get(sockets, zxv_to_string(id)), "handle"),
           value = u_at(args, 0);
  if (!zxv_is_number(handle)) {
    return socket_error(id, zxv_string("Unknown WebSocket id"));
  }
  zx_value body = zxv_record("id", handle, "op", zxv_string(close ? "close" : "send"));
  if (close) {
    u_set(body, "code", value);
  } else if (u_is(kind, "text")) {
    u_set(body, "text", value);
  } else {
    u_set(body, "bytes",
          ping ? zxv_string("")
               : binary_text(u_is(kind, "blob") ? binary_data(value)
                                                : binary_from(value, "base64"),
                             "hex"));
  }
  zx_value result = socket_request(body);
  return u_is(u_get(result, "state"), "error")
             ? socket_error(id, u_get(result, "error"))
             : zxv_undefined();
}

static zx_value socket_blob_mode(zx_value enabled, zx_value args) {
  zxv_set(socket_blobs, zxv_to_string(u_at(args, 0)), enabled);
  return zxv_undefined();
}

static zx_value blob_codec;

static zx_value blob_encode(zx_value descriptor) {
  return binary_text(binary_data(descriptor), "base64");
}

static zx_value blob_decode(zx_value data) {
  return binary_store(binary_from(data, "base64"));
}

static zx_value blob_networking(void) {
  /* Both Networking entry points share the same per-runtime blob store. */
  blob_codec = zxv_record("encode", zxv_callback(blob_encode), "decode",
                          zxv_callback(blob_decode));
  return zxv_undefined();
}

static void install_binary(zx_value events) {
  binary_events = events;
  blob_networking();
  blobs = zxv_object();
  sockets = zxv_object();
  socket_blobs = zxv_object();
  byte_buffer = zxv_call0(zxv_import("ziran/bytes/buffer.c", "zx_buffer_constructor"));
  zx_value api = zxv_record("connect", zxv_bind(socket_open, zxv_null()), "send",
                            zxv_bind(socket_write, zxv_string("text")), "sendBinary",
                            zxv_bind(socket_write, zxv_string("binary")), "ping",
                            zxv_bind(socket_write, zxv_string("ping")), "close",
                            zxv_bind(socket_write, zxv_string("close")));
  event_module("WebSocketModule", api);
  u_set(native_modules, "BlobModule",
        zxv_record("getConstants", constants(zxv_object()), "addNetworkingHandler",
                   zxv_callback(blob_networking), "addWebSocketHandler",
                   zxv_bind(socket_blob_mode, zxv_boolean(1)), "removeWebSocketHandler",
                   zxv_bind(socket_blob_mode, zxv_boolean(0)), "sendOverSocket",
                   zxv_bind(socket_write, zxv_string("blob")), "createFromParts",
                   zxv_callback(blob_create), "release", zxv_callback(blob_release)));
  u_set(native_modules, "FileReaderModule",
        zxv_record("readAsText", zxv_bind(blob_read, zxv_boolean(0)), "readAsDataURL",
                   zxv_bind(blob_read, zxv_boolean(1))));
}
