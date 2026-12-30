/* Feedback belongs to the mounted touchable, never to its child or to a
 * shared style object. Pointer cancellation must unwind a press, too. */
static zx_value track_press(zx_value out, zx_value props, zx_value setter,
                            int highlight) {
  zx_value owner = capture_press(out, props);
  u_set(owner, "setPressed", setter);
  u_set(owner, "highlight", zxv_boolean(highlight));
  return owner;
}

/* Android's Touchable wrappers select their accessibility props explicitly.
 * Grouping on these controls is determined by accessible, and a cloned
 * child's screenReaderFocusable belongs to the child. */
static zx_value touch_attributes(zx_value props, int box) {
  if (!u_is_undefined(u_get(props, "screenReaderFocusable"))) {
    zx_value selected = zxv_object();
    merge(selected, props);
    zxv_delete_property(selected, zxv_string("screenReaderFocusable"));
    props = selected;
  }
  return attributes(props, box);
}

/* Unlike Pressable, Touchable controls release their feedback immediately
 * after a quick tap unless delayPressOut explicitly keeps it visible. */
static zx_value touch_config(zx_value props) {
  zx_value config = zxv_object();
  merge(config, props);
  u_number(config, "minPressDuration", 0);
  return config;
}

/* A screen reader stops once at whatever a press reaches and reads all of it, unless
 * the program says that it is not accessible. */
static void one_stop(zx_value out, zx_value props) {
  if (!zxv_equal(u_read(props, "accessible"), zxv_boolean(0))) {
    u_set(out, "accessible", zxv_boolean(1));
  }
}

static zx_value touch_feedback(zx_value props, int highlight) {
  zx_value state = zxv_call1(state_hook, zxv_boolean(0));
  zx_value out = touch_attributes(props, BOX_VIEW), children = content(props);
  press_handlers(out, props);
  one_stop(out, props);
  track_press(out, touch_config(props), u_at(state, 1), highlight);
  int active = (zxv_truth(u_at(state, 0)) && !zxv_truth(u_get(out, "disabled"))) ||
               (highlight && zxv_truth(u_get(props, "testOnly_pressed")));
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
      add_style(out, zxv_record("backgroundColor", color));
    }
    children = u_children(
        view(zxv_record("style", zxv_record("opacity", active ? alpha : zxv_number(1)),
                        "children", children)));
  } else if (active) {
    add_style(out, zxv_record("opacity", alpha));
  }
  return press_surface(out, props, children);
}

/* React Native's TouchableOpacity does not hand on that it is to be silent. */
static zx_value touch_opacity(zx_value props) {
  if (!u_is_undefined(u_get(props, "touchSoundDisabled"))) {
    zx_value own = zxv_object();
    merge(own, props);
    zxv_delete_property(own, zxv_string("touchSoundDisabled"));
    props = own;
  }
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
  merge(out, touch_attributes(props, BOX_OTHER));
  /* A component child reports its own place; the host only knows elements. */
  if (u_is_function(u_get(props, "onLayout")) && !zxv_is_string(u_get(child, "tag"))) {
    u_set(out, "onLayout", u_get(props, "onLayout"));
  }
  press_handlers(out, props);
  one_stop(out, props);
  /* What the listeners of the child know as their own. */
  u_set(out, "_from", u_get(child, "props"));
  u_set(node, "props", out);
  return node;
}

static zx_value captured_button, captured_child, feedback_button;

/* The style and the children of a Pressable may be functions of its state. A
 * function call returns its element behind one more binding in some frontends. */
static zx_value pressed_value(zx_value value, zx_value state) {
  for (int i = 0; i < 2 && u_is_function(value); i++) {
    value = zxv_call1(value, state);
  }
  return value;
}

static zx_value last_handle;

/* The id of an element for the host where the app gave none. */
static zx_value own_id(zx_value slot) {
  if (!zxv_is_string(u_get(slot, "feedbackId"))) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    u_set(slot, "feedbackId",
          zxv_concat(zxv_string("rn-feedback-"), zxv_to_string(last_handle)));
  }
  return u_get(slot, "feedbackId");
}

static zx_value ripple_release(zx_value binding, zx_value args) {
  host_sync(zxv_string("releaseRipple"), zxv_list(u_get(binding, "id")));
  return call_responder(u_get(binding, "props"), "onPressOut", u_at(args, 0));
}

static zx_value ripple_move(zx_value binding, zx_value args) {
  zx_value point = u_get(u_at(args, 0), "nativeEvent");
  host_sync(
      zxv_string("moveRipple"),
      zxv_list(u_get(binding, "id"), u_get(point, "pageX"), u_get(point, "pageY")));
  return call_responder(u_get(binding, "props"), "onPressMove", u_at(args, 0));
}

