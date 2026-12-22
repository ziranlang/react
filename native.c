#include "../ui/components.h"
#include "styles.h"

/* Styles are flattened left to right. Numeric React Native line heights are
 * device-independent lengths, unlike unitless line heights in DOM styles. */
static void merge(zx_value target, zx_value style) {
  if (zxv_is_array(style)) {
    for (size_t i = 0; i < u_length(style); i++) {
      merge(target, u_at(style, i));
    }
  } else if (u_is_object(style)) {
    zx_value keys = zxv_keys(style);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      zxv_set(target, key, zxv_get(style, key));
    }
  }
}

static zx_value create(zx_value styles) {
  return styles;
}

static zx_value flatten(zx_value style) {
  if (!zxv_is_array(style)) {
    return u_is_object(style) ? style : zxv_undefined();
  }
  zx_value result = zxv_object();
  merge(result, style);
  return result;
}

static zx_value compose(zx_value first, zx_value second) {
  if (!zxv_truth(first)) {
    return second;
  }
  if (!zxv_truth(second)) {
    return first;
  }
  return zxv_list(first, second);
}

static double scale(void);

static zx_value stylesheet(void) {
  zx_value sheet = zxv_object();
  u_set(sheet, "create", zxv_callback(create));
  u_set(sheet, "flatten", zxv_callback(flatten));
  u_set(sheet, "compose", zxv_callback(compose));
  zx_value fill = zxv_object();
  u_set(fill, "position", zxv_string("absolute"));
  u_number(fill, "top", 0);
  u_number(fill, "bottom", 0);
  u_number(fill, "left", 0);
  u_number(fill, "right", 0);
  double density = scale();
  u_number(sheet, "hairlineWidth", fmax(1, floor(0.4 * density + 0.5)) / density);
  u_set(sheet, "absoluteFill", fill);
  u_set(sheet, "absoluteFillObject", fill);
  return sheet;
}

static void edges(zx_value style, const char *key, const char *a, const char *b) {
  zx_value value = u_get(style, key);
  if (u_is_undefined(value)) {
    return;
  }
  if (u_is_undefined(u_get(style, a))) {
    u_set(style, a, value);
  }
  if (u_is_undefined(u_get(style, b))) {
    u_set(style, b, value);
  }
  u_set(style, key, zxv_undefined());
}

static zx_value content(zx_value props) {
  zx_value children = u_get(props, "children");
  return zxv_is_array(children) ? children : u_children(children);
}

static zx_value back_callback;
static zx_value text_content(zx_value props);

static zx_value attributes(zx_value props, int box) {
  zx_value out = zxv_object();
  if (u_is_function(back_callback)) {
    u_set(out, "onKeyDown", back_callback);
  }
  zx_value id = u_read(props, "nativeID");
  if (u_is_undefined(id)) {
    id = u_read(props, "testID");
  }
  if (!u_is_undefined(id)) {
    u_set(out, "id", id);
  }
  if (!u_is_undefined(u_get(props, "className"))) {
    u_set(out, "className", u_get(props, "className"));
  }
  if (!u_is_undefined(u_get(props, "accessibilityLabel"))) {
    u_set(out, "aria-label", u_get(props, "accessibilityLabel"));
  }
  if (!u_is_undefined(u_get(props, "accessibilityRole"))) {
    u_set(out, "role", u_get(props, "accessibilityRole"));
  }
  zx_value input_style = u_read(props, "style");
  if (u_is_undefined(input_style) && u_is_undefined(u_get(props, "color"))) {
    if (box) {
      u_set(out, "style",
            zxv_string("display:flex;flex-direction:column;flex-shrink:0;"));
    }
    return out;
  }
  zx_value style = zxv_object();
  if (box) {
    u_set(style, "display", zxv_string("flex"));
    u_set(style, "flexDirection", zxv_string("column"));
    u_number(style, "flexShrink", 0);
  }
  merge(style, input_style);
  edges(style, "paddingHorizontal", "paddingLeft", "paddingRight");
  edges(style, "paddingVertical", "paddingTop", "paddingBottom");
  edges(style, "marginHorizontal", "marginLeft", "marginRight");
  edges(style, "marginVertical", "marginTop", "marginBottom");
  zx_value height = u_get(style, "lineHeight");
  if (zxv_is_number(height)) {
    u_set(style, "lineHeight", u_suffix(height, "px"));
  }
  if (!u_is_undefined(u_get(props, "color"))) {
    u_set(style, "backgroundColor", u_read(props, "color"));
  }
  if (u_length(zxv_keys(style))) {
    u_set(out, "style", style_text(style));
  }
  return out;
}

