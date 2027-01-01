/* ZX addresses a rendered node by id. React Native exposes an opaque numeric
 * tag instead. Associate them only while the owning ref is mounted. */
static zx_value managers, mounted_views, last_handle, manager_layout;

static zx_value node_handle(zx_value ref) {
  if (zxv_is_number(ref)) {
    return ref;
  }
  if (u_is_object(ref)) {
    zx_value tag = u_get(ref, "_nativeTag");
    if (zxv_is_number(tag)) {
      return tag;
    }
    zx_value current = u_get(ref, "current");
    if (u_is_object(current) && zxv_is_number(u_get(current, "_nativeTag"))) {
      return u_get(current, "_nativeTag");
    }
  }
  return zxv_null();
}

static zx_value mounted_handle(zx_value ref) {
  zx_value tag = node_handle(ref);
  if (zxv_is_number(tag)) {
    return zxv_get(mounted_views, zxv_to_string(tag));
  }
  return zxv_undefined();
}

#include "native_element.h"

static zx_value handle_bounds(zx_value ref) {
  zx_value mounted = mounted_handle(ref);
  return u_is_object(mounted) ? window_sized(zxv_bounds(u_get(mounted, "_id")))
                              : zxv_undefined();
}

static int is_dialog(zx_value ref) {
  zx_value trail = element_trail(mounted_handle(ref));
  return u_is_object(trail) &&
         u_is(u_get(u_at(u_get(trail, "nodes"), 0), "tag"), "dialog");
}

/* The first pair is relative to the parent, the last one to the window. A dialog has a
 * window of its own and starts there. */
static zx_value measure_view(zx_value ref, zx_value fn) {
  zx_value bounds = handle_bounds(ref);
  if (!u_is_object(bounds)) {
    return zxv_call0(fn);
  }
  int apart = is_dialog(ref);
  return zxv_call(fn, zxv_list(apart ? zxv_number(0) : u_get(bounds, "offsetX"),
                               apart ? zxv_number(0) : u_get(bounds, "offsetY"),
                               u_get(bounds, "width"), u_get(bounds, "height"),
                               u_get(bounds, "x"), u_get(bounds, "y")));
}

static zx_value measure_window(zx_value ref, zx_value fn) {
  zx_value bounds = handle_bounds(ref);
  if (!u_is_object(bounds)) {
    return zxv_call0(fn);
  }
  return zxv_call(fn, zxv_list(u_get(bounds, "x"), u_get(bounds, "y"),
                               u_get(bounds, "width"), u_get(bounds, "height")));
}

static zx_value measure_relative(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value bounds = handle_bounds(u_at(args, 0)), parent = handle_bounds(u_at(args, 1));
  if (!u_is_object(bounds) || !u_is_object(parent)) {
    return zxv_call0(u_at(args, 2));
  }
  return zxv_call(u_at(args, 3),
                  zxv_list(zxv_number(u_num(bounds, "x") - u_num(parent, "x")),
                           zxv_number(u_num(bounds, "y") - u_num(parent, "y")),
                           u_get(bounds, "width"), u_get(bounds, "height")));
}

static zx_value ref_measure(zx_value unused, zx_value args) {
  (void)unused;
  measure_view(u_at(args, 0), u_at(args, 1));
  return zxv_undefined();
}

static zx_value ref_window(zx_value unused, zx_value args) {
  (void)unused;
  measure_window(u_at(args, 0), u_at(args, 1));
  return zxv_undefined();
}

static zx_value ref_relative(zx_value unused, zx_value args) {
  /* React Native takes the success callback before the optional failure one. */
  zx_value fail = u_at(args, 3), done = u_at(args, 2);
  if (!u_is_object(handle_bounds(u_at(args, 0))) ||
      !u_is_object(handle_bounds(u_at(args, 1)))) {
    return u_is_function(fail) ? zxv_call0(fail) : zxv_undefined();
  }
  measure_relative(unused, zxv_list(u_at(args, 0), u_at(args, 1), fail, done));
  return zxv_undefined();
}

