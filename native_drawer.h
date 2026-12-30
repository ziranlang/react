/* Navigation belongs to the same React tree as the application. The dialog
 * stack owns Back and focus while the panel is visible. */
static zx_value drawer_imperative, drawer_base;

static zx_value drawer_progress(zx_value state, zx_value args) {
  zx_value offset = u_get(u_at(args, 0), "value");
  zxv_call1(u_get(state, "set"), offset);
  if (u_is(u_get(u_get(state, "props"), "keyboardDismissMode"), "on-drag")) {
    leave_field();
  }
  zx_value host = u_get(state, "host"),
           payload = zxv_record("offset", offset, "target", u_get(host, "_nativeTag")),
           event = target_event(zxv_string("onDrawerSlide"), payload, EVENT_DIRECT);
  event_views(event, zxv_undefined(), zxv_undefined());
  u_set(u_get(event, "_views"), "target", host);
  u_set(u_get(event, "_views"), "currentTarget", host);
  return call_responder(u_get(state, "props"), "onDrawerSlide", event);
}

static zx_value drawer_cleanup(zx_value state, zx_value args) {
  (void)args;
  zx_value value = u_get(state, "value");
  anim_finish(value, 0);
  anim_clear(value, zxv_undefined());
  return zxv_undefined();
}

static zx_value drawer_mount(zx_value state, zx_value args) {
  (void)args;
  anim_listen(u_get(state, "value"), zxv_list(zxv_bind(drawer_progress, state)));
  return zxv_bind(drawer_cleanup, state);
}

static zx_value drawer_done(zx_value state, zx_value args) {
  if (zxv_truth(u_get(u_at(args, 0), "finished"))) {
    zx_value props = u_get(state, "props");
    int open = u_num(state, "target") > 0;
    zx_value fn = u_get(props, open ? "onDrawerOpen" : "onDrawerClose");
    if (open != zxv_truth(u_get(state, "open"))) {
      u_set(state, "open", zxv_boolean(open));
      if (u_is_function(fn)) {
        zxv_call0(fn);
      }
    }
    call_responder(props, "onDrawerStateChanged", zxv_string("Idle"));
  }
  return zxv_undefined();
}

static zx_value drawer_show(zx_value state, int open) {
  zx_value props = u_get(state, "props"), value = u_get(state, "value");
  if (open == u_num(state, "target") && !zxv_truth(u_get(state, "dragging"))) {
    return zxv_undefined();
  }
  u_number(state, "target", open);
  u_set(state, "dragging", zxv_boolean(0));
  call_responder(props, "onDrawerStateChanged", zxv_string("Settling"));
  zx_value config =
      zxv_record("toValue", zxv_number(open), "duration", zxv_number(220));
  zx_value animation = anim_driver(zxv_string("timing"), zxv_list(value, config));
  return zxv_method1(animation, "start", zxv_bind(drawer_done, state));
}

static zx_value drawer_open(zx_value state, zx_value args) {
  (void)args;
  return drawer_show(state, 1);
}

static zx_value drawer_close(zx_value state, zx_value args) {
  (void)args;
  return drawer_show(state, 0);
}

/* The view behind the drawer, whose handle also opens and closes it. */
static zx_value drawer_attach(zx_value state, zx_value args) {
  zx_value host = u_at(args, 0);
  if (u_is_object(host)) {
    u_set(host, "openDrawer", zxv_bind(drawer_open, state));
    u_set(host, "closeDrawer", zxv_bind(drawer_close, state));
    u_set(state, "host", host);
  }
  return zxv_undefined();
}

static zx_value drawer_handle(zx_value state, zx_value args) {
  (void)args;
  return u_get(state, "host");
}

static zx_value drawer_lock(zx_value state, zx_value args) {
  (void)args;
  zx_value lock = u_get(u_get(state, "props"), "drawerLockMode");
  if (u_is(lock, "locked-open") || u_is(lock, "locked-closed")) {
    drawer_show(state, u_is(lock, "locked-open"));
  }
  return zxv_undefined();
}

static zx_value drawer_dismiss(zx_value state, zx_value args) {
  (void)args;
  if (!u_is(u_get(u_get(state, "props"), "drawerLockMode"), "locked-open")) {
    drawer_show(state, 0);
  }
  return zxv_undefined();
}

static zx_value drawer_drag(zx_value binding, zx_value args) {
  zx_value state = u_get(binding, "state"), op = u_get(binding, "op"),
           event = u_at(args, 0), props = u_get(state, "props");
  if (u_is(op, "down")) {
    u_set(state, "start", event);
    return zxv_boolean(0);
  }
  zx_value start = u_get(state, "start");
  if (!u_is_object(start)) {
    return zxv_boolean(0);
  }
  double dx = u_num(event, "clientX") - u_num(start, "clientX"),
         dy = u_num(event, "clientY") - u_num(start, "clientY");
  if (u_is(u_get(props, "drawerPosition"), "right")) {
    dx = -dx;
  }
  int open = zxv_truth(u_get(state, "open"));
  if (u_is(op, "move")) {
    if (!zxv_truth(u_get(state, "dragging")) && fabs(dx) > 8 && fabs(dx) > fabs(dy)) {
      u_set(state, "dragging", zxv_boolean(1));
      if (u_is(u_get(props, "keyboardDismissMode"), "on-drag")) {
        leave_field();
      }
      call_responder(props, "onDrawerStateChanged", zxv_string("Dragging"));
    }
    return zxv_boolean(0);
  }
  u_set(state, "start", zxv_undefined());
  int changed = u_is(op, "up") && fabs(dx) > fabs(dy) && (open ? dx < -32 : dx > 32);
  return drawer_show(state, changed ? !open : open);
}