static zx_value view(zx_value props) {
  return u_element(zxv_string("div"), attributes(props, 1), content(props));
}

static zx_value press(zx_value fn, zx_value args) {
  zx_value source = u_at(args, 0), event = zxv_object();
  if (u_is_object(source)) {
    u_set(event, "pageX", u_get(source, "clientX"));
    u_set(event, "pageY", u_get(source, "clientY"));
  }
  u_number(event, "timestamp", zxv_now());
  return zxv_call1(fn, zxv_record("nativeEvent", event));
}

static void press_handlers(zx_value out, zx_value props) {
  int disabled = zxv_truth(u_read(props, "disabled"));
  if (disabled) {
    u_set(out, "disabled", zxv_boolean(1));
    return;
  }
  const char *from[] = {"onPress", "onPressIn", "onPressOut", "onPressOut"};
  const char *to[] = {"onClick", "onPointerDown", "onPointerUp", "onPointerCancel"};
  for (size_t i = 0; i < u_count(from); i++) {
    zx_value fn = u_get(props, from[i]);
    if (u_is_function(fn)) {
      u_set(out, to[i], zxv_bind(press, fn));
    }
  }
}

static zx_value text(zx_value props) {
  zx_value out = attributes(props, 0);
  press_handlers(out, props);
  return u_element(zxv_string("span"), out, text_content(props));
}

static zx_value pressable(zx_value props) {
  zx_value out = attributes(props, 0);
  press_handlers(out, props);
  zx_value title = u_get(props, "title");
  return u_element(zxv_string("button"), out,
                   u_is_undefined(title) ? content(props) : u_children(title));
}

static zx_value input_event(zx_value state, zx_value args) {
  zx_value props = u_get(state, "props"), value = u_at(args, 0);
  int toggle = u_is(u_get(state, "key"), "value");
  u_set(state, "last", value);
  zx_value change = u_get(props, "onChange");
  if (u_is_function(change)) {
    zx_value event = zxv_object();
    zxv_set(event, u_get(state, "key"), value);
    zxv_call1(change, zxv_record("nativeEvent", event));
  }
  zx_value set = toggle ? u_get(props, "onValueChange") : u_get(props, "onChangeText");
  return u_is_function(set) ? zxv_call1(set, value) : zxv_undefined();
}

static zx_value submit(zx_value state, zx_value args) {
  (void)args;
  zx_value event = zxv_record("text", u_get(state, "last"));
  return zxv_call1(u_get(u_get(state, "props"), "onSubmitEditing"),
                   zxv_record("nativeEvent", event));
}

static zx_value control(zx_value props, int toggle) {
  zx_value out = attributes(props, 0), value = u_read(props, "value");
  if (u_is_undefined(value)) {
    value = u_read(props, "defaultValue");
  }
  if (!u_is_undefined(value)) {
    u_set(out, toggle ? "checked" : "value", value);
  }
  if (zxv_truth(u_read(props, "disabled")) ||
      zxv_equal(u_read(props, "editable"), zxv_boolean(0))) {
    u_set(out, "disabled", zxv_boolean(1));
  }
  if (!toggle) {
    u_set(out, "placeholder", u_get(props, "placeholder"));
  }
  if (toggle) {
    u_set(out, "type", zxv_string("checkbox"));
  } else if (zxv_truth(u_read(props, "secureTextEntry"))) {
    u_set(out, "type", zxv_string("password"));
  }
  zx_value state = zxv_record("props", props, "key",
                              zxv_string(toggle ? "value" : "text"), "last", value);
  u_set(out, "onInput", zxv_bind(input_event, state));
  if (u_is_function(u_get(props, "onSubmitEditing"))) {
    u_set(out, "onSubmit", zxv_bind(submit, state));
  }
  int multiline = !toggle && zxv_truth(u_read(props, "multiline")) &&
                  !zxv_truth(u_read(props, "secureTextEntry"));
  return u_element(zxv_string(multiline ? "textarea" : "input"), out, zxv_array());
}

