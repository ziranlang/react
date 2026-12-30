/* The host reports entry and exit once per boundary. At the target, over
 * precedes enter and out precedes leave. Preserve any installed hover or
 * drag handler alongside these notifications. */
static zx_value pointer_data(zx_value packet, zx_value name) {
  zx_value event = zxv_object();
  merge(event, packet);
  zxv_delete_property(event, zxv_string("element"));
  zxv_delete_property(event, zxv_string("listener"));
  zx_value x = u_get(packet, "clientX"), y = u_get(packet, "clientY");
  u_set(event, "x", x);
  u_set(event, "pageX", x);
  u_set(event, "y", y);
  u_set(event, "pageY", y);
  u_set(event, "screenX", x);
  u_set(event, "screenY", y);
  /* The rest as PointerEvent.kt of React Native fills it. */
  int touch = !u_is(u_get(packet, "pointerType"), "mouse"),
      leaves = u_is(name, "onPointerUp") || u_is(name, "onPointerOut") ||
               u_is(name, "onPointerLeave"),
      contact = leaves ? u_is(name, "onPointerUp")
                       : u_is(name, "onPointerDown") || u_is(name, "onPointerCancel");
  double id = u_num(packet, "identifier"),
         held = leaves                                    ? 0
                : touch || contact                        ? 1
                : zxv_is_number(u_get(packet, "buttons")) ? u_num(packet, "buttons")
                                                          : 0;
  static const char *const none[] = {"tiltX", "tiltY", "twist", "tangentialPressure"};
  for (size_t i = 0; i < u_count(none); i++) {
    u_number(event, none[i], 0);
  }
  u_number(event, "pointerId", id);
  u_set(event, "isPrimary", zxv_boolean(id == 0));
  u_number(event, "width", 1);
  u_number(event, "height", 1);
  u_number(event, "buttons", held);
  u_number(event, "pressure", held != 0 ? 0.5 : 0);
  u_set(event, "metaKey", zxv_boolean(zxv_truth(u_get(packet, "metaKey"))));
  if (!touch && !contact) {
    /* No button went down or up. */
    u_number(event, "button", -1);
  }
  return event;
}

/* A contact follows the capture and bubble walk of the host's touch packet.
 * Its pointer event has independent cancellation state. Do not take the
 * host's drag handler, which would also capture ordinary button presses. */
static int pointer_contact(zx_value props, zx_value source, int kind, int capture) {
  static const char *const names[2][4] = {
      {"onPointerDown", NULL, "onPointerUp", "onPointerCancel"},
      {"onPointerDownCapture", NULL, "onPointerUpCapture", "onPointerCancelCapture"}};
  if (kind == 1) {
    return 0;
  }
  zx_value handler = u_get(props, names[capture][kind]);
  if (!u_is_function(handler)) {
    return 0;
  }
  zx_value event = u_get(source, "rnPointerEvent");
  if (u_is_undefined(event)) {
    zx_value name = zxv_string(names[0][kind]);
    event = target_event(name, pointer_data(source, name), EVENT_PHASED);
    u_set(source, "rnPointerEvent", event);
  }
  return notify_target(handler, event_from(event, source));
}

static zx_value pointer_told(zx_value binding, zx_value args) {
  zx_value handlers = u_get(binding, "handlers"), prior = u_get(binding, "prior"),
           event = pointer_data(u_at(args, 0), u_at(u_at(handlers, 0), 0));
  int changed = 0;
  for (size_t i = 0; i < u_length(handlers); i++) {
    zx_value pair = u_at(handlers, i), name = u_at(pair, 0);
    int boundary = u_is(name, "onPointerEnter") || u_is(name, "onPointerLeave");
    zx_value synthetic =
        target_event(name, event, boundary ? EVENT_BOUNDARY : EVENT_PHASED);
    event_from(synthetic, u_at(args, 0));
    changed |= notify_target(u_at(pair, 1), synthetic);
    changed |= notify_target(u_at(pair, 2), synthetic);
  }
  if (u_is_function(prior)) {
    zx_value result = zxv_call(prior, args);
    if (!changed || u_is_object(result)) {
      return result;
    }
  }
  return zxv_boolean(changed);
}

static void pointer_listeners(zx_value out, zx_value props) {
  static const char *const phases[][5] = {
      {"onPointerEnter", "onPointerOverCapture", "onPointerOver",
       "onPointerEnterCapture", "onPointerEnter"},
      {"onPointerMove", "onPointerMoveCapture", "onPointerMove", NULL, NULL},
      {"onPointerLeave", "onPointerOutCapture", "onPointerOut", "onPointerLeaveCapture",
       "onPointerLeave"}};
  for (size_t i = 0; i < u_count(phases); i++) {
    zx_value handlers = zxv_array();
    for (size_t j = 1; j < 5 && phases[i][j]; j += 2) {
      zx_value capture = u_get(props, phases[i][j]),
               bubble = u_get(props, phases[i][j + 1]);
      if (u_is_function(capture) || u_is_function(bubble)) {
        u_push(handlers, zxv_list(zxv_string(phases[i][j + 1]), capture, bubble));
      }
    }
    if (u_length(handlers)) {
      const char *key = phases[i][0];
      u_set(out, key,
            zxv_bind(pointer_told,
                     zxv_record("handlers", handlers, "prior", u_get(out, key))));
    }
  }
}
