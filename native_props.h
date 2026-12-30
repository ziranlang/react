/* Properties that many components share and few programs set: who hears of a touch, the
 * focus or a pointer, and how far around a view a press counts. */
static zx_value tell_program(zx_value handler, zx_value event);
static zx_value responder_event(zx_value source, int finished);

#include "native_pointer.h"

/* The host tells of a contact on the way in to the touched element and on the way out.
 */
static zx_value touch_told(zx_value props, zx_value args) {
  static const char *const names[2][4] = {
      {"onTouchStart", "onTouchMove", "onTouchEnd", "onTouchCancel"},
      {"onTouchStartCapture", "onTouchMoveCapture", "onTouchEndCapture",
       "onTouchCancelCapture"}};
  zx_value source = u_at(args, 0), phase = u_get(source, "phase");
  int kind = u_is(phase, "start")  ? 0
             : u_is(phase, "move") ? 1
             : u_is(phase, "end")  ? 2
                                   : 3;
  int capture = zxv_truth(u_get(source, "capture"));
  int changed = pointer_contact(props, source, kind, capture);
  zx_value handler = u_get(props, names[capture][kind]);
  if (!u_is_function(handler)) {
    return zxv_boolean(changed);
  }
  zx_value data = u_get(responder_event(source, kind > 1), "nativeEvent");
  zx_value event = target_event(zxv_string(names[0][kind]), data, EVENT_PHASED);
  changed |= notify_target(handler, event_from(event, source));
  return zxv_boolean(changed);
}

static zx_value focus_told(zx_value handlers, zx_value args) {
  zx_value event = target_event(u_at(handlers, 2), zxv_object(), EVENT_PHASED);
  event_views(event, u_at(args, 0), u_at(handlers, 3));
  int used = notify_target(u_at(handlers, 0), event);
  used |= notify_target(u_at(handlers, 1), event);
  return zxv_boolean(used);
}

/* A press action replaces the bubbling click listener on Pressability controls. */
static zx_value click_told(zx_value handlers, zx_value args) {
  zx_value data = u_get(responder_event(u_at(args, 0), 1), "nativeEvent");
  zx_value event = event_from(target_event(zxv_string("onClick"), data, EVENT_PHASED),
                              u_at(args, 0));
  int used = notify_target(u_at(handlers, 0), event);
  used |= notify_target(u_at(handlers, 1), event);
  zx_value action = u_at(handlers, 2);
  return u_is_function(action) && !zxv_truth(u_get(event, "cancelBubble"))
             ? zxv_call(action, args)
             : zxv_boolean(used);
}

static void click_handlers(zx_value out, zx_value props, zx_value action,
                           int replaces) {
  zx_value capture = u_get(props, "onClickCapture"),
           bubble = replaces ? zxv_undefined() : u_get(props, "onClick");
  if (u_is_function(capture) || u_is_function(bubble)) {
    u_set(out, "onClick", zxv_bind(click_told, zxv_list(capture, bubble, action)));
  } else if (u_is_function(action)) {
    u_set(out, "onClick", action);
  } else if (replaces && u_is_function(u_get(props, "onClick"))) {
    zxv_delete_property(out, zxv_string("onClick"));
  }
}

/* Only a mouse hovers. */
static zx_value hover_told(zx_value handler, zx_value args) {
  zx_value source = u_at(args, 0);
  return u_is(u_get(source, "pointerType"), "mouse")
             ? tell_program(handler, u_get(responder_event(source, 1), "nativeEvent"))
             : zxv_boolean(0);
}

static zx_value slop_sides(zx_value slop) {
  static const char *const sides[] = {"top", "right", "bottom", "left"};
  zx_value out = zxv_array();
  for (size_t i = 0; i < u_count(sides); i++) {
    u_push(out, zxv_is_number(slop) ? slop : u_get(slop, sides[i]));
  }
  return out;
}

static zx_value view_responds(zx_value props, zx_value args);
static zx_value press_responds(zx_value props, zx_value args);
static zx_value text_responds(zx_value props, zx_value args);
static zx_value switch_responds(zx_value props, zx_value args);
static zx_value scroll_responds(zx_value props, zx_value args);
static zx_value gives_way(zx_value ignored, zx_value args);

/* A press belongs to the contact's responder, unless another view took that. */
static int press_lost;

static zx_value holds_finger(zx_value ignored, zx_value args) {
  (void)ignored;
  (void)args;
  return zxv_boolean(0);
}

/* onResponder..., onStartShould... and onMoveShould... */
static int responder_name(zx_value name, unsigned third) {
  return third == 'R'   ? zxv_char_code(name, 5) == 'p'
         : third == 'S' ? zxv_char_code(name, 7) == 'S'
                        : third == 'M' && zxv_char_code(name, 6) == 'S';
}

static zx_value mounted_handle(zx_value ref);
static zx_value ref_focus(zx_value unused, zx_value args);

/* Resolve the tag on every key press. A previous destination may have been
 * removed since the source was rendered. Reverse traversal stays with ZX. */
