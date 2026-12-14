#include "../ui/components.h"
/* Shared values use the same ZX frame clock as Animated. Capture the reads
 * of each style updater and release its subscriptions on the next commit. */
static zx_value animated_api, collecting, shared_ref, shared_state, shared_effect;
static unsigned shared_id;

static zx_value shared_get(zx_value state, zx_value args) {
  (void)args;
  if (zxv_is_array(collecting) &&
      u_value_number(zxv_method1(collecting, "indexOf", state)) < 0) {
    u_push(collecting, state);
  }
  return u_get(state, "current");
}

static void shared_notify(zx_value state, zx_value value) {
  u_set(state, "current", value);
  zx_value map = u_get(state, "listeners"), keys = zxv_keys(map);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value fn = zxv_get(map, u_at(keys, i));
    if (u_is_function(fn)) {
      zxv_call1(fn, value);
    }
  }
}

static zx_value shared_frame(zx_value state, zx_value args) {
  shared_notify(state, u_get(u_at(args, 0), "value"));
  return zxv_undefined();
}

static zx_value shared_done(zx_value binding, zx_value args) {
  zx_value state = u_get(binding, "state"), callback = u_get(binding, "callback");
  if (zxv_equal(u_get(state, "driver"), u_get(binding, "driver"))) {
    u_set(state, "driver", zxv_undefined());
  }
  if (u_is_function(callback)) {
    zxv_call2(callback, u_get(u_at(args, 0), "finished"), u_get(state, "current"));
  }
  return zxv_undefined();
}

static zx_value shared_cancel(zx_value state, zx_value args) {
  (void)args;
  zx_value driver = u_get(state, "driver");
  if (u_is_object(driver)) {
    zxv_method0(driver, "stop");
  }
  return zxv_undefined();
}

static zx_value shared_set(zx_value state, zx_value args) {
  zx_value value = u_at(args, 0);
  shared_cancel(state, args);
  if (u_is_function(value)) {
    value = zxv_call1(value, u_get(state, "current"));
  }
  if (u_is_object(value) && u_is_function(u_get(value, "animationFactory"))) {
    zx_value channel = zxv_method1(animated_api, "Value", u_get(state, "current"));
    zxv_method1(channel, "addListener", zxv_bind(shared_frame, state));
    zx_value driver =
        zxv_call2(u_get(value, "animationFactory"), channel, u_get(value, "options"));
    u_set(state, "driver", driver);
    zxv_method1(
        driver, "start",
        zxv_bind(shared_done, zxv_record("state", state, "driver", driver, "callback",
                                         u_get(value, "callback"))));
  } else {
    shared_notify(state, value);
  }
  return zxv_undefined();
}

static zx_value shared_listener(zx_value state, zx_value args) {
  zxv_set(u_get(state, "listeners"), zxv_to_string(u_at(args, 0)), u_at(args, 1));
  return zxv_undefined();
}

static zx_value shared_cleanup(zx_value state, zx_value args) {
  (void)args;
  return u_get(state, "cancelAnimation");
}

static zx_value shared_make(zx_value initial) {
  zx_value state = zxv_record("current", initial, "listeners", zxv_object()),
           get = zxv_bind(shared_get, state), set = zxv_bind(shared_set, state),
           change = zxv_bind(shared_listener, state);
  zx_value api = zxv_record("get", get, "set", set, "modify", set, "addListener",
                            change, "removeListener", change, "cancelAnimation",
                            zxv_bind(shared_cancel, state));
  zxv_define_property(api, zxv_string("value"),
                      zxv_record("get", get, "set", set, "enumerable", zxv_boolean(1)));
  return api;
}

static zx_value shared_hook(zx_value initial) {
  zx_value slot = zxv_call1(shared_ref, zxv_null());
  if (u_is_null(u_get(slot, "current"))) {
    u_set(slot, "current", shared_make(initial));
  }
  zx_value api = u_get(slot, "current");
  zxv_call2(shared_effect, zxv_bind(shared_cleanup, api), zxv_array());
  return api;
}

