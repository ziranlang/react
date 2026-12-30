static zx_value bar_stack, bar_defaults;

static zx_value bar_entry(zx_value props) {
  zx_value entry = zxv_object(), style = u_get(props, "barStyle"),
           hidden = u_get(props, "hidden"),
           transition = u_get(props, "showHideTransition"),
           animated = zxv_boolean(zxv_truth(u_get(props, "animated")));
  u_set(entry, "barStyle",
        u_is_undefined(style) || u_is_null(style)
            ? zxv_null()
            : zxv_record("value", style, "animated", animated));
  u_set(entry, "hidden",
        u_is_undefined(hidden) || u_is_null(hidden)
            ? zxv_null()
            : zxv_record("value", hidden, "animated", animated, "transition",
                         zxv_is_string(transition) ? transition : zxv_string("fade")));
  return entry;
}

static zx_value bar_shown, bar_hidden, bar_turn;

/* Android gets the state of both at once. */
static zx_value bar_native(zx_value key, zx_value args) {
  zxv_set(bar_shown, key, u_at(args, 0));
  return host_sync(zxv_string("statusBar"), zxv_list(bar_shown));
}

static zx_value bar_style(zx_value style) {
  if (!u_is(style, "auto")) {
    return style;
  }
  int dark = u_is(color_scheme(), "dark");
  return zxv_string(dark ? "light-content" : "dark-content");
}

/* As in React Native, the phone hears once of all changes in a turn, and of the hiding
 * only if that is different. */
static zx_value bar_tell(zx_value turn, zx_value args) {
  (void)args;
  if (!zxv_equal(turn, bar_turn)) {
    return zxv_undefined();
  }
  zx_value merged = zxv_object();
  merge(merged, bar_defaults);
  for (size_t i = 0; i < u_length(bar_stack); i++) {
    zx_value entry = u_at(bar_stack, i), names = zxv_keys(entry);
    for (size_t j = 0; j < u_length(names); j++) {
      zx_value part = zxv_get(entry, u_at(names, j));
      if (u_is_object(part)) {
        zxv_set(merged, u_at(names, j), u_get(part, "value"));
      }
    }
  }
  zx_value hidden = u_get(merged, "hidden");
  ask_module("StatusBarManager", "setStyle",
             zxv_list(bar_style(u_get(merged, "barStyle"))));
  if (!zxv_equal(hidden, bar_hidden)) {
    ask_module("StatusBarManager", "setHidden", zxv_list(hidden));
  }
  bar_hidden = hidden;
  return zxv_undefined();
}

static void bar_apply(void) {
  bar_turn = zxv_number(u_value_number(bar_turn) + 1);
  after_delay(0, bar_tell, bar_turn);
}

static zx_value bar_push(zx_value props) {
  zx_value entry = bar_entry(props);
  u_push(bar_stack, entry);
  bar_apply();
  return entry;
}

static zx_value bar_pop(zx_value entry) {
  zx_value keep = zxv_array();
  for (size_t i = 0; i < u_length(bar_stack); i++) {
    if (!zxv_equal(entry, u_at(bar_stack, i))) {
      u_push(keep, u_at(bar_stack, i));
    }
  }
  bar_stack = keep;
  bar_apply();
  return zxv_undefined();
}

static zx_value bar_replace(zx_value entry, zx_value props) {
  zx_value next = bar_entry(props);
  for (size_t i = 0; i < u_length(bar_stack); i++) {
    if (zxv_equal(entry, u_at(bar_stack, i))) {
      zxv_set(bar_stack, zxv_number(i), next);
      bar_apply();
      break;
    }
  }
  return next;
}

static zx_value bar_imperative(zx_value key, zx_value args) {
  zx_value value = u_at(args, 0);
  int hides = u_is(key, "hidden");
  zxv_set(bar_defaults, key, value);
  return ask_module("StatusBarManager", hides ? "setHidden" : "setStyle",
                    zxv_list(hides ? value : bar_style(value)));
}

static zx_value bar_scheme(zx_value unused, zx_value args) {
  (void)unused;
  (void)args;
  bar_apply();
  return zxv_undefined();
}

static zx_value bar_remove(zx_value slot, zx_value args) {
  (void)args;
  zxv_method0(u_get(slot, "scheme"), "remove");
  return bar_pop(u_get(slot, "current"));
}