static void drawer_gesture(zx_value attrs, zx_value state) {
  const char *events[] = {"onPointerDown", "onPointerMove", "onPointerUp",
                          "onPointerCancel"};
  const char *ops[] = {"down", "move", "up", "cancel"};
  for (size_t i = 0; i < u_count(events); i++) {
    u_set(attrs, events[i],
          zxv_bind(drawer_drag, zxv_record("state", state, "op", zxv_string(ops[i]))));
  }
}

static zx_value drawer_view(zx_value props) {
  zx_value state = zxv_call1(gesture_ref, zxv_null()),
           offset = zxv_call1(state_hook, zxv_number(0));
  if (!u_is_object(u_get(state, "value"))) {
    u_set(state, "value", anim_value(zxv_number(0)));
    u_set(state, "attach", zxv_bind(drawer_attach, state));
  }
  u_set(state, "props", props);
  u_set(state, "set", u_at(offset, 1));
  zx_value lock = u_get(props, "drawerLockMode");
  zxv_call2(manager_layout, zxv_bind(drawer_mount, state), zxv_array());
  zxv_call3(drawer_imperative, u_get(props, "ref"), zxv_bind(drawer_handle, state),
            zxv_array());
  zxv_call2(system_effect, zxv_bind(drawer_lock, state), zxv_list(lock));
  zx_value attrs = zxv_object(), body = zxv_array(), items = content(props);
  merge(attrs, props);
  for (size_t i = 0; i < u_length(items); i++) {
    u_push(body, u_at(items, i));
  }
  int right = u_is(u_get(props, "drawerPosition"), "right"),
      unlocked = !u_is(lock, "locked-closed") && !u_is(lock, "locked-open");
  double progress = u_at_number(offset, 0);
  if (progress <= 0 && unlocked) {
    zx_value edge = zxv_record(
        "style",
        zxv_string(right ? "position:absolute;right:0;top:0;height:100%;width:20px;"
                         : "position:absolute;left:0;top:0;height:100%;width:20px;"));
    drawer_gesture(edge, state);
    u_push(body, u_element(zxv_string("div"), edge, zxv_array()));
  } else if (progress > 0) {
    zx_value screen = window_size(), color = u_get(props, "drawerBackgroundColor"),
             dismiss = zxv_bind(drawer_dismiss, state);
    double width = u_num(screen, "width"),
           panel = u_max(
               1, u_min(width, anim_num(props, "drawerWidth", u_min(320, width - 56))));
    zx_value overlay = zxv_record("open", zxv_boolean(1), "aria-modal", zxv_boolean(1),
                                  "onCancel", dismiss, "width", zxv_number(width));
    zx_value style =
        zxv_record("width", zxv_number(width), "height", u_get(screen, "height"),
                   "padding", zxv_number(0), "margin", zxv_number(0), "borderWidth",
                   zxv_number(0), "backgroundColor", zxv_string("transparent"));
    u_set(style, "maxWidth", zxv_number(width));
    u_set(style, "maxHeight", u_get(screen, "height"));
    u_set(style, "display", zxv_string("flex"));
    u_set(style, "flexDirection", zxv_string("row"));
    u_set(overlay, "style", style_text(style));
    zx_value shade = zxv_record(
        "style",
        style_text(zxv_record("width", zxv_number(width - progress * panel), "height",
                              u_get(screen, "height"), "backgroundColor",
                              rgba_text(0, 0, 0, .32 * progress))),
        "onClick", dismiss);
    zx_value panel_style = zxv_record(
        "display", zxv_string("flex"), "flexDirection", zxv_string("column"), "width",
        zxv_number(progress * panel), "height", u_get(screen, "height"), "overflow",
        zxv_string("hidden"), "backgroundColor",
        u_is_undefined(color) ? zxv_string("white") : color);
    zx_value nav = zxv_record("style", style_text(panel_style));
    if (unlocked) {
      drawer_gesture(nav, state);
    }
    zx_value inner_style = zxv_record("width", zxv_number(panel), "marginLeft",
                                      zxv_number(right ? 0 : (progress - 1) * panel));
    zx_value inner =
        view(zxv_record("style", inner_style, "children",
                        u_children(zxv_call0(u_get(props, "renderNavigationView")))));
    zx_value outside = u_element(zxv_string("div"), shade, zxv_array()),
             inside = u_element(zxv_string("div"), nav, u_children(inner));
    zx_value children = right ? zxv_list(outside, inside) : zxv_list(inside, outside);
    u_push(body, u_element(zxv_string("dialog"), overlay, children));
  }
  u_set(attrs, "ref", u_get(state, "attach"));
  return u_element(drawer_base, attrs, body);
}
