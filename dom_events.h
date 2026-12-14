/* One listener per event type and physical container. Walk logical parents
 * for dispatch, including when a portal lives outside the root's DOM tree. */
static zx_value event_type(zx_value name, zx_value frame) {
  if (u_is(name, "onChange")) {
    zx_value tag = u_get(frame, "type"), type = u_get(u_get(frame, "props"), "type");
    if (u_is(tag, "textarea") || (u_is(tag, "input") && !u_is(type, "checkbox") &&
                                  !u_is(type, "radio") && !u_is(type, "file"))) {
      return zxv_string("input");
    }
  }
  if (u_is(name, "onDoubleClick")) {
    return zxv_string("dblclick");
  }
  zx_value suffix = zxv_method1(name, "slice", zxv_number(2));
  return zxv_method0(suffix, "toLowerCase");
}

static zx_value event_prevent(zx_value event, zx_value args) {
  (void)args;
  zxv_method0(u_get(event, "nativeEvent"), "preventDefault");
  u_set(event, "defaultPrevented", zxv_boolean(1));
  return zxv_undefined();
}

static zx_value event_stop(zx_value event, zx_value args) {
  (void)args;
  u_set(event, "stopped", zxv_boolean(1));
  zxv_method0(u_get(event, "nativeEvent"), "stopPropagation");
  return zxv_undefined();
}

static zx_value event_frame(zx_value frame, zx_value target) {
  if (zxv_equal(u_get(frame, "node"), target)) {
    return frame;
  }
  zx_value order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    zx_value child = u_at(order, i);
    if (!missing(u_get(child, "container"))) {
      continue;
    }
    zx_value found = event_frame(child, target);
    if (!missing(found)) {
      return found;
    }
  }
  return zxv_undefined();
}

static zx_value dispatch_dom_event(zx_value binding, zx_value args) {
  zx_value native = u_at(args, 0), target = u_get(native, "target");
  if (u_is_function(u_get(native, "composedPath"))) {
    zx_value path = zxv_method0(native, "composedPath");
    if (u_length(path) && !zxv_equal(u_at(path, 0), target)) {
      /* A composed event has already crossed a shadow boundary. The portal's
       * own listener dispatches it with the actual target. */
      return zxv_undefined();
    }
  }
  zx_value frame = event_frame(binding, target);
  if (missing(frame)) {
    return zxv_undefined();
  }
  zx_value origin = frame;
  zx_value event = zxv_object(), type = u_get(native, "type");
  const char *fields[] = {"target",       "type",
                          "key",          "code",
                          "altKey",       "ctrlKey",
                          "metaKey",      "shiftKey",
                          "pointerType",  "button",
                          "clientX",      "clientY",
                          "dataTransfer", "defaultPrevented"};
  for (size_t i = 0; i < u_count(fields); i++) {
    u_set(event, fields[i], u_get(native, fields[i]));
  }
  u_set(event, "nativeEvent", native);
  u_set(event, "preventDefault", zxv_bind(event_prevent, event));
  u_set(event, "stopPropagation", zxv_bind(event_stop, event));
  while (u_is_object(frame)) {
    zx_value handlers = u_get(frame, "handlers");
    if (u_is_object(handlers)) {
      zx_value names = zxv_get(handlers, type);
      for (size_t i = 0; i < u_length(names); i++) {
        zx_value name = u_at(names, i);
        u_set(event, "type", u_is(name, "onChange") ? zxv_string("change") : type);
        u_set(event, "currentTarget", u_get(frame, "node"));
        zxv_call1(zxv_get(u_get(frame, "props"), name), event);
      }
    }
    if (zxv_truth(u_get(event, "stopped")) || u_is(type, "mouseenter") ||
        u_is(type, "mouseleave") || u_is(type, "pointerleave") ||
        u_is(type, "pointerenter")) {
      break;
    }
    frame = u_get(frame, "parent");
  }
  u_set(event, "currentTarget", zxv_null());
  if (u_is(type, "submit") && u_is(u_get(origin, "type"), "form")) {
    submit_form(origin, native);
  }
  return zxv_undefined();
}

static void dom_handler(zx_value frame, zx_value name) {
  zx_value type = event_type(name, frame), handlers = u_get(frame, "handlers");
  if (!u_is_object(handlers)) {
    handlers = zxv_object();
    u_set(frame, "handlers", handlers);
  }
  zx_value names = zxv_get(handlers, type);
  if (!zxv_is_array(names)) {
    names = zxv_array();
    zxv_set(handlers, type, names);
  }
  u_push(names, name);
  zxv_set(u_get(u_get(frame, "dom"), "events"), type, zxv_boolean(1));
}

static void dom_unlisten(zx_value frame) {
  zx_value types = u_get(frame, "listening"), handler = u_get(frame, "listener");
  for (size_t i = 0; i < u_length(types); i++) {
    zxv_method3(u_get(frame, "container"), "removeEventListener", u_at(types, i),
                handler, zxv_boolean(1));
  }
  u_set(frame, "listening", zxv_undefined());
}

static void dom_listen(zx_value frame) {
  zx_value types = zxv_keys(u_get(u_get(frame, "dom"), "events"));
  if (same_deps(types, u_get(frame, "listening"))) {
    return;
  }
  dom_unlisten(frame);
  zx_value handler = zxv_bind(dispatch_dom_event, frame);
  u_set(frame, "listener", handler);
  u_set(frame, "listening", types);
  for (size_t i = 0; i < u_length(types); i++) {
    zxv_method3(u_get(frame, "container"), "addEventListener", u_at(types, i), handler,
                zxv_boolean(1));
  }
}