static zx_value ref_focus(zx_value unused, zx_value args) {
  (void)unused;
  zx_value handle = u_at(args, 0), state = u_get(handle, "_field");
  if (u_is_object(state)) {
    zx_value props = u_get(state, "props"), only = u_read(props, "readOnly");
    int disabled = u_is_undefined(only) || u_is_null(only)
                       ? zxv_equal(u_read(props, "editable"), zxv_boolean(0))
                       : zxv_truth(only);
    if (disabled || zxv_equal(state, focused_input) ||
        !u_is_object(mounted_handle(handle))) {
      return zxv_undefined();
    }
    set_input_focus(state, 1);
  }
  zxv_focus(u_get(handle, "_id"));
  return zxv_undefined();
}

static zx_value ref_blur(zx_value unused, zx_value args) {
  (void)unused;
  zx_value state = u_get(u_at(args, 0), "_field");
  if (u_is_object(state)) {
    if (!zxv_equal(state, focused_input)) {
      return zxv_undefined();
    }
    set_input_focus(state, 0);
  }
  zxv_focus(zxv_string(""));
  return zxv_undefined();
}

/* These props win over the rendered ones until the view unmounts. */
static zx_value ref_native_props(zx_value unused, zx_value args) {
  (void)unused;
  zx_value handle = u_at(args, 0), props = u_at(args, 1), apply;
  apply = u_get(handle, "applyAnimated");
  if (!u_is_function(apply) || !u_is_object(props)) {
    return zxv_undefined();
  }
  zx_value next = zxv_object(), last = u_get(handle, "_native");
  if (u_is_object(last)) {
    merge(next, last);
  }
  zx_value style = zxv_object();
  if (u_is_object(u_get(next, "style"))) {
    merge(style, u_get(next, "style"));
  }
  if (u_is_object(u_get(props, "style"))) {
    merge(style, u_get(props, "style"));
  }
  merge(next, props);
  u_set(next, "style", style);
  u_set(handle, "_native", next);
  return zxv_call1(apply, next);
}

/* The responder is distinct from its native host. Both expose the same
 * imperative methods and address the same scroll container. */
static zx_value responder_prototype;

static zx_value scroll_host(zx_value args) {
  zx_value self = u_at(args, 0), host = u_get(self, "_scrollHost");
  return u_is_object(host) ? host : self;
}

static zx_value scroll_responder(zx_value unused, zx_value args) {
  (void)unused;
  zx_value host = scroll_host(args), responder = u_get(host, "_responder");
  if (!u_is_object(responder)) {
    responder = with_prototype(zxv_record("_scrollHost", host), responder_prototype);
    u_set(host, "_responder", responder);
  }
  return responder;
}

static zx_value scroll_inner(zx_value unused, zx_value args) {
  (void)unused;
  zx_value inner = u_get(scroll_host(args), "_inner");
  return u_is_object(inner) ? inner : zxv_null();
}

static zx_value scroll_inner_tag(zx_value unused, zx_value args) {
  return node_handle(scroll_inner(unused, args));
}

static zx_value scroll_ref_to(zx_value unused, zx_value args) {
  (void)unused;
  zx_value id = u_get(scroll_host(args), "_id"), place = u_at(args, 1);
  int options = u_is_object(place);
  double x = options ? u_num(place, "x") : u_at_number(args, 2),
         y = options ? u_num(place, "y") : u_at_number(args, 1);
  int animated =
      options ? animated_command(place) : !zxv_equal(u_at(args, 3), zxv_boolean(0));
  scroll_view_to(id, 1, x, animated);
  scroll_view_to(id, 0, y, animated);
  return zxv_undefined();
}

static zx_value scroll_ref_end(zx_value unused, zx_value args) {
  (void)unused;
  zx_value handle = scroll_host(args);
  scroll_view_to(u_get(handle, "_id"), zxv_truth(u_get(handle, "_horizontal")),
                 2147483647, animated_command(u_at(args, 1)));
  return zxv_undefined();
}

/* Only iOS can zoom a scroll view. */
static zx_value scroll_zoom(zx_value unused, zx_value args) {
  (void)unused;
  (void)args;
  zxv_throw(zxv_error(zxv_string("zoomToRect is not implemented")));
  return zxv_undefined();
}

