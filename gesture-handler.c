#include "../ui/components.h"
static zx_value gesture_view, gesture_ref;

static zx_value gesture_option(zx_value binding, zx_value args) {
  zx_value api = u_get(binding, "api");
  zxv_set(u_get(api, "options"), u_get(binding, "key"), u_at(args, 0));
  return api;
}

static zx_value gesture_create(zx_value kind, zx_value args) {
  (void)args;
  zx_value api = zxv_record("kind", kind, "options", zxv_object());
  const char *keys[] = {"onBegin",     "onStart",    "onUpdate",    "onEnd",
                        "onFinalize",  "enabled",    "minDistance", "maxDistance",
                        "minDuration", "maxDuration"};
  for (size_t i = 0; i < u_count(keys); i++) {
    u_set(api, keys[i],
          zxv_bind(gesture_option, zxv_record("api", api, "key", zxv_string(keys[i]))));
  }
  return api;
}

static void gesture_emit(zx_value state, const char *name, int success) {
  zx_value fn = u_get(u_get(state, "options"), name);
  if (u_is_function(fn)) {
    zxv_call2(fn, u_get(state, "event"), zxv_boolean(success));
  }
}

static zx_value gesture_activate(zx_value state, zx_value args) {
  (void)args;
  if (zxv_truth(u_get(state, "down")) && !zxv_truth(u_get(state, "failed")) &&
      !zxv_truth(u_get(state, "active"))) {
    u_set(state, "active", zxv_boolean(1));
    gesture_emit(state, "onStart", 1);
  }
  return zxv_undefined();
}

static zx_value gesture_input(zx_value binding, zx_value args) {
  zx_value slot = u_get(binding, "slot"), name = u_get(binding, "phase"),
           gesture = u_get(binding, "gesture"), options = u_get(gesture, "options"),
           kind = u_get(gesture, "kind"), event = u_get(u_at(args, 0), "nativeEvent"),
           state = u_get(slot, "current");
  int pan = u_is(kind, "Pan"), hold = u_is(kind, "LongPress"),
      begin = u_is(name, "onResponderGrant"), move = u_is(name, "onResponderMove");
  if (begin) {
    state = zxv_record("options", options, "down", zxv_boolean(1), "initial", event,
                       "last", event);
    u_set(slot, "current", state);
  }
  if (!u_is_object(state) || !zxv_truth(u_get(state, "down"))) {
    return zxv_undefined();
  }
  zx_value start = u_get(state, "initial"), last = u_get(state, "last");
  double x = u_num(event, "pageX"), y = u_num(event, "pageY"),
         dx = x - u_num(start, "pageX"), dy = y - u_num(start, "pageY"),
         elapsed = u_num(event, "timestamp") - u_num(start, "timestamp"),
         dt = fmax(1, u_num(event, "timestamp") - u_num(last, "timestamp")),
         distance = sqrt(dx * dx + dy * dy);
  zx_value packet = zxv_record(
      "x", zxv_number(x), "y", zxv_number(y), "absoluteX", zxv_number(x), "absoluteY",
      zxv_number(y), "translationX", zxv_number(dx), "translationY", zxv_number(dy),
      "velocityX", zxv_number((x - u_num(last, "pageX")) * 1000 / dt), "velocityY",
      zxv_number((y - u_num(last, "pageY")) * 1000 / dt), "duration",
      zxv_number(elapsed), "numberOfPointers",
      zxv_number(u_length(u_get(event, "touches"))));
  u_set(state, "event", packet);
  u_set(state, "last", event);
  if (begin) {
    gesture_emit(state, "onBegin", 1);
    if (hold) {
      zxv_method1(zxv_delay(zxv_number(zxv_is_number(u_get(options, "minDuration"))
                                           ? u_num(options, "minDuration")
                                           : 500)),
                  "then", zxv_bind(gesture_activate, state));
    }
  }
  if (!pan && distance > (zxv_is_number(u_get(options, "maxDistance"))
                              ? u_num(options, "maxDistance")
                              : 10)) {
    u_set(state, "failed", zxv_boolean(1));
  }
  if (pan && distance >= (zxv_is_number(u_get(options, "minDistance"))
                              ? u_num(options, "minDistance")
                              : 8)) {
    gesture_activate(state, args);
  }
  if (move && pan && zxv_truth(u_get(state, "active"))) {
    gesture_emit(state, "onUpdate", 1);
  }
  if (!begin && !move) {
    int released = u_is(name, "onResponderRelease");
    if (released && !pan && !hold &&
        elapsed <= (zxv_is_number(u_get(options, "maxDuration"))
                        ? u_num(options, "maxDuration")
                        : 500)) {
      gesture_activate(state, args);
    }
    u_set(state, "down", zxv_boolean(0));
    int success = released && zxv_truth(u_get(state, "active")) &&
                  !zxv_truth(u_get(state, "failed"));
    if (zxv_truth(u_get(state, "active"))) {
      gesture_emit(state, "onEnd", success);
    }
    gesture_emit(state, "onFinalize", success);
  }
  return zxv_undefined();
}

