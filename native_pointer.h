/* The host reports entry and exit once per boundary. At the target, over
 * precedes enter and out precedes leave. Preserve any installed hover or
 * drag handler alongside these notifications. */
static zx_value pointer_data(zx_value packet) {
  zx_value event = zxv_object();
  merge(event, packet);
  zxv_delete_property(event, zxv_string("element"));
  zxv_delete_property(event, zxv_string("listener"));
  zx_value x = u_get(packet, "clientX"), y = u_get(packet, "clientY");
  u_set(event, "x", x);
  u_set(event, "pageX", x);
  u_set(event, "y", y);
  u_set(event, "pageY", y);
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
    event =
        target_event(zxv_string(names[0][kind]), pointer_data(source), EVENT_PHASED);
    u_set(source, "rnPointerEvent", event);
  }
  return notify_target(handler, event_from(event, source));
}

static zx_value pointer_told(zx_value binding, zx_value args) {
  zx_value event = pointer_data(u_at(args, 0));
  zx_value handlers = u_get(binding, "handlers"), prior = u_get(binding, "prior");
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
