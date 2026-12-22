#include "../ui/components.h"
/* The container owns history, while the navigator supplies the screen map.
 * Each pushed route has an independent React identity even for the same name. */
static zx_value nav_context, route_context, nav_read, nav_effect, nav_ref, nav_state,
    nav_back, nav_component, nav_element;
static unsigned nav_serial;

static void nav_copy(zx_value dest, zx_value source) {
  zx_value keys = zxv_keys(source);
  for (size_t i = 0; i < u_length(keys); i++) {
    zxv_set(dest, u_at(keys, i), zxv_get(source, u_at(keys, i)));
  }
}

static zx_value nav_handle(zx_value owner, zx_value args) {
  (void)args;
  return u_get(owner, "api");
}

static zx_value nav_route(zx_value name, zx_value params) {
  return zxv_record(
      "name", name, "params", params, "key",
      zxv_concat(u_suffix(name, "-"), zxv_to_string(zxv_number(++nav_serial))));
}

static zx_value nav_current(zx_value owner) {
  zx_value routes = u_get(owner, "routes");
  return u_length(routes) ? u_at(routes, u_length(routes) - 1) : zxv_undefined();
}

static zx_value nav_snapshot(zx_value owner) {
  zx_value routes = u_get(owner, "routes");
  return zxv_record("index", zxv_number((double)u_length(routes) - 1), "routes", routes,
                    "type", zxv_string("stack"));
}

static zx_value nav_action(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), op = u_get(binding, "op"),
           routes = u_get(owner, "routes"), name = u_at(args, 0),
           params = u_at(args, 1), current = nav_current(owner);
  size_t length = u_length(routes);
  if (u_is(op, "getState")) {
    return nav_snapshot(owner);
  }
  if (u_is(op, "getCurrentRoute")) {
    return current;
  }
  if (u_is(op, "canGoBack")) {
    return zxv_boolean(length > 1);
  }
  if (u_is(op, "isReady")) {
    return zxv_boolean(length > 0);
  }
  zx_value next = zxv_array();
  if (u_is(op, "goBack") || u_is(op, "pop") || u_is(op, "popToTop")) {
    if (length < 2) {
      return zxv_boolean(0);
    }
    double count = u_is(op, "popToTop")  ? length - 1
                   : zxv_is_number(name) ? u_value_number(name)
                                         : 1;
    if (count <= 0) {
      return zxv_boolean(0);
    }
    length = count >= length ? 1 : length - (size_t)count;
    for (size_t i = 0; i < length; i++) {
      u_push(next, u_at(routes, i));
    }
  } else if (u_is(op, "reset")) {
    zx_value requested = u_get(name, "routes");
    if (!u_length(requested)) {
      zxv_throw(zxv_error(zxv_string("Empty navigation state")));
    }
    for (size_t i = 0; i < u_length(requested); i++) {
      zx_value record = u_at(requested, i);
      u_push(next, nav_route(u_get(record, "name"), u_get(record, "params")));
    }
  } else {
    int update =
        u_is(op, "setParams") || (u_is(op, "navigate") && u_is_object(current) &&
                                  zxv_equal(name, u_get(current, "name")));
    if (u_is(op, "setParams")) {
      params = zxv_object();
      zx_value prev = u_get(current, "params");
      if (u_is_object(prev)) {
        nav_copy(params, prev);
      }
      nav_copy(params, name);
      name = u_get(current, "name");
    }
    if (!zxv_is_string(name) || !u_is_object(zxv_get(u_get(owner, "screens"), name))) {
      zxv_throw(zxv_error(zxv_string("Unknown navigation route")));
    }
    if (length && (update || u_is(op, "replace"))) {
      length--;
    }
    for (size_t i = 0; i < length; i++) {
      u_push(next, u_at(routes, i));
    }
    zx_value route = nav_route(name, params);
    if (update) {
      u_set(route, "key", u_get(current, "key"));
    }
    u_push(next, route);
  }
  u_set(owner, "routes", next);
  zxv_call1(u_get(owner, "update"), zxv_object());
  zx_value change = u_get(owner, "change");
  if (u_is_function(change)) {
    zxv_call1(change, nav_snapshot(owner));
  }
  return zxv_boolean(1);
}

