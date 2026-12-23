/* A refresh is controlled by the parent. A drag beginning further down in
 * the document remains a normal scroll, even if it reaches the top. */
static zx_value refresh_control(zx_value props) {
  zx_value attrs = zxv_record("refreshOptions", props), children = zxv_array();
  if (zxv_truth(u_get(props, "refreshing"))) {
    zx_value colors = u_get(props, "colors"),
             color = u_length(colors) ? u_at(colors, 0) : u_get(props, "tintColor");
    u_push(children,
           zxv_call1(require_component(zxv_string("RCTActivityIndicatorView")),
                     zxv_record("color", color, "size", u_get(props, "size"))));
    u_set(
        attrs, "style",
        zxv_string(
            "display:flex;align-items:center;justify-content:center;min-height:40px;"));
  } else {
    u_set(attrs, "style", zxv_string("display:none;"));
  }
  return u_element(zxv_string("div"), attrs, children);
}

static zx_value scroll_delta;

static zx_value pull_packet(zx_value binding, zx_value args) {
  zx_value state = u_get(binding, "state"), op = u_get(binding, "op"),
           event = u_at(args, 0), config = u_get(state, "config");
  if (u_is(op, "scroll")) {
    zx_value target = u_get(event, "currentTarget");
    u_set(state, "top", u_get(target, "scrollTop"));
    zx_value handler = u_get(state, "handler");
    if (u_is_function(handler)) {
      return scroll_reported(handler, target);
    }
  } else if (u_is(op, "down")) {
    u_set(state, "start", u_num(state, "top") <= 0 ? event : zxv_undefined());
    u_set(state, "lastY", u_get(event, "clientY"));
  } else if (u_is(op, "move")) {
    double dy = u_num(state, "lastY") - u_num(event, "clientY");
    u_set(state, "lastY", u_get(event, "clientY"));
    if (dy && zxv_truth(android_host)) {
      zxv_call2(scroll_delta, zxv_number(round(dy)), u_get(state, "id"));
    }
    if (u_num(state, "top") > 0) {
      u_set(state, "start", zxv_undefined());
    }
    return zxv_boolean(0);
  } else {
    zx_value start = u_get(state, "start");
    u_set(state, "start", zxv_undefined());
    if (u_is(op, "up") && u_is_object(start) &&
        !zxv_truth(u_get(config, "refreshing")) &&
        !zxv_equal(u_get(config, "enabled"), zxv_boolean(0))) {
      double dy = u_num(event, "clientY") - u_num(start, "clientY"),
             dx = u_num(event, "clientX") - u_num(start, "clientX");
      if (dy >= 64 && dy > fabs(dx) && u_is_function(u_get(config, "onRefresh"))) {
        zxv_call0(u_get(config, "onRefresh"));
      }
    }
  }
  return zxv_undefined();
}