static zx_value scroll_field_told(zx_value wish, zx_value place) {
  zx_value keyboard = keyboard_metrics();
  double edge = u_is_object(keyboard)
                    ? u_num(keyboard, "screenY")
                    : u_num(dimensions(zxv_string("window")), "height"),
         y = u_at_number(place, 1) - edge + u_at_number(place, 3) +
             u_num(wish, "extra");
  if (zxv_truth(u_get(wish, "least"))) {
    y = fmax(0, y);
  }
  scroll_view_to(u_get(u_get(wish, "handle"), "_id"), 0, y, 1);
  return zxv_undefined();
}

static zx_value scroll_field_lost(void) {
  return zxv_undefined();
}

/* Scrolls so far that a field ends where the keyboard begins. As in React Native, the
 * view counts as one over the whole screen. */
static zx_value scroll_to_keyboard(zx_value unused, zx_value args) {
  (void)unused;
  zx_value handle = scroll_host(args), field = u_at(args, 1),
           wish = zxv_record("handle", handle, "extra",
                             zxv_number(u_at_number(args, 2)), "least", u_at(args, 3));
  if (zxv_is_number(field)) {
    field = mounted_handle(field);
  }
  zx_value inner = scroll_inner(zxv_undefined(), zxv_list(handle));
  return ref_relative(zxv_undefined(),
                      zxv_list(field, inner, zxv_bind(scroll_field_told, wish),
                               zxv_callback(scroll_field_lost)));
}

/* Ziran's scroll bars stay visible while there is something to scroll. */
static zx_value scroll_ref_flash(zx_value unused, zx_value args) {
  (void)unused;
  (void)args;
  return zxv_undefined();
}

static zx_value scroll_ref_self(zx_value unused, zx_value args) {
  (void)unused;
  return scroll_host(args);
}

static zx_value scroll_ref_tag(zx_value unused, zx_value args) {
  (void)unused;
  return node_handle(scroll_host(args));
}

static void install_handles(void) {
  install_elements();
  element_method(element_prototype, "measure", ref_measure);
  element_method(element_prototype, "measureInWindow", ref_window);
  element_method(element_prototype, "measureLayout", ref_relative);
  element_method(element_prototype, "focus", ref_focus);
  element_method(element_prototype, "blur", ref_blur);
  element_method(element_prototype, "setNativeProps", ref_native_props);
  responder_prototype = zxv_object();
  element_method(responder_prototype, "scrollTo", scroll_ref_to);
  element_method(responder_prototype, "scrollToEnd", scroll_ref_end);
  element_method(responder_prototype, "flashScrollIndicators", scroll_ref_flash);
  element_method(responder_prototype, "scrollResponderZoomTo", scroll_zoom);
  element_method(responder_prototype, "scrollResponderScrollNativeHandleToKeyboard",
                 scroll_to_keyboard);
  element_method(responder_prototype, "getScrollResponder", scroll_responder);
  element_method(responder_prototype, "getNativeScrollRef", scroll_ref_self);
  element_method(responder_prototype, "getScrollableNode", scroll_ref_tag);
  element_method(responder_prototype, "getInnerViewRef", scroll_inner);
  element_method(responder_prototype, "getInnerViewNode", scroll_inner_tag);
  scroll_prototype = with_prototype(zxv_object(), element_prototype);
  merge(scroll_prototype, responder_prototype);
  field_prototype = with_prototype(zxv_object(), element_prototype);
  element_method(field_prototype, "clear", ref_clear);
  element_method(field_prototype, "isFocused", ref_focused);
  element_method(field_prototype, "getNativeRef", scroll_ref_self);
  element_method(field_prototype, "setSelection", ref_select);
}

static void assign_handle(zx_value ref, zx_value value) {
  if (u_is_function(ref)) {
    zxv_call1(ref, value);
  } else if (u_is_object(ref)) {
    u_set(ref, "current", value);
  }
}

static zx_value forward_inner(zx_value binding, zx_value args) {
  zx_value inner = u_at(args, 0);
  u_set(u_get(binding, "host"), "_inner", inner);
  assign_handle(u_get(binding, "ref"), inner);
  return zxv_undefined();
}