static zx_value ripple_down(zx_value binding, zx_value args) {
  zx_value id = u_get(binding, "id"), box = zxv_bounds(id),
           point = u_get(u_at(args, 0), "nativeEvent"), spec = u_get(binding, "spec");
  if (!u_is_object(spec)) {
    spec = zxv_object();
  }
  if (u_is_object(box)) {
    zx_value color = u_get(spec, "color"), borderless = u_get(spec, "borderless"),
             alpha = u_get(spec, "alpha");
    if (!zxv_is_number(color)) {
      color = process_color(color);
    }
    if (zxv_is_number(color) && zxv_is_number(alpha)) {
      unsigned argb = (unsigned)(long long)u_value_number(color);
      double part = fmin(1, fmax(0, u_value_number(alpha)));
      argb = (argb & 0xffffff) | (unsigned)floor((argb >> 24) * part + 0.5) << 24;
      color = zxv_number((int)argb);
    }
    if (u_is(u_get(spec, "attribute"), "selectableItemBackgroundBorderless")) {
      borderless = zxv_boolean(1);
    }
    host_sync(zxv_string("startRipple"),
              zxv_list(id, box, u_get(point, "pageX"), u_get(point, "pageY"), color,
                       borderless, u_get(spec, "rippleRadius")));
  }
  return call_responder(u_get(binding, "props"), "onPressIn", u_at(args, 0));
}

static void ripple_handlers(zx_value config, zx_value id, zx_value props,
                            zx_value spec) {
  zx_value binding = zxv_record("id", id, "props", props, "spec", spec);
  u_set(config, "onPressIn", zxv_bind(ripple_down, binding));
  u_set(config, "onPressMove", zxv_bind(ripple_move, binding));
  u_set(config, "onPressOut", zxv_bind(ripple_release, binding));
}

/* React Native's useAndroidRippleForView: one of the three has to be there. */
static int has_ripple(zx_value props) {
  zx_value spec = u_read(props, "android_ripple");
  return zxv_truth(android_host) && u_is_object(spec) &&
         (!is_nothing(u_get(spec, "color")) || !is_nothing(u_get(spec, "borderless")) ||
          !is_nothing(u_get(spec, "radius")));
}

static void attach_ripple(zx_value out, zx_value props, zx_value owner) {
  if (!has_ripple(props) || zxv_truth(u_get(out, "disabled"))) {
    return;
  }
  zx_value config = zxv_object(), spec = zxv_object(),
           asked = u_read(props, "android_ripple");
  if (!zxv_is_string(u_get(out, "id"))) {
    u_set(out, "id", own_id(owner));
  }
  merge(config, props);
  merge(spec, asked);
  u_set(spec, "rippleRadius", u_get(asked, "radius"));
  ripple_handlers(config, u_get(out, "id"), props, spec);
  u_set(owner, "current", config);
}

static zx_value pressable_feedback(zx_value props) {
  zx_value hook = zxv_call1(state_hook, zxv_boolean(0));
  int disabled = zxv_truth(u_read(props, "disabled"));
  int pressed = (!disabled && zxv_truth(u_at(hook, 0))) ||
                zxv_truth(u_get(props, "testOnly_pressed"));
  zx_value state = zxv_record("pressed", zxv_boolean(pressed));
  zx_value view = props, children = zxv_array(), items = content(props);
  zx_value style = u_get(props, "style");
  if (u_is_function(style)) {
    view = zxv_object();
    merge(view, props);
    u_set(view, "style", pressed_value(style, state));
  }
  for (size_t i = 0; i < u_length(items); i++) {
    u_push(children, pressed_value(u_at(items, i), state));
  }
  zx_value out = attributes(view, BOX_VIEW);
  press_handlers(out, props);
  one_stop(out, props);
  zx_value owner = track_press(out, props, u_at(hook, 1), 0);
  attach_ripple(out, props, owner);
  return press_surface(out, props, children);
}

/* A child that takes the pressed state declares a parameter. A lazily evaluated
 * element is also a function, but without one. */
static int takes_state(zx_value value) {
  if (zxv_is_array(value)) {
    for (size_t i = 0; i < u_length(value); i++) {
      if (takes_state(u_at(value, i))) {
        return 1;
      }
    }
    return 0;
  }
  return u_is_function(value) && u_num(value, "length") > 0;
}

static zx_value pressable(zx_value props) {
  zx_value out = attributes(props, BOX_VIEW);
  press_handlers(out, props);
  one_stop(out, props);
  return press_surface(out, props, content(props));
}

