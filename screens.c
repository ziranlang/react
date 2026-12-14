#include "../ui/components.h"
static zx_value screens_enabled, screen_view, screen_effect;

static zx_value screen_toggle(zx_value unused, zx_value args) {
  (void)unused;
  screens_enabled = zxv_boolean(!zxv_equal(u_at(args, 0), zxv_boolean(0)));
  return zxv_undefined();
}

static zx_value screen_status(void) {
  return screens_enabled;
}

static zx_value screen_transition(zx_value state, zx_value args) {
  (void)args;
  zx_value props = u_get(state, "props");
  int show = zxv_truth(u_get(state, "show"));
  zx_value before = u_get(props, show ? "onWillAppear" : "onWillDisappear"),
           after = u_get(props, show ? "onAppear" : "onDisappear");
  if (u_is_function(before)) {
    zxv_call1(before, zxv_record("nativeEvent", zxv_object()));
  }
  if (u_is_function(after)) {
    zxv_call1(after, zxv_record("nativeEvent", zxv_object()));
  }
  return zxv_undefined();
}

static zx_value screen_render(zx_value props) {
  zx_value active = u_get(props, "activityState");
  int visible = zxv_is_number(active)
                    ? u_value_number(active) != 0
                    : !zxv_equal(u_get(props, "active"), zxv_number(0));
  zx_value show = zxv_boolean(visible);
  zxv_call2(screen_effect,
            zxv_bind(screen_transition, zxv_record("props", props, "show", show)),
            zxv_list(show));
  if (visible) {
    return zxv_call1(screen_view, props);
  }
  return zxv_call1(screen_view,
                   zxv_record("style", zxv_record("display", zxv_string("none")),
                              "children", u_get(props, "children")));
}

static void zx_module_init(void) {
  screen_view = zxv_import("./native.c", "View");
  screen_effect = zxv_import("./react.c", "react_effect");
  screens_enabled = zxv_boolean(1);
  zxv_type_source("import type {Element} from 'ziran';",
                  "import type {ViewProps} from './native';",
                  "export interface ScreenProps extends ViewProps "
                  "{activityState?:0|1|2;active?:number;onAppear?:()=>void;onDisappear?"
                  ":()=>void;onWillAppear?:()=>void;onWillDisappear?:()=>void}");
  zxv_export("enableScreens", zxv_bind(screen_toggle, zxv_null()),
             "(enabled?:boolean)=>void");
  zxv_export("screensEnabled", zxv_callback(screen_status), "()=>boolean");
  zx_value screen = zxv_call1(zxv_import("./react.c", "react_component"),
                              zxv_callback(screen_render));
  zxv_export("Screen", screen, "(props:ScreenProps)=>Element");
  zxv_export("ScreenContainer", screen_view, "(props:ViewProps)=>Element");
}