static zx_value bar_mount(zx_value slot, zx_value args) {
  (void)args;
  /* The style "auto" follows the colors of the system. */
  u_set(slot, "scheme",
        observe_system(zxv_string("getColorScheme"),
                       zxv_list(zxv_bind(bar_scheme, zxv_undefined()))));
  return zxv_bind(bar_remove, slot);
}

static zx_value bar_update(zx_value binding, zx_value args) {
  (void)args;
  zx_value slot = u_get(binding, "slot"), entry = u_get(slot, "current"),
           props = u_get(binding, "props");
  u_set(slot, "current",
        u_is_object(entry) ? bar_replace(entry, props) : bar_push(props));
  return zxv_undefined();
}

static zx_value bar_component(zx_value props) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null());
  zxv_call2(system_effect, zxv_bind(bar_mount, slot), zxv_array());
  zxv_call2(system_effect,
            zxv_bind(bar_update, zxv_record("slot", slot, "props", props)),
            zxv_list(u_get(props, "hidden"), u_get(props, "barStyle")));
  class_reference(props);
  return zxv_null();
}

static zx_value status_bar(void) {
  bar_stack = zxv_array();
  bar_shown = zxv_object();
  bar_hidden = zxv_undefined();
  bar_turn = zxv_number(0);
  bar_defaults =
      zxv_record("hidden", zxv_boolean(0), "barStyle", zxv_string("default"));
  zx_value api = zxv_call1(wrap_component, zxv_callback(bar_component));
  u_set(api, "pushStackEntry", zxv_callback(bar_push));
  u_set(api, "popStackEntry", zxv_callback(bar_pop));
  u_set(api, "replaceStackEntry", zxv_callback(bar_replace));
  u_set(api, "setHidden", zxv_bind(bar_imperative, zxv_string("hidden")));
  u_set(api, "setBarStyle", zxv_bind(bar_imperative, zxv_string("barStyle")));
  if (zxv_truth(android_host)) {
    zxv_define_property(api, zxv_string("currentHeight"),
                        zxv_record("get", host_method("barHeight")));
  }
  return api;
}

static zx_value trace_serial;

static int trace_active(void) {
  return zxv_truth(android_host) &&
         zxv_truth(host_sync(zxv_string("traceEnabled"), zxv_array()));
}

static zx_value trace_enabled(void) {
  return zxv_boolean(trace_active());
}

static zx_value trace_call(zx_value name, zx_value callback) {
  if (!trace_active()) {
    return zxv_call0(callback);
  }
  host_sync(zxv_string("beginEvent"), zxv_list(u_eval(name)));
  zx_value outcome = zxv_protect(callback);
  host_sync(zxv_string("endEvent"), zxv_array());
  if (!zxv_truth(u_at(outcome, 0))) {
    zxv_throw(u_at(outcome, 1));
  }
  return u_at(outcome, 1);
}

static zx_value trace_event(zx_value op, zx_value args) {
  zx_value result = zxv_undefined();
  if (u_is(op, "beginAsyncEvent")) {
    result = trace_serial;
    if (trace_active()) {
      trace_serial = zxv_number(u_value_number(trace_serial) + 1);
    }
  }
  if (trace_active()) {
    zx_value payload = zxv_array();
    if (!u_is(op, "endEvent")) {
      u_push(payload, u_eval(u_at(args, 0)));
    }
    if (u_is(op, "beginAsyncEvent")) {
      u_push(payload, result);
    } else if (u_is(op, "endAsyncEvent") || u_is(op, "counterEvent")) {
      u_push(payload, u_at(args, 1));
    }
    host_sync(op, payload);
  }
  return result;
}

static zx_value layout_ignored(void);

static zx_value systrace(void) {
  trace_serial = zxv_number(0);
  zx_value api = zxv_record("isEnabled", zxv_callback(trace_enabled), "trace",
                            zxv_callback(trace_call));
  u_set(api, "setEnabled", zxv_callback(layout_ignored));
  const char *methods[] = {"beginEvent", "endEvent", "beginAsyncEvent", "endAsyncEvent",
                           "counterEvent"};
  for (size_t i = 0; i < u_count(methods); i++) {
    u_set(api, methods[i], zxv_bind(trace_event, zxv_string(methods[i])));
  }
  return api;
}