static int needs_capture(zx_value props) {
  return u_is_function(u_get(props, "onPressMove")) ||
         u_is_function(u_get(props, "onPressIn")) ||
         u_is_function(u_get(props, "onPressOut")) ||
         u_is_function(u_get(props, "onLongPress")) ||
         !is_nothing(u_read(props, "pressRetentionOffset"));
}

static zx_value pressable_capture(zx_value props) {
  zx_value node = button(props);
  capture_press(u_get(node, "props"), props);
  return node;
}

/* A text also tells its own responder handlers, through native_responder.h. */
static zx_value text_capture(zx_value props) {
  zx_value node = text_box(props), attrs = u_get(node, "props"),
           click = u_get(props, "onPress");
  if (u_is_function(click)) {
    u_set(attrs, "onClick", zxv_bind(press, click));
  }
  capture_press(attrs, props);
  u_set(attrs, "onResponder", zxv_bind(text_responds, props));
  return node;
}

/* A component as the child gets the press as properties of a view, like the rest. */
static zx_value component_child(zx_value props, zx_value child) {
  zx_value node = zxv_object(), out = zxv_object();
  merge(node, child);
  merge(out, u_get(child, "props"));
  const char *own[] = {"children",
                       "style",
                       "disabled",
                       "onPress",
                       "onPressIn",
                       "onPressOut",
                       "onLongPress",
                       "delayPressIn",
                       "delayPressOut",
                       "delayLongPress",
                       "screenReaderFocusable",
                       "minPressDuration"};
  zx_value names = zxv_keys(props);
  for (size_t i = 0; i < u_length(names); i++) {
    zx_value name = u_at(names, i), value = zxv_get(props, name);
    int passed = !u_is_undefined(value);
    for (size_t j = 0; j < u_count(own); j++) {
      passed &= !u_is(name, own[j]);
    }
    if (passed) {
      zxv_set(out, name, value);
    }
  }
  int disabled = zxv_truth(u_read(props, "disabled"));
  zx_value handlers = use_pressability(disabled ? zxv_null() : props);
  if (u_is_object(handlers)) {
    merge(out, handlers);
  }
  u_set(out, "accessible",
        zxv_boolean(!zxv_equal(u_read(props, "accessible"), zxv_boolean(0))));
  u_set(node, "props", out);
  return node;
}

/* The only child of a touchable without a view of its own, if it is a component. */
static zx_value only_component(zx_value props) {
  zx_value children = content(props), child = u_eval(u_at(children, 0));
  return u_length(children) == 1 && u_is_object(child) &&
                 u_is_object(u_get(child, "props")) &&
                 !zxv_is_string(u_get(child, "tag"))
             ? child
             : zxv_undefined();
}

static zx_value child_capture(zx_value props) {
  zx_value child = only_component(props);
  if (u_is_object(child)) {
    return component_child(touch_config(props), child);
  }
  zx_value node = touch_without_feedback(props);
  capture_press(u_get(node, "props"), touch_config(props));
  return node;
}

static zx_value touch_button(zx_value props) {
  return needs_capture(props) ? zxv_call1(captured_button, props) : button(props);
}

static zx_value touch_pressable(zx_value props) {
  zx_value delay = u_read(props, "unstable_pressDelay");
  if (zxv_is_number(delay)) {
    zx_value config = zxv_object();
    merge(config, props);
    u_set(config, "delayPressIn", delay);
    props = config;
  }
  if (!u_is_undefined(u_get(props, "className"))) {
    return touch_button(props);
  }
  int feedback =
      u_is_function(u_get(props, "style")) || takes_state(u_get(props, "children"));
  return feedback || needs_capture(props) || has_ripple(props)
             ? zxv_call1(feedback_button, props)
             : pressable(props);
}

static zx_value touch_child(zx_value props) {
  if (!is_nothing(u_read(props, "nativeID")) && !is_nothing(u_read(props, "id"))) {
    /* Only here nativeID comes before id, as React Native passes it on. */
    zx_value chosen = zxv_object();
    merge(chosen, props);
    u_set(chosen, "id", zxv_undefined());
    props = chosen;
  }
  if (!is_nothing(u_read(props, "accessibilityLiveRegion")) &&
      !is_nothing(u_read(props, "aria-live"))) {
    /* The same holds for these two names. */
    zx_value chosen = zxv_object();
    merge(chosen, props);
    u_set(chosen, "aria-live", zxv_undefined());
    props = chosen;
  }
  return needs_capture(props) || u_is_object(only_component(props))
             ? zxv_call1(captured_child, props)
             : touch_without_feedback(props);
}