static zx_value refresh_view(zx_value props) {
  zx_value state = zxv_call1(gesture_ref, zxv_null()),
           control = u_read(props, "refreshControl"), extra = zxv_object();
  zx_value config = u_get(u_get(control, "props"), "refreshOptions");
  u_set(state, "config", config);
  u_set(state, "handler", u_get(props, "onScroll"));
  zx_value id = view_id(props);
  if (!zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  if (!zxv_is_string(id)) {
    if (!zxv_is_string(u_get(state, "generated"))) {
      last_handle = zxv_number(u_value_number(last_handle) + 1);
      u_set(state, "generated",
            zxv_concat(zxv_string("rn-scroll-"), zxv_to_string(last_handle)));
    }
    id = u_get(state, "generated");
  }
  u_set(state, "id", id);
  u_set(extra, "id", id);
  const char *events[] = {"onScroll", "onPointerDown", "onPointerUp", "onPointerCancel",
                          "onPointerMove"};
  const char *ops[] = {"scroll", "down", "up", "cancel", "move"};
  for (size_t i = 0; i < u_count(events); i++) {
    u_set(extra, events[i],
          zxv_bind(pull_packet, zxv_record("state", state, "op", zxv_string(ops[i]))));
  }
  zx_value children = zxv_list(control), items = content(props);
  for (size_t i = 0; i < u_length(items); i++) {
    u_push(children, u_at(items, i));
  }
  return scroll_element(props, children, extra);
}

static zx_value refreshing_scroll;

static zx_value managed_scroll(zx_value props) {
  if (zxv_truth(u_get(props, "refreshControl")) &&
      !zxv_truth(u_get(props, "horizontal"))) {
    return zxv_call1(refreshing_scroll, props);
  }
  return scroll_view(props);
}

static zx_value ripple_spec(zx_value color, zx_value borderless, zx_value radius) {
  return zxv_record("type", zxv_string("RippleAndroid"), "color", process_color(color),
                    "borderless", borderless, "rippleRadius", radius);
}

static zx_value selectable(zx_value borderless, zx_value args) {
  return zxv_record("type", zxv_string("ThemeAttrAndroid"), "attribute",
                    zxv_string(zxv_truth(borderless)
                                   ? "selectableItemBackgroundBorderless"
                                   : "selectableItemBackground"),
                    "rippleRadius", u_at(args, 0));
}

static zx_value foreground_available(void) {
  return zxv_boolean(zxv_truth(android_host) && u_num(system_info(), "version") >= 23);
}

static zx_value ripple_release(zx_value binding, zx_value args) {
  zx_value id = u_get(binding, "id");
  host_sync(zxv_string("releaseRipple"), zxv_list(id));
  return call_responder(u_get(binding, "props"), "onPressOut", u_at(args, 0));
}

static zx_value ripple_down(zx_value binding, zx_value args) {
  zx_value id = u_get(binding, "id"), box = zxv_bounds(id),
           point = u_get(u_at(args, 0), "nativeEvent"), props = u_get(binding, "props"),
           spec = u_get(props, "background");
  if (!u_is_object(spec)) {
    spec = zxv_object();
  }
  if (u_is_object(box)) {
    zx_value color = u_get(spec, "color"), borderless = u_get(spec, "borderless");
    if (!zxv_is_number(color)) {
      color = process_color(color);
    }
    if (u_is(u_get(spec, "attribute"), "selectableItemBackgroundBorderless")) {
      borderless = zxv_boolean(1);
    }
    host_sync(zxv_string("startRipple"),
              zxv_list(id, box, u_get(point, "pageX"), u_get(point, "pageY"), color,
                       borderless, u_get(spec, "rippleRadius")));
  }
  return call_responder(props, "onPressIn", u_at(args, 0));
}

static zx_value ripple_view(zx_value props) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null()), child = only_component(props);
  if (u_is_null(u_get(slot, "current"))) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    u_set(slot, "current",
          zxv_concat(zxv_string("rn-feedback-"), zxv_to_string(last_handle)));
  }
  int component = u_is_object(child);
  zx_value node = component ? child : touch_without_feedback(props),
           attrs = u_get(node, "props"),
           id = component ? view_id(props) : u_get(attrs, "id"), config = zxv_object();
  if (component && !zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  if (component && !zxv_is_string(id)) {
    id = view_id(attrs);
  }
  if (!zxv_is_string(id)) {
    id = u_get(slot, "current");
  }
  zx_value binding = zxv_record("id", id, "props", props);
  merge(config, props);
  u_set(config, "onPressIn", zxv_bind(ripple_down, binding));
  u_set(config, "onPressOut", zxv_bind(ripple_release, binding));
  if (component) {
    u_set(config, "id", id);
    return component_child(config, child);
  }
  u_set(attrs, "id", id);
  capture_press(attrs, config);
  return node;
}

static zx_value touch_native(void) {
  zx_value api = zxv_call1(wrap_component, zxv_callback(ripple_view));
  u_set(api, "Ripple", optional_args(zxv_callback(ripple_spec)));
  u_set(api, "SelectableBackground", zxv_bind(selectable, zxv_boolean(0)));
  u_set(api, "SelectableBackgroundBorderless", zxv_bind(selectable, zxv_boolean(1)));
  u_set(api, "canUseNativeForeground", zxv_callback(foreground_available));
  return api;
}