static zx_value unmount_handle(zx_value binding, zx_value args) {
  (void)args;
  zx_value handle = u_get(binding, "handle");
  zx_value field = u_get(handle, "_field");
  if (u_is_object(field) && zxv_equal(field, focused_input)) {
    set_input_focus(field, 0);
  }
  zx_value owners = u_get(handle, "_captures");
  if (u_is_object(owners)) {
    zx_value keys = zxv_keys(owners);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      if (zxv_equal(zxv_get(owners, key), handle)) {
        zxv_delete_property(owners, key);
      }
    }
    u_set(handle, "_captures", zxv_undefined());
  }
  zxv_set(mounted_views, zxv_to_string(u_get(handle, "_nativeTag")), zxv_undefined());
  if (zxv_equal(zxv_get(mounted_ids, u_get(handle, "_id")), handle)) {
    zxv_set(mounted_ids, u_get(handle, "_id"), zxv_undefined());
  }
  assign_handle(u_get(binding, "ref"), zxv_null());
  return zxv_undefined();
}

static zx_value mount_handle(zx_value binding, zx_value args) {
  (void)args;
  zx_value handle = u_get(binding, "handle");
  zxv_set(mounted_views, zxv_to_string(u_get(handle, "_nativeTag")), handle);
  zxv_set(mounted_ids, u_get(handle, "_id"), handle);
  assign_handle(u_get(binding, "ref"), handle);
  return zxv_bind(unmount_handle, binding);
}

/* Native animated events observe the same payload as the component callback.
 * The mapping belongs to the mounted tag and never replaces its listener. */
static zx_value animated_input(zx_value binding, zx_value args) {
  zx_value mappings = zxv_get(u_get(binding, "events"), u_get(binding, "name")),
           fn = u_get(binding, "fn");
  for (size_t i = 0; i < u_length(mappings); i++) {
    zx_value entry = u_at(mappings, i), path = u_get(entry, "path"),
             payload = u_get(u_at(args, 0), "nativeEvent");
    for (size_t j = 0; j < u_length(path) && u_is_object(payload); j++) {
      payload = zxv_get(payload, u_at(path, j));
    }
    if (zxv_is_number(payload)) {
      zxv_method1(u_get(entry, "channel"), "setValue", payload);
    }
  }
  return u_is_function(fn) ? zxv_call(fn, args) : zxv_undefined();
}

#include "native_onlayout.h"

static zx_value render_handle(zx_value entry, zx_value args) {
  zx_value component = u_get(entry, "render"), props = u_at(args, 0),
           ref = u_get(props, "ref"), slot = zxv_call1(gesture_ref, zxv_null()),
           handle = u_get(slot, "current"),
           kind = u_get(u_get(entry, "config"), "uiViewClassName");
  int scrolls = u_is(kind, "RCTScrollView"), types = u_is(kind, "AndroidTextInput");
  if (u_is_null(handle)) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    handle = with_prototype(
        zxv_record("_nativeTag", last_handle, "events", zxv_object(), "_name", kind),
        scrolls ? scroll_prototype
        : types ? field_prototype
                : element_prototype);
    u_set(slot, "current", handle);
  }
  if (scrolls) {
    u_set(handle, "_horizontal", u_read(props, "horizontal"));
  }
  zx_value input = zxv_object();
  merge(input, props);
  if (scrolls) {
    zx_value inner = u_get(props, "innerViewRef");
    if (!u_is_function(u_get(handle, "_forwardInner")) ||
        !zxv_equal(inner, u_get(handle, "_innerRef"))) {
      u_set(handle, "_innerRef", inner);
      u_set(handle, "_forwardInner",
            zxv_bind(forward_inner, zxv_record("host", handle, "ref", inner)));
    }
    u_set(input, "innerViewRef", u_get(handle, "_forwardInner"));
  }
  zx_value state = zxv_call1(state_hook, zxv_null()), animated_props = u_at(state, 0);
  u_set(handle, "applyAnimated", u_at(state, 1));
  zx_value events = u_get(handle, "events"), names = zxv_keys(events);
  u_set(handle, "refreshEvents", u_at(zxv_call1(state_hook, zxv_null()), 1));
  for (size_t i = 0; i < u_length(names); i++) {
    zx_value name = u_at(names, i);
    if (u_length(zxv_get(events, name))) {
      zxv_set(input, name,
              zxv_bind(animated_input, zxv_record("events", events, "name", name, "fn",
                                                  zxv_get(input, name))));
    }
  }
  if (u_is_object(animated_props)) {
    merge(input, animated_props);
    zx_value set = u_get(animated_props, "style"), own = u_read(props, "style");
    if (u_is(kind, "RCTActivityIndicatorView")) {
      /* The reference is the spinner. The program's style belongs to the box around. */
      u_set(input, "style", own);
      u_set(input, "spinnerStyle", set);
    } else {
      zx_value style = zxv_object();
      merge(style, own);
      merge(style, set);
      u_set(input, "style", style);
    }
  }
  watch_layout(input, handle);
  watch_detail(input, handle, kind);
  u_set(input, "ref", zxv_undefined());
  if (types) {
    u_set(input, "fieldHandle", handle);
  }
  zx_value id = view_id(props);
  if (!zxv_is_string(id)) {
    id = u_read(props, "testID");
  }
  u_set(handle, "id", zxv_is_string(id) ? id : zxv_string(""));
  if (!zxv_is_string(id)) {
    id = zxv_concat(zxv_string("rn-view-"), zxv_to_string(u_get(handle, "_nativeTag")));
  }
  u_set(handle, "_id", id);
  u_set(input, "nativeID", id);
  zxv_call2(manager_layout,
            zxv_bind(mount_handle, zxv_record("ref", ref, "handle", handle)),
            zxv_list(ref, id));
  return zxv_call1(component, input);
}