static zx_value nav_create(void) {
  zx_value api = zxv_object(), owner = zxv_record("routes", zxv_array(), "screens",
                                                  zxv_object(), "api", api);
  const char *ops[] = {
      "navigate", "push",     "replace",   "reset",    "setParams",       "goBack",
      "pop",      "popToTop", "canGoBack", "getState", "getCurrentRoute", "isReady"};
  for (size_t i = 0; i < u_count(ops); i++) {
    u_set(api, ops[i],
          zxv_bind(nav_action, zxv_record("owner", owner, "op", zxv_string(ops[i]))));
  }
  return owner;
}

static zx_value nav_hardware(zx_value api, zx_value args) {
  (void)args;
  return zxv_method0(api, "goBack");
}

static zx_value nav_mount(zx_value owner, zx_value args) {
  (void)args;
  zx_value ready = u_get(owner, "ready"), api = u_get(owner, "api");
  if (u_is_function(ready)) {
    zxv_call0(ready);
  }
  return u_get(zxv_method2(nav_back, "addEventListener",
                           zxv_string("hardwareBackPress"),
                           zxv_bind(nav_hardware, api)),
               "remove");
}

static zx_value nav_container(zx_value props) {
  zx_value slot = zxv_call1(nav_ref, zxv_null()), owner = u_get(slot, "current"),
           pair = zxv_call1(nav_state, zxv_null());
  if (u_is_null(owner)) {
    owner = nav_create();
    u_set(slot, "current", owner);
  }
  u_set(owner, "update", u_at(pair, 1));
  u_set(owner, "change", u_get(props, "onStateChange"));
  u_set(owner, "ready", u_get(props, "onReady"));
  zxv_call2(nav_effect, zxv_bind(nav_mount, owner), zxv_array());
  zxv_call3(zxv_import("./react.c", "react_imperative"), u_get(props, "ref"),
            zxv_bind(nav_handle, owner), zxv_list(owner));
  return zxv_call1(u_get(nav_context, "Provider"),
                   zxv_record("value", owner, "children", u_get(props, "children")));
}

static zx_value nav_owner(void) {
  zx_value owner = zxv_call1(nav_read, nav_context);
  if (!u_is_object(owner)) {
    zxv_throw(zxv_error(zxv_string("Missing NavigationContainer")));
  }
  return owner;
}

static zx_value nav_hook(void) {
  return u_get(nav_owner(), "api");
}

static zx_value route_hook(void) {
  zx_value route = zxv_call1(nav_read, route_context);
  if (!u_is_object(route)) {
    zxv_throw(zxv_error(zxv_string("Missing route context")));
  }
  return route;
}

static zx_value nav_screen(zx_value props) {
  return u_element(zxv_string("screen"), props, zxv_array());
}