static zx_value text_input(zx_value props) {
  return control(props, 0);
}

static zx_value toggle_input(zx_value props) {
  return control(props, 1);
}

#include "native_assets.h"

static zx_value image(zx_value props) {
  zx_value out = attributes(props, 0), source = u_read(props, "source");
  if (zxv_is_number(source)) {
    source = get_asset(source);
    if (!u_is_object(source)) {
      zxv_throw(zxv_error(zxv_string("Unregistered image asset")));
    }
  }
  zx_value uri = u_is_object(source) ? u_get(source, "uri") : zxv_undefined();
  u_set(out, "src", u_is_undefined(uri) ? source : uri);
  return u_element(zxv_string("img"), out, zxv_array());
}

static zx_value image_background(zx_value props) {
  zx_value style = zxv_record("position", zxv_string("absolute"), "top", zxv_number(0),
                              "left", zxv_number(0), "width", zxv_string("100%"),
                              "height", zxv_string("100%"));
  merge(style, u_read(props, "imageStyle"));
  zx_value backdrop =
      image(zxv_record("source", u_get(props, "source"), "style", style));
  zx_value children = content(props), layers = zxv_list(backdrop);
  for (size_t i = 0; i < u_length(children); i++) {
    u_push(layers, u_at(children, i));
  }
  zx_value outer = zxv_record("position", zxv_string("relative"));
  merge(outer, u_read(props, "style"));
  zx_value wrapper = zxv_object();
  merge(wrapper, props);
  u_set(wrapper, "style", outer);
  return u_element(zxv_string("div"), attributes(wrapper, 1), layers);
}

/* React Native scrolls report the viewport and content sizes inside
 * nativeEvent; the host hands over the raw currentTarget measurements. */
static zx_value scroll_reported(zx_value handler, zx_value node) {
  double x = u_value_number(zxv_get(node, zxv_string("scrollLeft")));
  double y = u_value_number(zxv_get(node, zxv_string("scrollTop")));
  double width = u_value_number(zxv_get(node, zxv_string("scrollWidth")));
  double height = u_value_number(zxv_get(node, zxv_string("scrollHeight")));
  double inner_width = u_value_number(zxv_get(node, zxv_string("clientWidth")));
  double inner_height = u_value_number(zxv_get(node, zxv_string("clientHeight")));
  zx_value native = zxv_record(
      "contentOffset", zxv_record("x", zxv_number(x), "y", zxv_number(y)),
      "contentSize",
      zxv_record("width", zxv_number(width), "height", zxv_number(height)),
      "layoutMeasurement",
      zxv_record("width", zxv_number(inner_width), "height", zxv_number(inner_height)));
  return zxv_call1(handler, zxv_record("nativeEvent", native));
}

static zx_value view_scrolled(zx_value handler, zx_value args) {
  return scroll_reported(handler, u_get(u_at(args, 0), "currentTarget"));
}

static zx_value scroll_element(zx_value props, zx_value children, zx_value extra) {
  int horizontal = zxv_truth(u_read(props, "horizontal"));
  zx_value out = attributes(props, 0), style = u_get(out, "style");
  if (u_is_undefined(style)) {
    style = zxv_string("");
  }
  u_set(out, "style",
        u_suffix(style, horizontal ? "overflow-x:auto;overflow-y:hidden;"
                                   : "overflow-y:auto;overflow-x:hidden;"));
  if (u_is_object(extra)) {
    zx_value names = zxv_keys(extra);
    for (size_t i = 0; i < u_length(names); i++) {
      zx_value name = u_at(names, i);
      zxv_set(out, name, zxv_get(extra, name));
    }
  }
  zx_value inner = zxv_object();
  if (horizontal) {
    u_set(inner, "flexDirection", zxv_string("row"));
  }
  merge(inner, u_read(props, "contentContainerStyle"));
  zx_value container = view(zxv_record("style", inner, "children", children));
  return u_element(zxv_string("div"), out, u_children(container));
}

static zx_value scroll(zx_value props, zx_value children) {
  return scroll_element(props, children, zxv_undefined());
}

static zx_value scroll_view(zx_value props) {
  zx_value forward = u_get(props, "onScroll"), extra = zxv_undefined();
  if (u_is_function(forward)) {
    extra = zxv_record("onScroll", zxv_bind(view_scrolled, forward));
  }
  return scroll_element(props, content(props), extra);
}