static zx_value render_managed(zx_value entry, zx_value args) {
  zx_value props = u_at(args, 0), ref = u_get(props, "ref"),
           kind = u_get(u_get(entry, "config"), "uiViewClassName");
  int mounted = u_is_function(ref) || u_is_object(ref) ||
                u_is_function(u_get(props, "onLayout")) ||
                /* TextInput.State hands out the field with the focus. */
                u_is(kind, "AndroidTextInput") || watches_detail(props, kind);
  return zxv_call1(u_get(entry, mounted ? "withRef" : "render"), props);
}

/* COMPONENT with a mounted handle while the app holds a reference or watches its
 * place. NAME is the native view behind it. */
static zx_value handle_view(const char *name, zx_value component) {
  zx_value entry = zxv_record(
      "render", component, "config",
      zxv_record("uiViewClassName", zxv_string(name), "Commands",
                 zxv_record("focus", zxv_string("focus"), "blur", zxv_string("blur"))));
  u_set(entry, "withRef", zxv_call1(wrap_component, zxv_bind(render_handle, entry)));
  u_set(entry, "component", zxv_bind(render_managed, entry));
  return entry;
}

static zx_value register_view(const char *name, zx_value component) {
  zx_value entry = handle_view(name, component);
  u_set(managers, name, entry);
  return u_get(entry, "component");
}

/* A component that draws an ordinary view of its own. */
static zx_value touch_view(zx_value component) {
  return u_get(handle_view("RCTView", component), "component");
}

static zx_value view_config(zx_value name) {
  zx_value entry = zxv_get(managers, name);
  return u_is_object(entry) ? u_get(entry, "config") : zxv_null();
}

static zx_value has_view(zx_value name) {
  return zxv_boolean(!u_is_null(view_config(name)));
}

/* TextInput.State: the field with the focus. */
static zx_value field_current(void) {
  zx_value handle =
      u_is_object(focused_input) ? u_get(focused_input, "handle") : zxv_undefined();
  return u_is_object(handle) ? handle : zxv_null();
}

static zx_value field_current_tag(void) {
  return node_handle(field_current());
}

static zx_value field_take(zx_value handle) {
  return u_is_object(handle) ? ref_focus(zxv_undefined(), zxv_list(handle))
                             : zxv_undefined();
}

static zx_value field_leave(zx_value handle) {
  return u_is_object(handle) ? ref_blur(zxv_undefined(), zxv_list(handle))
                             : zxv_undefined();
}

