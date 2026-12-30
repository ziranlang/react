/* The host reports a place after every layout. An app hears of it when its view
 * mounts and then only when the place differs. The last place belongs to the
 * mounted handle, so a view that mounts again is told again. */
static zx_value laid_out(zx_value handle, zx_value args) {
  static const char *const sides[] = {"x", "y", "width", "height"};
  zx_value place = u_at(args, 0), last = u_get(handle, "layout"),
           fn = u_get(handle, "onLayout");
  int same = u_is_object(last);
  for (size_t i = 0; i < 4 && same; i++) {
    same = zxv_equal(u_get(last, sides[i]), u_get(place, sides[i]));
  }
  if (same || !u_is_function(fn)) {
    return zxv_boolean(0);
  }
  zx_value layout = zxv_object();
  for (size_t i = 0; i < 4; i++) {
    u_set(layout, sides[i], u_get(place, sides[i]));
  }
  u_set(handle, "layout", layout);
  zx_value payload =
      zxv_record("layout", layout, "target", u_get(handle, "_nativeTag"));
  zxv_call1(fn, event_from(target_event(zxv_string("onLayout"), payload, EVENT_DIRECT),
                           place));
  return zxv_boolean(1);
}

/* attributes() hands placeHandler to the host. The app's own onLayout expects
 * React Native's event and never reaches the host itself. */
static void watch_layout(zx_value input, zx_value handle) {
  zx_value fn = u_get(input, "onLayout");
  u_set(handle, "onLayout", fn);
  if (u_is_function(fn)) {
    u_set(input, "placeHandler", zxv_bind(laid_out, handle));
  }
}

static zx_value render_placed(zx_value component, zx_value args) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null()), handle = u_get(slot, "current"),
           input = zxv_object();
  if (u_is_null(handle)) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    handle = zxv_record("_nativeTag", last_handle);
    u_set(slot, "current", handle);
  }
  merge(input, u_at(args, 0));
  watch_layout(input, handle);
  return zxv_call1(component, input);
}

static zx_value choose_placed(zx_value entry, zx_value args) {
  zx_value props = u_at(args, 0);
  int watched = u_is_function(u_get(props, "onLayout"));
  return zxv_call1(u_get(entry, watched ? "placed" : "render"), props);
}

/* Components without a mounted handle keep the last place in a slot of their
 * own, and only while the app asks for it. */
static zx_value with_layout(zx_value component) {
  return zxv_bind(
      choose_placed,
      zxv_record("render", component, "placed",
                 zxv_call1(wrap_component, zxv_bind(render_placed, component))));
}

static zx_value pure_component(zx_value render) {
  return zxv_call2(zxv_import("./react.c", "react_pure"), render, zxv_undefined());
}

/* React Native's lists are pure: the same props do not draw them again. */
#define pure_list(render) with_layout(pure_component(zxv_callback(render)))