static zx_value shared_stop(zx_value value) {
  return zxv_method0(value, "cancelAnimation");
}

static zx_value shared_with(zx_value name, zx_value args) {
  zx_value config = u_at(args, 1),
           options =
               zxv_record("toValue", u_at(args, 0), "useNativeDriver", zxv_boolean(1));
  if (u_is_object(config)) {
    zx_value keys = zxv_keys(config);
    for (size_t i = 0; i < u_length(keys); i++) {
      zxv_set(options, u_at(keys, i), zxv_get(config, u_at(keys, i)));
    }
  }
  if (u_is(name, "timing") && !zxv_is_number(u_get(options, "duration"))) {
    u_number(options, "duration", 300);
  }
  return zxv_record("animationFactory", zxv_get(animated_api, name), "options", options,
                    "callback", u_at(args, 2));
}

static zx_value shared_invalidate(zx_value setter, zx_value args) {
  (void)args;
  return zxv_call1(setter, zxv_object());
}

static zx_value style_disconnect(zx_value binding, zx_value args) {
  (void)args;
  zx_value deps = u_get(binding, "deps"), key = u_get(binding, "key");
  for (size_t i = 0; i < u_length(deps); i++) {
    zxv_set(u_get(u_at(deps, i), "listeners"), key, zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value style_connect(zx_value binding, zx_value args) {
  (void)args;
  zx_value deps = u_get(binding, "deps"), key = u_get(binding, "key"),
           fn = zxv_bind(shared_invalidate, u_get(binding, "setter"));
  for (size_t i = 0; i < u_length(deps); i++) {
    zxv_set(u_get(u_at(deps, i), "listeners"), key, fn);
  }
  return zxv_bind(style_disconnect, binding);
}

static zx_value shared_style(zx_value updater) {
  zx_value previous = collecting, deps = zxv_array(),
           state = zxv_call1(shared_state, zxv_null());
  collecting = deps;
  zx_value result = zxv_protect(updater);
  collecting = previous;
  if (!zxv_truth(u_at(result, 0))) {
    zxv_throw(u_at(result, 1));
  }
  zx_value key =
      zxv_concat(zxv_string("style-"), zxv_to_string(zxv_number(++shared_id)));
  zxv_call2(shared_effect,
            zxv_bind(style_connect,
                     zxv_record("deps", deps, "key", key, "setter", u_at(state, 1))),
            deps);
  return u_at(result, 1);
}

static void zx_module_init(void) {
  animated_api = zxv_import("./native.c", "Animated");
  shared_ref = zxv_import("./react.c", "react_ref");
  shared_state = zxv_import("./react.c", "react_state");
  shared_effect = zxv_import("./react.c", "react_effect");
  zxv_type_source("import type {AnimatedStatic,AnimationConfig} from './native';",
                  "export interface SharedValue<T> "
                  "{value:T;get():T;set(next:T|((previous:T)=>T)):void;modify(update:("
                  "value:T)=>T):void;addListener(id:number,fn:(value:T)=>void):void;"
                  "removeListener(id:number):void}",
                  "type "
                  "Driver=(to:number,config?:Partial<AnimationConfig>,callback?:("
                  "finished:boolean,current:number)=>void)=>number;");
  zxv_export("default", animated_api, "AnimatedStatic");
  zxv_export("useSharedValue", zxv_callback(shared_hook),
             "<T>(initial:T)=>SharedValue<T>");
  zxv_export("makeMutable", zxv_callback(shared_make),
             "<T>(initial:T)=>SharedValue<T>");
  zxv_export("withTiming", zxv_bind(shared_with, zxv_string("timing")), "Driver");
  zxv_export("withSpring", zxv_bind(shared_with, zxv_string("spring")), "Driver");
  zxv_export("cancelAnimation", zxv_callback(shared_stop),
             "<T>(value:SharedValue<T>)=>void");
  zxv_export("useAnimatedStyle", zxv_callback(shared_style),
             "<T>(updater:()=>T,deps?:readonly unknown[])=>T");
}