static zx_value field_state(void) {
  return zxv_record("currentlyFocusedInput", zxv_callback(field_current),
                    "currentlyFocusedField", zxv_callback(field_current_tag),
                    "focusTextInput", zxv_callback(field_take), "blurTextInput",
                    zxv_callback(field_leave));
}

static zx_value require_component(zx_value name) {
  zx_value entry = zxv_get(managers, name);
  if (!u_is_object(entry)) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Unknown native component: "), name)));
  }
  return u_get(entry, "component");
}

static zx_value codegen_view(zx_value name, zx_value options) {
  zx_value paper = zxv_undefined(), older = zxv_undefined();
  if (u_is_object(options)) {
    paper = u_get(options, "paperComponentName");
    older = u_get(options, "paperComponentNameDeprecated");
  }
  /* The older name is only for a host without the new one. */
  if (!is_nothing(older)) {
    paper = u_is_object(zxv_get(managers, name)) ? name : older;
    if (!u_is_object(zxv_get(managers, paper))) {
      zx_value text =
          zxv_concat(zxv_string("Failed to find native component for either "), name);
      zxv_throw(zxv_error(zxv_concat(u_suffix(text, " or "), older)));
    }
  }
  return require_component(zxv_is_string(paper) ? paper : name);
}

static zx_value component_get(zx_value name, zx_value provider) {
  zx_value component = require_component(name);
  if (u_is_function(provider)) {
    zx_value config = view_config(name), custom = zxv_call0(provider);
    merge(config, custom);
    u_set(config, "uiViewClassName", name);
  }
  return component;
}

/* A program may say once which native components there are. */
static zx_value component_choice;

static zx_value component_choose(zx_value provider) {
  if (!u_is_function(component_choice)) {
    component_choice = provider;
  }
  return zxv_undefined();
}

static zx_value component_missing(void) {
  return zxv_null();
}

static zx_value component_or_none(zx_value name, zx_value provider) {
  int there = u_is_function(component_choice)
                  ? !is_nothing(zxv_call1(component_choice, name))
                  : zxv_truth(has_view(name));
  return there ? component_get(name, provider) : zxv_callback(component_missing);
}

/* A command gives both places, first the one across. The method takes a record. */
static zx_value scroll_command(zx_value command, zx_value args) {
  if (u_is(command, "scrollTo") && zxv_is_number(u_at(args, 0))) {
    return zxv_list(
        zxv_record("x", u_at(args, 0), "y", u_at(args, 1), "animated", u_at(args, 2)));
  }
  if (u_is(command, "scrollToEnd") && zxv_equal(u_at(args, 0), zxv_boolean(0))) {
    return zxv_list(zxv_record("animated", zxv_boolean(0)));
  }
  return args;
}

static zx_value dispatch_command(zx_value ref, zx_value command, zx_value args) {
  zx_value target = mounted_handle(ref);
  if (!u_is_object(target) && u_is_object(ref)) {
    target = ref;
  }
  if (u_is_object(target)) {
    if (u_is_function(u_get(target, "dispatchCommand"))) {
      return zxv_method2(target, "dispatchCommand", command, args);
    }
    zx_value method = zxv_get(target, command);
    if (u_is_function(method)) {
      return zxv_method2(method, "apply", target, scroll_command(command, args));
    }
  }
  zxv_throw(zxv_error(
      zxv_concat(zxv_string("Unavailable native command: "), zxv_to_string(command))));
  return zxv_undefined();
}

static zx_value generated_command(zx_value name, zx_value args) {
  return dispatch_command(u_at(args, 0), name,
                          zxv_method1(args, "slice", zxv_number(1)));
}

static zx_value codegen_commands(zx_value options) {
  zx_value names = u_get(options, "supportedCommands"), api = zxv_object();
  for (size_t i = 0; i < u_length(names); i++) {
    zx_value name = u_at(names, i);
    zxv_set(api, name, zxv_bind(generated_command, name));
  }
  return api;
}