/* Hook entry point from react.c, resolved once at module init. FlatList
 * calls it only during its own component render. */
static zx_value state_hook;

static zx_value spacer_view(int horizontal, double size) {
  zx_value style = zxv_object();
  const char *axis = "height";
  if (horizontal) {
    axis = "width";
  }
  u_set(style, axis, zxv_number(size));
  return view(zxv_record("style", style));
}

/* Windowed FlatList rows need one uniform size. `getItemLayout` reports it;
 * lists without it keep rendering every row as before. */
static double list_row_size(zx_value props, zx_value items, double count) {
  zx_value layout = u_get(props, "getItemLayout");
  if (!u_is_function(layout) || count < 1) {
    return 0;
  }
  zx_value cell = zxv_call2(layout, items, zxv_number(0));
  double row = u_is_object(cell) ? u_value_number(u_get(cell, "length")) : 0;
  return u_is_finite(row) && row > 0 ? row : 0;
}

static double list_initial_window(zx_value props, double count) {
  double initial = u_value_number(u_get(props, "initialNumToRender"));
  if (!u_is_finite(initial) || initial < 1) {
    initial = 10;
  }
  return initial > count ? (count < 1 ? 1 : count) : initial;
}

/* One viewport of rows on each side of the visible range keeps the render
 * ahead of the scroll without pinning the whole list in memory. */
static int list_window(zx_value binding, zx_value node, double *start, double *span) {
  double row = u_num(binding, "row");
  if (!(row > 0) || !u_is_object(node)) {
    return 0;
  }
  int horizontal = zxv_truth(u_get(binding, "horizontal"));
  const char *offset_key = "scrollTop", *viewport_key = "clientHeight";
  if (horizontal) {
    offset_key = "scrollLeft";
    viewport_key = "clientWidth";
  }
  double offset = u_value_number(zxv_get(node, zxv_string(offset_key)));
  double viewport = u_value_number(zxv_get(node, zxv_string(viewport_key)));
  if (!u_is_finite(offset) || offset < 0) {
    offset = 0;
  }
  if (!u_is_finite(viewport) || viewport < 0) {
    viewport = 0;
  }
  double overscan = ceil(viewport / row);
  double first = floor(offset / row) - overscan;
  double last = ceil((offset + viewport) / row) + overscan;
  if (last < first + 1) {
    last = first + 1;
  }
  if (first < 0) {
    first = 0;
  }
  *start = first;
  *span = last - first;
  return 1;
}

/* Redundant windows compare equal, so the state setter leaves the frame
 * clean and repeated scroll or layout calls settle after one render. */
#include "native_lists.h"

static void list_align(zx_value binding, zx_value node) {
  list_visible(binding, node);
  double start = 0, span = 0;
  if (!list_window(binding, node, &start, &span)) {
    return;
  }
  zx_value current = u_get(binding, "window");
  if (u_is_object(current) && u_value_number(u_get(current, "start")) == start &&
      u_value_number(u_get(current, "span")) == span) {
    return;
  }
  zx_value state = zxv_object();
  u_number(state, "start", start);
  u_number(state, "span", span);
  zxv_call1(u_get(binding, "dispatch"), state);
}

/* The host reports the scrollport's first layout and later resizes, so the
 * initial window grows from initialNumToRender to cover the viewport. */
static zx_value list_layout(zx_value binding, zx_value args) {
  list_align(binding, u_get(u_at(args, 0), "currentTarget"));
  return zxv_undefined();
}

static zx_value list_scrolled(zx_value binding, zx_value args) {
  zx_value node = u_get(u_at(args, 0), "currentTarget");
  list_align(binding, node);
  zx_value forward = u_get(binding, "onScroll");
  if (!u_is_function(forward)) {
    return zxv_undefined();
  }
  return scroll_reported(forward, node);
}

/* Fixed layouts keep one cell per index so the spacer sums stay exact.
 * Without virtualization a null row leaves no cell, as before. */
