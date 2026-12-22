#include "../ui/components.h"

/* The provider receives its children as functions, so they render inside it and
 * can read the insets. */
typedef zx_value SafeAreaChild(void);

typedef struct SafeAreaProviderProps {
  ZX_OPTIONAL zx_value initialMetrics;
  ZX_OPTIONAL zx_value style;
  ZX_OPTIONAL zx_value key;
  ZX_ARRAY SafeAreaChild *children;
} SafeAreaProviderProps;

typedef struct EdgeInsets {
  double top;
  double right;
  double bottom;
  double left;
} EdgeInsets;

typedef struct Rect {
  double x;
  double y;
  double width;
  double height;
} Rect;

extern zx_value SafeAreaProvider(SafeAreaProviderProps props);
extern EdgeInsets useSafeAreaInsets(void);
extern Rect useSafeAreaFrame(void);

static zx_value area_sync, area_view, area_dimensions, area_state, area_effect,
    area_context, area_read;

static zx_value area_metrics(void) {
  zx_value raw = zxv_call2(area_sync, zxv_string("safeArea"), zxv_array()),
           window = zxv_method1(area_dimensions, "get", zxv_string("window"));
  zx_value insets = zxv_record("top", zxv_number(u_num(raw, "paddingTop")), "left",
                               zxv_number(u_num(raw, "paddingLeft")), "right",
                               zxv_number(u_num(raw, "paddingRight")), "bottom",
                               zxv_number(u_num(raw, "paddingBottom")));
  return zxv_record("insets", insets, "frame",
                    zxv_record("x", zxv_number(0), "y", zxv_number(0), "width",
                               u_get(window, "width"), "height",
                               u_get(window, "height")));
}

/* Unchanged metrics keep their object, so nothing renders for them. */
static zx_value area_next(zx_value previous) {
  static const char *insets[] = {"top", "right", "bottom", "left"},
                    *frame[] = {"x", "y", "width", "height"};
  zx_value next = area_metrics(), old = u_get(previous, "insets"),
           new = u_get(next, "insets");
  for (size_t i = 0; i < u_count(insets); i++) {
    if (u_num(old, insets[i]) != u_num(new, insets[i])) {
      return next;
    }
  }
  old = u_get(previous, "frame");
  new = u_get(next, "frame");
  for (size_t i = 0; i < u_count(frame); i++) {
    if (u_num(old, frame[i]) != u_num(new, frame[i])) {
      return next;
    }
  }
  return previous;
}

static zx_value area_update(zx_value setter, zx_value args) {
  (void)args;
  return zxv_call1(setter, zxv_callback(area_next));
}

static zx_value area_watch(zx_value setter, zx_value args) {
  (void)args;
  area_update(setter, zxv_undefined());
  return u_get(zxv_method2(area_dimensions, "addEventListener", zxv_string("change"),
                           zxv_bind(area_update, setter)),
               "remove");
}

static zx_value area_provider(zx_value props) {
  zx_value initial = u_get(props, "initialMetrics"),
           pair = zxv_call1(
               area_state, u_is_object(initial) ? initial : zxv_callback(area_metrics));
  zxv_call2(area_effect, zxv_bind(area_watch, u_at(pair, 1)), zxv_array());
  return zxv_call1(
      u_get(area_context, "Provider"),
      zxv_record("value", u_at(pair, 0), "children", u_get(props, "children")));
}

static zx_value area_hook(zx_value key, zx_value args) {
  (void)args;
  zx_value value = zxv_call1(area_read, area_context);
  if (!u_is_object(value)) {
    zxv_throw(zxv_error(zxv_string("Missing SafeAreaProvider")));
  }
  return zxv_get(value, key);
}

static zx_value area_render(zx_value props) {
  zx_value input = zxv_object(), keys = zxv_keys(props), edges = u_get(props, "edges"),
           style = zxv_object();
  for (size_t i = 0; i < u_length(keys); i++) {
    zxv_set(input, u_at(keys, i), zxv_get(props, u_at(keys, i)));
  }
  zx_value metrics = zxv_call1(area_read, area_context),
           inset = u_get(u_is_object(metrics) ? metrics : area_metrics(), "insets");
  zx_value base = zxv_method1(zxv_import("./native.c", "StyleSheet"), "flatten",
                              u_get(props, "style"));
  if (!u_is_object(base)) {
    base = zxv_object();
  }
  const char *sides[] = {"top", "bottom", "left", "right"},
             *padding[] = {"paddingTop", "paddingBottom", "paddingLeft",
                           "paddingRight"},
             *margin[] = {"marginTop", "marginBottom", "marginLeft", "marginRight"};
  int use_margin = u_is(u_get(props, "mode"), "margin");
  for (size_t i = 0; i < 4; i++) {
    zx_value key = zxv_string(sides[i]);
    if (zxv_is_array(edges) && u_value_number(zxv_method1(edges, "indexOf", key)) < 0) {
      continue;
    }
    zx_value specific = zxv_string(use_margin ? margin[i] : padding[i]),
             n = zxv_get(base, specific);
    if (!zxv_is_number(n)) {
      n = u_get(base, use_margin ? (i < 2 ? "marginVertical" : "marginHorizontal")
                                 : (i < 2 ? "paddingVertical" : "paddingHorizontal"));
    }
    if (!zxv_is_number(n)) {
      n = u_get(base, use_margin ? "margin" : "padding");
    }
    zxv_set(style, specific,
            zxv_number(u_value_number(n) + u_value_number(zxv_get(inset, key))));
  }
  u_set(input, "style", zxv_list(base, style));
  return zxv_call1(area_view, input);
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface EdgeInsets { top: number; right: number; bottom: number; "
      "left: number; }\n"
      "export interface Rect { x: number; y: number; width: number; height: number; "
      "}\n"
      "export interface Metrics { insets: EdgeInsets; frame: Rect; }\n"
      "export declare const initialWindowMetrics: Metrics | null;\n"
      "export declare const SafeAreaProvider: (props: { initialMetrics?: Metrics | "
      "null; children?: any; style?: any }) => any;\n"
      "export declare const SafeAreaView: (props: { edges?: any; mode?: \"padding\" "
      "| \"margin\"; children?: any; style?: any; testID?: string }) => any;\n"
      "export declare const useSafeAreaInsets: () => EdgeInsets;\n"
      "export declare const useSafeAreaFrame: () => Rect;\n");
  zxv_declared_public();
  area_sync = zxv_import("./native.c", "react_android_sync");
  area_view = zxv_import("./native.c", "View");
  area_dimensions = zxv_import("./native.c", "Dimensions");
  area_state = zxv_import("./react.c", "react_state");
  area_effect = zxv_import("./react.c", "react_effect");
  area_read = zxv_import("./react.c", "react_read_context");
  area_context = zxv_call1(zxv_import("./react.c", "react_context"), zxv_null());
  zx_value wrap = zxv_import("./react.c", "react_component");
  zxv_export("initialWindowMetrics",
             u_is(u_get(zxv_import("./native.c", "Platform"), "OS"), "android")
                 ? area_metrics()
                 : zxv_null());
  zxv_export("SafeAreaProvider", zxv_call1(wrap, zxv_callback(area_provider)));
  zxv_export("SafeAreaView", zxv_call1(wrap, zxv_callback(area_render)));
  zxv_export("useSafeAreaInsets", zxv_bind(area_hook, zxv_string("insets")));
  zxv_export("useSafeAreaFrame", zxv_bind(area_hook, zxv_string("frame")));
}