static zx_value nav_stack(zx_value props) {
  zx_value owner = nav_owner(), children = u_get(props, "children"),
           screens = zxv_object(), initial = u_get(props, "initialRouteName");
  if (!zxv_is_array(children)) {
    children = zxv_list(children);
  }
  for (size_t i = 0; i < u_length(children); i++) {
    zx_value item = u_eval(u_at(children, i)), spec = u_get(item, "props"),
             name = u_get(spec, "name");
    if (!zxv_is_string(name) || !u_is_function(u_get(spec, "component"))) {
      zxv_throw(zxv_error(zxv_string("Expected named stack screen")));
    }
    if (u_is_undefined(initial)) {
      initial = name;
    }
    zxv_set(screens, name, spec);
  }
  u_set(owner, "screens", screens);
  if (!u_length(u_get(owner, "routes"))) {
    zx_value first = zxv_get(screens, initial);
    if (!u_is_object(first)) {
      zxv_throw(zxv_error(zxv_string("Missing initial screen")));
    }
    u_set(owner, "routes", zxv_list(nav_route(initial, u_get(first, "initialParams"))));
  }
  zx_value routes = u_get(owner, "routes"), stack = zxv_array();
  for (size_t i = 0; i < u_length(routes); i++) {
    zx_value route = u_at(routes, i), spec = zxv_get(screens, u_get(route, "name"));
    if (!u_is_object(spec)) {
      zxv_throw(zxv_error(zxv_string("Unknown screen")));
    }
    zx_value screen = zxv_call3(nav_element, u_get(spec, "component"),
                                zxv_record("key", u_get(route, "key"), "route", route,
                                           "navigation", u_get(owner, "api")),
                                zxv_undefined());
    screen = zxv_call1(
        u_get(route_context, "Provider"),
        zxv_record("key", u_get(route, "key"), "value", route, "children", screen));
    /* A hidden route still has layout, so its scrollports keep their offsets. */
    zx_value style = zxv_record("display", zxv_string("flex"));
    if (i + 1 < u_length(routes)) {
      u_set(style, "position", zxv_string("absolute"));
      u_set(style, "width", zxv_string("100%"));
      u_set(style, "visibility", zxv_string("hidden"));
      u_set(style, "pointerEvents", zxv_string("none"));
    }
    u_push(stack, zxv_call1(zxv_import("./native.c", "View"),
                            zxv_record("key", u_get(route, "key"), "style", style,
                                       "children", screen)));
  }
  return stack;
}

static zx_value nav_factory(void) {
  return zxv_record("Screen", zxv_callback(nav_screen), "Navigator",
                    zxv_call1(nav_component, zxv_callback(nav_stack)));
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface Route { name: string; key: string; params?: any; }\n"
      "export interface NavigationState { routes: Route[]; index: number; type: "
      "string; }\n"
      "export interface Navigation { navigate(name: string, params?: any): void; "
      "push(name: string, params?: any): void; replace(name: string, params?: any): "
      "void; goBack(): void; pop(count?: number): void; popToTop(): void; "
      "setParams(params: any): void; canGoBack(): boolean; getState(): "
      "NavigationState; getCurrentRoute(): Route; isReady(): boolean; reset(state: "
      "{ index?: number; routes: { name: string; params?: any }[] }): void; }\n"
      "export interface Stack { Navigator: (props: { initialRouteName?: string; "
      "screenOptions?: any; children?: any }) => any; Screen: (props: { name: "
      "string; initialParams?: any; options?: any; component: (props: any) => any "
      "}) => any; }\n"
      "export declare const NavigationContainer: (props: { ref?: any; onReady?: () "
      "=> any; onStateChange?: (state: NavigationState) => any; children?: any }) "
      "=> any;\n"
      "export declare const useNavigation: () => any;\n"
      "export declare const useRoute: () => any;\n"
      "export declare const createNativeStackNavigator: () => Stack;\n");
  nav_context = zxv_call1(zxv_import("./react.c", "react_context"), zxv_null());
  route_context = zxv_call1(zxv_import("./react.c", "react_context"), zxv_null());
  nav_read = zxv_import("./react.c", "react_read_context");
  nav_effect = zxv_import("./react.c", "react_effect");
  nav_ref = zxv_import("./react.c", "react_ref");
  nav_state = zxv_import("./react.c", "react_state");
  nav_back = zxv_import("./native.c", "BackHandler");
  nav_element = zxv_import("./react.c", "react_element");
  nav_component = zxv_import("./react.c", "react_component");
  zxv_export("NavigationContainer",
             zxv_call1(nav_component, zxv_callback(nav_container)));
  zxv_export("useNavigation", zxv_callback(nav_hook));
  zxv_export("useRoute", zxv_callback(route_hook));
  zxv_export("createNativeStackNavigator", zxv_callback(nav_factory));
}
