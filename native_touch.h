/* Feedback belongs to the mounted touchable, never to its child or to a
 * shared style object. Pointer cancellation must unwind a press, too. */
static zx_value touch_change(zx_value binding, zx_value args) {
  zx_value props = u_get(binding, "props"), pressed = u_get(binding, "next");
  zxv_call1(u_get(binding, "set"), pressed);
  if (zxv_truth(u_get(binding, "highlight"))) {
    zx_value notify =
        u_get(props, zxv_truth(pressed) ? "onShowUnderlay" : "onHideUnderlay");
    if (u_is_function(notify)) {
      zxv_call0(notify);
    }
  }
  zx_value callback = u_get(props, zxv_truth(pressed) ? "onPressIn" : "onPressOut");
  if (u_is_function(callback)) {
    return zxv_truth(android_host) ? zxv_call1(callback, u_at(args, 0))
                                   : press(callback, args);
  }
  return zxv_undefined();
}

static zx_value touch_feedback(zx_value props, int highlight) {
  zx_value state = zxv_call1(state_hook, zxv_boolean(0));
  zx_value out = attributes(props, 1), children = content(props);
  press_handlers(out, props);
  zx_value config = zxv_object();
  merge(config, props);
  if (!zxv_truth(u_get(out, "disabled"))) {
    zx_value binding = zxv_record("props", props, "next", zxv_boolean(1), "set",
                                  u_at(state, 1), "highlight", zxv_boolean(highlight));
    u_set(out, "onPointerDown", zxv_bind(touch_change, binding));
    zx_value release = zxv_bind(
        touch_change, zxv_record("props", props, "next", zxv_boolean(0), "set",
                                 u_at(state, 1), "highlight", zxv_boolean(highlight)));
    u_set(out, "onPointerUp", release);
    u_set(out, "onPointerCancel", release);
    u_set(config, "onPressIn", u_get(out, "onPointerDown"));
    u_set(config, "onPressOut", release);
  }
  capture_press(out, config);
  int active = zxv_truth(u_at(state, 0)) && !zxv_truth(u_get(out, "disabled"));
  zx_value alpha = u_read(props, "activeOpacity");
  if (!zxv_is_number(alpha)) {
    alpha = zxv_number(highlight ? 0.85 : 0.2);
  }
  if (highlight) {
    zx_value color = u_read(props, "underlayColor");
    if (u_is_undefined(color)) {
      color = zxv_string("black");
    }
    if (active) {
      u_set(out, "style",
            zxv_concat(u_get(out, "style"),
                       style_text(zxv_record("backgroundColor", color))));
    }
    children = u_children(
        view(zxv_record("style", zxv_record("opacity", active ? alpha : zxv_number(1)),
                        "children", children)));
  } else if (active) {
    u_set(out, "style",
          zxv_concat(u_get(out, "style"), style_text(zxv_record("opacity", alpha))));
  }
  return u_element(zxv_string("button"), out, children);
}

static zx_value touch_opacity(zx_value props) {
  return touch_feedback(props, 0);
}

static zx_value touch_highlight(zx_value props) {
  return touch_feedback(props, 1);
}

static zx_value touch_without_feedback(zx_value props) {
  zx_value children = content(props);
  zx_value child = u_eval(u_at(children, 0));
  if (u_length(children) != 1 || !u_is_object(child) ||
      !u_is_object(u_get(child, "props"))) {
    zxv_throw(zxv_error(zxv_string("TouchableWithoutFeedback requires one element")));
    return zxv_undefined();
  }
  zx_value node = zxv_object(), out = zxv_object();
  merge(node, child);
  merge(out, u_get(child, "props"));
  merge(out, attributes(props, 0));
  press_handlers(out, props);
  u_set(node, "props", out);
  return node;
}

static zx_value captured_button, captured_child;

static int needs_capture(zx_value props) {
  return zxv_truth(android_host) && (u_is_function(u_get(props, "onPressIn")) ||
                                     u_is_function(u_get(props, "onPressOut")) ||
                                     u_is_function(u_get(props, "onLongPress")));
}

static zx_value pressable_capture(zx_value props) {
  zx_value node = pressable(props);
  capture_press(u_get(node, "props"), props);
  return node;
}

static zx_value child_capture(zx_value props) {
  zx_value node = touch_without_feedback(props);
  capture_press(u_get(node, "props"), props);
  return node;
}

static zx_value touch_button(zx_value props) {
  return needs_capture(props) ? zxv_call1(captured_button, props) : pressable(props);
}

static zx_value touch_child(zx_value props) {
  return needs_capture(props) ? zxv_call1(captured_child, props)
                              : touch_without_feedback(props);
}