static void list_row(zx_value rows, zx_value render, zx_value extractor, zx_value items,
                     zx_value getter, size_t index, double row_size, int horizontal) {
  zx_value position = zxv_number(index);
  zx_value item =
      u_is_function(getter) ? zxv_call2(getter, items, position) : u_at(items, index);
  zx_value id =
      u_is_function(extractor) ? zxv_call2(extractor, item, position) : zxv_undefined();
  if (u_is_undefined(id) && u_is_object(item)) {
    id = u_get(item, "key");
  }
  if (u_is_undefined(id) && u_is_object(item)) {
    id = u_get(item, "id");
  }
  zx_value rendered = zxv_call1(render, zxv_record("item", item, "index", position));
  zx_value wrapper;
  if (u_is_null(rendered)) {
    if (!(row_size > 0)) {
      return;
    }
    wrapper = spacer_view(horizontal, row_size);
  } else {
    wrapper = view(zxv_record("children", rendered));
  }
  zx_value key = zxv_to_string(u_is_undefined(id) ? position : id);
  u_set(wrapper, "key", key);
  u_set(u_get(wrapper, "props"), "key", key);
  u_push(rows, wrapper);
}

static zx_value render_list(zx_value props, zx_value items, zx_value getter,
                            double count) {
  double row = list_row_size(props, items, count);
  int horizontal = zxv_truth(u_read(props, "horizontal"));
  zx_value render = u_get(props, "renderItem"),
           extractor = u_get(props, "keyExtractor");

  /* The hooks run on every render in this order, before any branch. */
  zx_value hooks =
      zxv_call1(state_hook, zxv_record("start", zxv_number(0), "span",
                                       zxv_number(list_initial_window(props, count))));
  zx_value window = u_at(hooks, 0), dispatch = u_at(hooks, 1);
  zx_value binding = zxv_record("dispatch", dispatch, "horizontal",
                                zxv_boolean(horizontal), "row", zxv_number(row),
                                "onScroll", u_get(props, "onScroll"), "window", window);

  zx_value state = list_bind(binding, props, items, getter, count);
  zx_value rows = zxv_array();
  if (count < 1) {
    if (u_is_function(u_get(props, "ListEmptyComponent"))) {
      u_push(rows, u_read(props, "ListEmptyComponent"));
    }
  } else if (row > 0) {
    double start = u_value_number(u_get(window, "start"));
    double span = u_value_number(u_get(window, "span"));
    if (!u_is_finite(start) || start < 0) {
      start = 0;
    }
    if (!u_is_finite(span) || span < 1) {
      span = list_initial_window(props, count);
    }
    if (start > count - 1) {
      start = count - 1;
    }
    if (span > count - start) {
      span = count - start;
    }
    if (start > 0) {
      u_push(rows, spacer_view(horizontal, start * row));
    }
    for (double index = start; index < start + span; index++) {
      list_row(rows, render, extractor, items, getter, (size_t)index, row, horizontal);
    }
    if (start + span < count) {
      u_push(rows, spacer_view(horizontal, (count - start - span) * row));
    }
  } else {
    for (size_t i = 0; i < count; i++) {
      list_row(rows, render, extractor, items, getter, i, 0, horizontal);
    }
  }

  zx_value extra = zxv_record("onScroll", zxv_bind(list_scrolled, binding));
  u_set(extra, "id", u_get(state, "id"));
  if (row > 0 || u_is_function(u_get(props, "onEndReached")) ||
      zxv_truth(u_get(props, "ref"))) {
    u_set(extra, "onScrollLayout", zxv_bind(list_layout, binding));
  }
  return scroll_element(props, rows, extra);
}

static zx_value flat_list(zx_value props) {
  zx_value items = u_read(props, "data");
  return render_list(props, items, zxv_undefined(), (double)u_length(items));
}

/* VirtualizedList accepts opaque data. Never expand the backing store to
 * compute a window or access rows outside that window for a fixed layout. */
static zx_value virtualized_list(zx_value props) {
  zx_value items = u_get(props, "data"), getter = u_get(props, "getItem");
  zx_value length = zxv_call1(u_get(props, "getItemCount"), items);
  double count = u_value_number(length);
  if (!u_is_function(getter) || !zxv_is_number(length) || !u_is_finite(count) ||
      count < 0 || floor(count) != count || count > 2147483647) {
    zxv_throw(zxv_error(zxv_string("Invalid VirtualizedList item accessor or count")));
    return zxv_undefined();
  }
  return render_list(props, items, getter, count);
}

