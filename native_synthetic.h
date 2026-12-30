/* Fabric dispatches native callbacks as cancelable EventTarget events. Direct
 * registrations have one target listener. Phased registrations share one
 * event across the target's capture and bubble listeners. */
static zx_value native_event_prototype;

static zx_value event_prevent(zx_value unused, zx_value args) {
  (void)unused;
  zx_value event = u_at(args, 0);
  if (zxv_truth(u_get(event, "cancelable"))) {
    u_set(event, "defaultPrevented", zxv_boolean(1));
  }
  return zxv_undefined();
}

static zx_value event_stop(zx_value unused, zx_value args) {
  (void)unused;
  u_set(u_at(args, 0), "cancelBubble", zxv_boolean(1));
  return zxv_undefined();
}

static zx_value event_status(zx_value key, zx_value args) {
  return zxv_get(u_at(args, 0), key);
}

static zx_value event_persist(zx_value unused, zx_value args) {
  /* Like React Native's EventTarget, ZX never pools dispatched events. */
  (void)unused;
  (void)args;
  return zxv_undefined();
}

static void install_event_methods(void) {
  native_event_prototype =
      zxv_record("preventDefault",
                 zxv_bind_receiver(event_prevent, zxv_undefined(),
                                   zxv_string("preventDefault"), zxv_number(0)),
                 "stopPropagation",
                 zxv_bind_receiver(event_stop, zxv_undefined(),
                                   zxv_string("stopPropagation"), zxv_number(0)),
                 "persist",
                 zxv_bind_receiver(event_persist, zxv_undefined(),
                                   zxv_string("persist"), zxv_number(0)),
                 "isDefaultPrevented",
                 zxv_bind_receiver(event_status, zxv_string("defaultPrevented"),
                                   zxv_string("isDefaultPrevented"), zxv_number(0)),
                 "isPropagationStopped",
                 zxv_bind_receiver(event_status, zxv_string("cancelBubble"),
                                   zxv_string("isPropagationStopped"), zxv_number(0)));
}

enum { EVENT_DIRECT, EVENT_PHASED, EVENT_BOUNDARY };

/* What EVENT gives as `target` and `currentTarget`: the views whose elements have the
 * attributes HIT and OWN. */
static void event_views(zx_value event, zx_value hit, zx_value own);

/* The same for an event of the host, which names both. */
static zx_value event_from(zx_value event, zx_value source) {
  zx_value hit = u_get(source, "element"), own = u_get(source, "listener");
  event_views(event, hit, u_is_object(own) ? own : hit);
  return event;
}

static zx_value target_event(zx_value name, zx_value payload, int mode) {
  zx_value config;
  if (mode == EVENT_DIRECT) {
    config = zxv_record("registrationName", name);
  } else {
    zx_value phases =
        zxv_record("bubbled", name, "captured", u_suffix(name, "Capture"));
    if (mode == EVENT_BOUNDARY) {
      u_set(phases, "skipBubbling", zxv_boolean(1));
    }
    config = zxv_record("phasedRegistrationNames", phases);
  }
  zx_value type = zxv_method0(zxv_method1(name, "slice", zxv_number(2)), "toLowerCase");
  zx_value stamp = u_get(payload, "timeStamp");
  if (!zxv_is_number(stamp)) {
    stamp = u_get(payload, "timestamp");
  }
  zx_value event = zxv_record(
      "nativeEvent", payload, "type", type, "dispatchConfig", config, "bubbles",
      zxv_boolean(mode == EVENT_PHASED), "eventPhase", zxv_number(2), "isTrusted",
      zxv_boolean(1), "cancelable", zxv_boolean(1), "defaultPrevented", zxv_boolean(0),
      "cancelBubble", zxv_boolean(0), "timeStamp",
      zxv_is_number(stamp) ? stamp : zxv_number(zxv_now()));
  zxv_set_prototype(event, native_event_prototype);
  return event;
}

static zx_value react_updates;

static int notify_target(zx_value handler, zx_value event) {
  if (!u_is_function(handler) || zxv_truth(u_get(event, "cancelBubble"))) {
    return 0;
  }
  zx_value before = zxv_call0(react_updates);
  zxv_call1(handler, event);
  return !zxv_equal(before, zxv_call0(react_updates));
}