static zx_value measure_parent(zx_value tag, zx_value fail, zx_value done) {
  zx_value bounds = handle_bounds(tag);
  return u_is_object(bounds)
             ? zxv_call(done,
                        zxv_list(u_get(bounds, "offsetX"), u_get(bounds, "offsetY"),
                                 u_get(bounds, "width"), u_get(bounds, "height")))
             : zxv_call0(fail);
}

static zx_value view_within(zx_value tag, zx_value ancestor, zx_value done) {
  zx_value view = mounted_handle(tag), outer = mounted_handle(ancestor);
  if (!u_is_object(view) || !u_is_object(outer)) {
    return zxv_undefined();
  }
  int inside =
      !zxv_equal(view, outer) && zxv_truth(zxv_method1(outer, "contains", view));
  return zxv_call1(done, zxv_list(zxv_boolean(inside)));
}

/* The deepest view at a point, which counts from the parent of the first one. */
static zx_value view_at(zx_value tag, zx_value point, zx_value done) {
  zx_value view = mounted_handle(tag), bounds = handle_bounds(tag);
  if (!u_is_object(view) || !u_is_object(bounds)) {
    return zxv_undefined();
  }
  double x = u_at_number(point, 0) + u_num(bounds, "x") - u_num(bounds, "offsetX"),
         y = u_at_number(point, 1) + u_num(bounds, "y") - u_num(bounds, "offsetY");
  zx_value found = zxv_undefined(), next = zxv_list(view);
  while (u_length(next)) {
    zx_value here = zxv_method0(next, "pop"), box = handle_bounds(here);
    if (!u_is_object(box) || x < u_num(box, "x") || y < u_num(box, "y") ||
        x >= u_num(box, "x") + u_num(box, "width") ||
        y >= u_num(box, "y") + u_num(box, "height")) {
      continue;
    }
    found = here;
    next = zxv_array();
    zx_value children = u_get(here, "children");
    for (size_t i = 0; i < u_length(children); i++) {
      u_push(next, u_at(children, i));
    }
  }
  if (!u_is_object(found)) {
    return zxv_undefined();
  }
  bounds = handle_bounds(found);
  return zxv_call(done, zxv_list(u_get(found, "_nativeTag"), u_get(bounds, "x"),
                                 u_get(bounds, "y"), u_get(bounds, "width"),
                                 u_get(bounds, "height")));
}

static zx_value accessibility_code(zx_value tag, zx_value code);

static zx_value manager_nothing(void) {
  return zxv_undefined();
}

/* React Native 0.88 has nothing to tell here on Android. */
static zx_value manager_null(void) {
  return zxv_null();
}

static zx_value manager_empty(void) {
  return zxv_object();
}

static zx_value manager_list(void) {
  return zxv_array();
}

static zx_value manager_command(zx_value tag, zx_value command, zx_value args) {
  if (!zxv_is_number(tag)) {
    zxv_throw(zxv_error(zxv_string("dispatchViewManagerCommand: found null reactTag")));
  }
  return dispatch_command(tag, command, args);
}

static zx_value manager_api(void) {
  return zxv_record(
      "getConstants", zxv_callback(manager_null), "getConstantsForViewManager",
      zxv_callback(manager_empty), "getDefaultEventTypes", zxv_callback(manager_list),
      "configureNextLayoutAnimation", u_get(layout_api, "configureNext"),
      "measureLayoutRelativeToParent", zxv_callback(measure_parent),
      "viewIsDescendantOf", zxv_callback(view_within), "findSubviewIn",
      zxv_callback(view_at), "sendAccessibilityEvent", zxv_callback(accessibility_code),
      "setLayoutAnimationEnabledExperimental", zxv_callback(manager_nothing), "measure",
      zxv_callback(measure_view), "measureInWindow", zxv_callback(measure_window),
      "measureLayout", zxv_bind(measure_relative, zxv_undefined()),
      "getViewManagerConfig", zxv_callback(view_config), "hasViewManagerConfig",
      zxv_callback(has_view), "dispatchViewManagerCommand",
      optional_args(zxv_callback(manager_command)));
}

/* Only a native side calls these modules, and here nothing does. */
static zx_value register_callable(zx_value name, zx_value factory) {
  (void)name;
  (void)factory;
  return zxv_undefined();
}