#include "native_easing.h"
#include "native_events.h"
#include "native_platform.h"
#include "native_system.h"
#include "native_colors.h"
#include "native_logbox.h"
#include "native_registry.h"
#include "native_info.h"
#include "native_sections.h"
#include "native_gestures.h"
#include "native_touch.h"
#include "native_animated.h"
#include "native_motion.h"
#include "native_managers.h"
#include "native_surfaces.h"
#include "native_status.h"
#include "native_interactions.h"
#include "native_virtual.h"
#include "native_drawer.h"
static void event_module(const char *name, zx_value api);
static zx_value constants(zx_value values);
#include "native_binary.h"
#include "native_network.h"
#include "native_layout.h"
#include "native_apple.h"
#include "native_android.h"

zx_value react_android_sync(zx_value op, zx_value args) {
  return host_sync(op, args);
}

static void zx_module_init(void) {
  make_root = zxv_import("./react.c", "react_native_root");
  wrap_component = zxv_import("./react.c", "react_component");
  state_hook = zxv_import("./react.c", "react_state");
  zx_value make_context = zxv_import("./react.c", "react_context");
  root_context = zxv_call1(make_context, zxv_number(0));
  zxv_export(
      "RootTagContext", root_context);
  zxv_export("ReactNativeVersion", rn_version());
  zxv_export("UTFSequence", utf_sequences());
  zxv_export("VirtualViewMode",
             zxv_record("Visible", zxv_number(0), "Prerender", zxv_number(1), "Hidden",
                        zxv_number(2)));
  zxv_export("SectionList", zxv_callback(section_list));
  zxv_export("VirtualizedSectionList", zxv_callback(virtual_sections));
  zxv_export("AppRegistry", app_registry());
  zxv_export("renderApplication", zxv_callback(app_view));
  gesture_ref = zxv_import("./react.c", "react_ref");
  anim_ref = gesture_ref;
  list_ref_hook = gesture_ref;
  zxv_export("Animated", motion_api());
  zxv_export("LayoutAnimation", layout_animation());
  zxv_export("useAnimatedValue", zxv_bind(anim_hook, zxv_callback(anim_value)));
  zxv_export("useAnimatedValueXY", zxv_bind(anim_hook, zxv_callback(anim_xy)));
  zxv_export("useAnimatedColor", zxv_bind(anim_hook, zxv_callback(anim_color)));
  next_pan = zxv_number(0);
  gesture_view = zxv_call1(wrap_component, zxv_callback(responder_view));
  zxv_export("PanResponder", zxv_record("create", zxv_callback(pan_create)));
  zxv_export(
      "usePressability", zxv_callback(use_pressability));
  managers = zxv_object();
  mounted_views = zxv_object();
  callable_modules = zxv_object();
  last_handle = zxv_number(0);
  manager_layout = zxv_import("./react.c", "react_layout");
  zxv_export("findNodeHandle", zxv_callback(node_handle));
  zxv_export("requireNativeComponent", zxv_callback(require_component));
  zxv_export("codegenNativeComponent", zxv_callback(codegen_view));
  zxv_export("codegenNativeCommands", zxv_callback(codegen_commands));
  zxv_export("NativeComponentRegistry",
             zxv_record("get", zxv_callback(component_get),
                        "unstable_hasStaticViewConfig", zxv_callback(has_view)));
  zxv_export("UIManager", manager_api());
  zxv_export("registerCallableModule", zxv_callback(register_callable));
  zxv_export("callRegisteredModule", zxv_callback(call_registered));
  plain_view = register_view("RCTView", zxv_callback(native_view));
  plain_text = register_view("RCTText", zxv_callback(text));
#include "native_virtual_exports.h"
  zxv_export("View", plain_view);
  zxv_export("Text", plain_text);
  zxv_export("TouchableOpacity", zxv_call1(wrap_component, zxv_callback(touch_opacity)));
  zxv_export("TouchableHighlight",
             zxv_call1(wrap_component, zxv_callback(touch_highlight)));
  captured_button = zxv_call1(wrap_component, zxv_callback(pressable_capture));
  captured_child = zxv_call1(wrap_component, zxv_callback(child_capture));
  zxv_export("TouchableWithoutFeedback", zxv_callback(touch_child));
  zxv_export("Pressable", zxv_callback(touch_button));
  zxv_export("Button", zxv_callback(touch_button));
  zxv_export("TextInput", register_view("AndroidTextInput", zxv_callback(text_input)));
  zxv_export("Switch", register_view("AndroidSwitch", zxv_callback(toggle_input)));
  zxv_export("AssetRegistry", asset_registry());
  zxv_export(
      "Image", image_static());
  scroll_delta = zxv_import("ziran/scroll/client.c", "scroll_by");
  refreshing_scroll = zxv_call1(wrap_component, zxv_callback(refresh_view));
  zxv_export("RefreshControl", zxv_callback(refresh_control));
  zxv_export(
      "TouchableNativeFeedback", touch_native());
  list_scroll_by = scroll_delta;
  list_imperative = zxv_import("./react.c", "react_imperative");
  zxv_export("ScrollView", register_view("RCTScrollView", zxv_callback(scroll_entry)));
  zxv_export("FlatList", zxv_callback(flat_list));
  zxv_export("VirtualizedList", zxv_callback(virtualized_list));
  zxv_export("ImageBackground", zxv_callback(image_background));
  zxv_export("Easing", easing());
  zx_value events = device_events();
  zxv_export("EventEmitter", zxv_callback(new_emitter));
  zxv_export("NativeEventEmitter", zxv_bind(new_native_emitter, events));
  zxv_export("DeviceEventEmitter", events);
  zxv_export("NativeAppEventEmitter", events);
  zxv_export("StyleSheet", stylesheet());
  zx_value platform_api = platform();
  android_host = zxv_boolean(u_is(u_get(platform_api, "OS"), "android"));
  system_effect = zxv_import("./react.c", "react_effect");
  zxv_export("Platform", platform_api);
  zxv_export("LogBox", log_box());
  apple_events = events;
  zxv_export("Settings", preference_api());
  zxv_export(
      "ActionSheetIOS", sheet_api());
  zxv_export("PushNotificationIOS", notification_api());
  zxv_export("InputAccessoryView", zxv_callback(input_accessory));
  zxv_export("DynamicColorIOS", zxv_callback(dynamic_color));
  developer_items = zxv_object();
  zxv_export("DevSettings",
             zxv_record("reload", zxv_callback(developer_reload), "addMenuItem",
                        zxv_callback(developer_item)));
  zxv_export("DevMenu", zxv_record("show", zxv_callback(developer_menu)));
  zxv_export(
      "StatusBar", status_bar());
  zxv_export("Systrace", systrace());
  back_listeners = zxv_array();
  if (zxv_truth(android_host)) {
    back_callback = zxv_callback(back_key);
  }
  zxv_export("BackHandler",
             zxv_record("addEventListener", zxv_callback(add_back), "exitApp",
                        host_method("exitApp")));
  drawer_imperative = zxv_import("./react.c", "react_imperative");
  zxv_export("DrawerLayoutAndroid",
             zxv_call1(wrap_component, zxv_callback(drawer_view)));
  zxv_export("Modal", zxv_call1(wrap_component, zxv_callback(modal)));
  zxv_export("SafeAreaView", register_view("RCTSafeAreaView", zxv_callback(safe_area)));
  zxv_export("KeyboardAvoidingView",
             zxv_call1(wrap_component, zxv_callback(avoiding_view)));
  zx_value indicator = zxv_call1(wrap_component, zxv_callback(progress_indicator));
  zxv_export("ActivityIndicator", register_view("RCTActivityIndicatorView", indicator));
  zxv_export("ProgressBarAndroid", register_view("AndroidProgressBar", indicator));
  zxv_export("Networking", networking(events));
#include "native_system_exports.h"
  if (zxv_truth(android_host)) {
    install_android(events, linking, toast, clipboard, appearance);
  }
  zxv_export(
      "processColor", zxv_callback(process_color));
  zxv_export("PlatformColor", zxv_bind(platform_color, zxv_undefined()));
  zxv_export("Dimensions",
             zxv_record("get", zxv_callback(dimensions), "addEventListener",
                        zxv_callback(subscribe_dimensions)));
  zxv_export("useWindowDimensions", zxv_callback(window_size));
  zxv_export(
      "PixelRatio", pixel_ratio());
  zx_value device = zxv_record("getConstants", zxv_callback(device_constants));
  u_set(native_modules, "DeviceInfo", device);
  zxv_export("DeviceInfo", device);
  zxv_export("NativeModules", native_modules);
  zxv_export("TurboModuleRegistry", registry());
}