static zx_value gesture_wants(zx_value gesture, zx_value args) {
  (void)args;
  return zxv_boolean(
      !zxv_equal(u_get(u_get(gesture, "options"), "enabled"), zxv_boolean(0)));
}

static zx_value gesture_detector(zx_value props) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null()), gesture = u_get(props, "gesture"),
           input = zxv_record("children", u_get(props, "children"),
                              "onStartShouldSetResponder",
                              zxv_bind(gesture_wants, gesture));
  const char *names[] = {"onResponderGrant", "onResponderMove", "onResponderRelease",
                         "onResponderTerminate"};
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(input, names[i],
          zxv_bind(gesture_input, zxv_record("slot", slot, "gesture", gesture, "phase",
                                             zxv_string(names[i]))));
  }
  return zxv_call1(gesture_view, input);
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface GestureEvent { x: number; y: number; absoluteX: number; "
      "absoluteY: number; translationX: number; translationY: number; velocityX: "
      "number; velocityY: number; duration: number; numberOfPointers: number; }\n"
      "export interface GestureBuilder { onBegin(fn: (event: GestureEvent) => any): "
      "GestureBuilder; onStart(fn: (event: GestureEvent) => any): GestureBuilder; "
      "onUpdate(fn: (event: GestureEvent) => any): GestureBuilder; onEnd(fn: "
      "(event: GestureEvent, success: boolean) => any): GestureBuilder; "
      "onFinalize(fn: (event: GestureEvent, success: boolean) => any): "
      "GestureBuilder; enabled(value: boolean): GestureBuilder; minDistance(value: "
      "number): GestureBuilder; maxDistance(value: number): GestureBuilder; "
      "minDuration(ms: number): GestureBuilder; maxDuration(ms: number): "
      "GestureBuilder; }\n"
      "export declare const GestureHandlerRootView: (props: { children?: any; "
      "style?: any; testID?: string }) => any;\n"
      "export declare const GestureDetector: (props: { gesture: GestureBuilder; "
      "children?: any }) => any;\n"
      "export declare const Gesture: { Pan(): GestureBuilder; Tap(): "
      "GestureBuilder; LongPress(): GestureBuilder };\n");
  gesture_view = zxv_import("./native.c", "View");
  gesture_ref = zxv_import("./react.c", "react_ref");
  zxv_export("GestureHandlerRootView", gesture_view);
  zxv_export("GestureDetector",
             zxv_call1(zxv_import("./react.c", "react_component"),
                       zxv_callback(gesture_detector)));
  zxv_export("Gesture",
             zxv_record("Pan", zxv_bind(gesture_create, zxv_string("Pan")), "Tap",
                        zxv_bind(gesture_create, zxv_string("Tap")), "LongPress",
                        zxv_bind(gesture_create, zxv_string("LongPress"))));
}