static int move_focus(zx_value props, zx_value event) {
  zx_value key = u_get(event, "key");
  const char *name = u_is(key, "ArrowUp")      ? "nextFocusUp"
                     : u_is(key, "ArrowDown")  ? "nextFocusDown"
                     : u_is(key, "ArrowRight") ? "nextFocusRight"
                     : u_is(key, "ArrowLeft")  ? "nextFocusLeft"
                     : u_is(key, "Tab") && !zxv_truth(u_get(event, "shiftKey"))
                         ? "nextFocusForward"
                         : NULL;
  if (!name) {
    return 0;
  }
  zx_value tag = u_read(props, name);
  if (!zxv_is_number(tag)) {
    return 0;
  }
  zx_value target = mounted_handle(tag);
  if (!u_is_object(target)) {
    return 0;
  }
  ref_focus(zxv_undefined(), zxv_list(target));
  return 1;
}

static zx_value navigation_key(zx_value props, zx_value args) {
  if (move_focus(props, u_at(args, 0))) {
    return zxv_boolean(1);
  }
  return u_is_function(back_callback) ? zxv_call(back_callback, args) : zxv_boolean(0);
}

/* Return the accessibility groups to apply, so we only enumerate a
 * view's keys once. The caller applies them after the class name. */
static int attach_listeners(zx_value out, zx_value props, int box) {
  zx_value names = zxv_keys(props);
  size_t count = (size_t)zxv_length(names);
  int responds = 0, groups = 0, pointer = 0, navigation = 0;
  for (size_t i = 0; i < count; i++) {
    zx_value name = u_at(names, i);
    size_t length = (size_t)zxv_length(name);
    /* role is the only short accessibility key. All listeners are longer. */
    if (length <= 5) {
      if (length == 4 && u_is(name, "role")) {
        groups |= ACCESS_DESCRIPTION;
      }
      continue;
    }
    unsigned first = (unsigned)zxv_char_code(name, 0);
    if (!navigation && first == 'n' && box != BOX_FIELD &&
        zxv_starts_with(name, zxv_string("nextFocus"))) {
      navigation = 1;
      u_set(out, "onKeyDown", zxv_bind(navigation_key, props));
    }
    if (first == 'a' || (first == 's' && u_is(name, "screenReaderFocusable")) ||
        (first == 'i' && u_is(name, "importantForAccessibility"))) {
      groups |= access_group(name);
      continue;
    }
    unsigned third = first == 'o' ? (unsigned)zxv_char_code(name, 2) : 0;
    if (!responds && length > 13 && responder_name(name, third)) {
      responds = 1;
      int scrolls = box == BOX_SCROLL;
      u_set(out, "onResponder",
            scrolls ? zxv_bind(scroll_responds, props)
                    : zxv_bind(view_responds, props));
      u_set(out, "pointerYields", zxv_bind(gives_way, zxv_null()));
      if (!scrolls && box != BOX_FIELD) {
        u_set(out, "onPointerDown", zxv_bind(holds_finger, zxv_null()));
      }
    } else if (first == 'h' && u_is(name, "hitSlop") && box != BOX_TEXT) {
      u_set(out, "pressSlop", slop_sides(zxv_get(props, name)));
    } else if (first == 'f' && u_is(name, "focusHandler")) {
      u_set(out, "onFocusCapture", zxv_get(props, name));
    } else if (third == 'P' && zxv_starts_with(name, zxv_string("onPointer"))) {
      if (zxv_starts_with(name, zxv_string("onPointerDown")) ||
          zxv_starts_with(name, zxv_string("onPointerUp")) ||
          zxv_starts_with(name, zxv_string("onPointerCancel"))) {
        u_set(out, "onTouch", zxv_bind(touch_told, props));
      } else {
        pointer = 1;
      }
    } else if (third == 'T' && zxv_char_code(name, 3) == 'o' &&
               zxv_char_code(name, 6) == 'h') {
      u_set(out, "onTouch", zxv_bind(touch_told, props));
    } else if (third == 'C' &&
               (u_is(name, "onClick") || u_is(name, "onClickCapture"))) {
      click_handlers(out, props, zxv_undefined(), box == BOX_FIELD);
    } else if (third == 'F' && box != BOX_FIELD &&
               (u_is(name, "onFocus") || u_is(name, "onFocusCapture"))) {
      u_set(out, "onFocusCapture",
            zxv_bind(focus_told,
                     zxv_list(u_get(props, "onFocusCapture"), u_get(props, "onFocus"),
                              zxv_string("onFocus"), out)));
    } else if (third == 'B' && box != BOX_FIELD &&
               (u_is(name, "onBlur") || u_is(name, "onBlurCapture"))) {
      u_set(out, "onBlurCapture",
            zxv_bind(focus_told,
                     zxv_list(u_get(props, "onBlurCapture"), u_get(props, "onBlur"),
                              zxv_string("onBlur"), out)));
    } else if (third == 'H' && u_is_function(zxv_get(props, name)) &&
               (u_is(name, "onHoverIn") || u_is(name, "onHoverOut"))) {
      u_set(out, length == 9 ? "onPointerEnter" : "onPointerLeave",
            zxv_bind(hover_told, zxv_get(props, name)));
    }
  }
  if (pointer) {
    pointer_listeners(out, props);
  }
  return groups;
}
