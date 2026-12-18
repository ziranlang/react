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
  return u_element(zxv_string("span"), out, content(props));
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
  zxv_type_source(
      "export interface PushNotificationIOS "
      "{getAlert():string|object|undefined;getMessage():string|object|undefined;"
      "getData():Record<string,unknown>|undefined;getSound():string|undefined;"
      "getBadgeCount():number|undefined;getCategory():string|undefined;getThreadID():"
      "string|undefined;getContentAvailable():number|undefined;finish(result:string):"
      "void;}",
      "export type "
      "PushNotificationEventName='notification'|'localNotification'|'register'|'"
      "registrationError'",
      "export interface PushNotificationPermissions "
      "{alert:boolean;badge:boolean;sound:boolean;}",
      "export interface PushNotificationIOSStatic "
      "{new(payload:object):PushNotificationIOS;FetchResult:{NewData:string;NoData:"
      "string;ResultFailed:string};addEventListener(type:PushNotificationEventName,"
      "handler:(value:any)=>void):void;removeEventListener(type:"
      "PushNotificationEventName):void;presentLocalNotification(details:object):void;"
      "scheduleLocalNotification(details:object):void;cancelAllLocalNotifications():"
      "void;removeAllDeliveredNotifications():void;getDeliveredNotifications(callback:("
      "items:object[])=>void):void;removeDeliveredNotifications(ids:string[]):void;"
      "setApplicationIconBadgeNumber(number:number):void;getApplicationIconBadgeNumber("
      "callback:(count:number)=>void):void;cancelLocalNotifications(userInfo:object):"
      "void;getScheduledLocalNotifications(callback:(items:object[])=>void):void;"
      "requestPermissions(permissions?:Partial<PushNotificationPermissions>):Promise<"
      "PushNotificationPermissions>;abandonPermissions():void;checkPermissions("
      "callback:(permissions:PushNotificationPermissions)=>void):void;"
      "getInitialNotification():Promise<PushNotificationIOS|null>;"
      "getAuthorizationStatus(callback:(status:number)=>void):void;}",
      "export interface ActionSheetIOSOptions "
      "{options:string[];cancelButtonIndex?:number;destructiveButtonIndex?:number|"
      "number[];title?:string;message?:string;anchor?:number;tintColor?:string;"
      "cancelButtonTintColor?:string;disabledButtonTintColor?:string;"
      "disabledButtonIndices?:number[];userInterfaceStyle?:'light'|'dark';}",
      "export interface DynamicColorIOSTuple "
      "{light:string;dark:string;highContrastLight?:string;highContrastDark?:string;}",
      "export type AppStateStatus = 'active' | 'background' | 'inactive' | 'unknown' | "
      "'extension';",
      "export type StatusBarStyle = 'default' | 'dark-content' | 'light-content';",
      "export interface StatusBarProps { hidden?:boolean; barStyle?:StatusBarStyle; "
      "animated?: boolean; }",
      "export interface ModalProps extends ViewProps { visible?: boolean; "
      "transparent?: boolean; onShow?:()=>void; onRequestClose?:()=>void; }",
      "export interface KeyboardAvoidingViewProps extends ViewProps { "
      "enabled?:boolean; behavior?:'height'|'position'|'padding'; "
      "keyboardVerticalOffset?:number; contentContainerStyle?:StyleProp<ViewStyle>; }",
      "export interface ActivityIndicatorProps extends ViewProps { animating?:boolean; "
      "size?:'small'|'large'|number; color?:string; }",
      "export interface ProgressBarAndroidProps extends ViewProps { "
      "animating?:boolean; color?:string; indeterminate?:boolean; progress?:number; "
      "styleAttr?:'Normal'|'Small'|'Large'|'Inverse'|'SmallInverse'|'LargeInverse'|'"
      "Horizontal'; }",
      "export type PermissionStatus = 'granted' | 'denied' | 'never_ask_again';",
      "export type Permission = string;",
      "export interface Rationale { title: string; message: string; buttonPositive: "
      "string; buttonNegative?: string; buttonNeutral?: string; }",
      "export interface AlertButton { text?: string; onPress?: () => void; style?: "
      "'default' | 'cancel' | 'destructive'; isPreferred?: boolean; }",
      "export interface AlertOptions { cancelable?: boolean; onDismiss?: () => void; }",
      "export type ColorSchemeName = 'dark' | 'light' | null;",
      "export interface KeyboardMetrics { screenX: number; screenY: number; width: "
      "number; height: number; }",
      "export interface KeyboardEvent { endCoordinates: KeyboardMetrics; duration: "
      "number; easing: string; }",
      "export interface NativeEventSubscription { remove: () => void; }",

      "import type { Element, Resource } from \"ziran\";",
      "export interface Section<T> { key?: string; title?: string; data: readonly T[]; "
      "keyExtractor?: (item: T, index: number) => string; renderItem?: (info: { item: "
      "T; index: number; section: Section<T> }) => Element | null; }",
      "export interface SectionListProps<T> extends ScrollViewProps { sections: "
      "readonly Section<T>[]; renderSectionHeader?: (info: { section: Section<T> }) => "
      "Element | null; renderSectionFooter?: (info: { section: Section<T> }) => "
      "Element | null; renderItem?: (info: {item: T; index: number; section: "
      "Section<T>}) => Element | null; keyExtractor?: (item: T, index: number) => "
      "string; getItemLayout?: (sections: readonly Section<T>[], index: number) => "
      "ItemLayout; initialNumToRender?: number; ListEmptyComponent?: () => Element; }",
      "export type StyleProp<T> =\n"
      "  | T\n"
      "  | readonly (\n"
      "      T | false | null | undefined | readonly (T | false | null | undefined)[]\n"
      "    )[]\n"
      "  | null\n"
      "  | undefined\n"
      "  | false;",
      "export interface BlobData "
      "{blobId:string;offset:number;size:number;type?:string}",
      "export interface NetworkPart {headers: "
      "[string,string][];string?:string;uri?:string;blob?:BlobData;base64?:string}",
      "export interface AnimatedConfig { useNativeDriver?: boolean; }",
      "export interface AnimatedInterpolation { __getValue(): number; "
      "interpolate(config: InterpolationConfig): AnimatedInterpolation; }",
      "export interface InterpolationConfig { inputRange: readonly number[]; "
      "outputRange: readonly number[]; easing?: EasingFunction; extrapolate?: 'clamp' "
      "| 'extend' | 'identity'; extrapolateLeft?: 'clamp' | 'extend' | 'identity'; "
      "extrapolateRight?: 'clamp' | 'extend' | 'identity'; }",
      "export interface AnimatedChannel<T,L> { __getValue(): T; setValue(value: T): "
      "void; setOffset(value: T): void; flattenOffset(): void; extractOffset(): void; "
      "stopAnimation(callback?: (value:T)=>void): void; resetAnimation(callback?: "
      "(value:T)=>void): void; addListener(listener:(event:L)=>void): string; "
      "removeListener(id:string): void; removeAllListeners(): void; hasListeners(): "
      "boolean; }",
      "export interface AnimatedValue extends AnimatedChannel<number,{value:number}> { "
      "interpolate(config: InterpolationConfig): AnimatedInterpolation; }",
      "export interface AnimatedPoint { x: number; y: number; }",
      "export interface AnimatedValueXY extends "
      "AnimatedChannel<AnimatedPoint,AnimatedPoint> { x: AnimatedValue; y: "
      "AnimatedValue; getLayout(): {left:AnimatedValue;top:AnimatedValue}; "
      "getTranslateTransform(): "
      "{translateX?:AnimatedValue;translateY?:AnimatedValue}[]; }",
      "export interface AnimatedColor extends AnimatedChannel<string,{value:string}> { "
      "r:AnimatedValue; g:AnimatedValue; b:AnimatedValue; a:AnimatedValue; }",
      "export interface AnimatedComposite { start(callback?: (result: { finished: "
      "boolean }) => void): void; stop(): void; reset(): void; }",
      "export interface AnimationConfig extends AnimatedConfig { toValue: number | "
      "AnimatedPoint | string | AnimatedValue; delay?:number; duration?:number; "
      "easing?:EasingFunction; stiffness?:number; damping?:number; mass?:number; "
      "velocity?:number; overshootClamping?:boolean; "
      "restDisplacementThreshold?:number; restSpeedThreshold?:number; }",
      "export interface AnimatedStatic { "
      "sequence(items:AnimatedComposite[]):AnimatedComposite;parallel(items:"
      "AnimatedComposite[],options?:{stopTogether?:boolean}):AnimatedComposite;loop("
      "item:AnimatedComposite,options?:{iterations?:number;resetBeforeIteration?:"
      "boolean}):AnimatedComposite;delay(ms:number):AnimatedComposite;stagger(ms:"
      "number,items:AnimatedComposite[]):AnimatedComposite;decay(value:AnimatedValue,"
      "config:AnimatedConfig & "
      "{velocity:number;deceleration?:number}):AnimatedComposite;event(mapping:unknown["
      "],config?:AnimatedConfig & "
      "{listener?:(...args:any[])=>void}):(...args:any[])=>void; Value:new "
      "(initial:number,config?:AnimatedConfig)=>AnimatedValue; ValueXY:new "
      "(initial?:AnimatedPoint,config?:AnimatedConfig)=>AnimatedValueXY; Color:new "
      "(initial?:string,config?:AnimatedConfig)=>AnimatedColor; "
      "View:(props:ViewProps)=>Element; Text:(props:PressableProps)=>Element; "
      "Image:(props:ImageProps)=>Element; ScrollView:(props:ScrollViewProps)=>Element; "
      "createAnimatedComponent<T>(component:(props:T)=>Element):(props:T)=>Element; "
      "timing(value:AnimatedValue | AnimatedValueXY | "
      "AnimatedColor,config:AnimationConfig): AnimatedComposite; "
      "spring(value:AnimatedValue | AnimatedValueXY | "
      "AnimatedColor,config:AnimationConfig): AnimatedComposite; }",
      "export interface ViewStyle {\n"
      "  [name: string]: string | number | AnimatedInterpolation | AnimatedColor | "
      "readonly Record<string, AnimatedInterpolation | string | number | undefined>[] "
      "| undefined;\n"
      "}",
      "export type TextStyle = ViewStyle;\n"
      "export type ImageStyle = ViewStyle;",
      "export interface PanResponderGestureState { stateID:number; moveX:number; "
      "moveY:number; x0:number; y0:number; dx:number; dy:number; vx:number; vy:number; "
      "numberActiveTouches:number; }",
      "export interface GestureResponderHandlers { onStartShouldSetResponderCapture?: "
      "(event: GestureResponderEvent) => boolean; onStartShouldSetResponder?: (event: "
      "GestureResponderEvent) => boolean; onMoveShouldSetResponderCapture?: (event: "
      "GestureResponderEvent) => boolean; onMoveShouldSetResponder?: (event: "
      "GestureResponderEvent) => boolean; onResponderStart?: (event: "
      "GestureResponderEvent) => void; onResponderMove?: (event: "
      "GestureResponderEvent) => void; onResponderGrant?: (event: "
      "GestureResponderEvent) => void; onResponderEnd?: (event: GestureResponderEvent) "
      "=> void; onResponderRelease?: (event: GestureResponderEvent) => void; "
      "onResponderReject?: (event: GestureResponderEvent) => void; "
      "onResponderTerminate?: (event: GestureResponderEvent) => void; "
      "onResponderTerminationRequest?: (event: GestureResponderEvent) => boolean; "
      "onShouldBlockNativeResponder?: (event: GestureResponderEvent) => boolean; }",
      "export interface PanResponderCallbacks { onStartShouldSetPanResponderCapture?: "
      "(event: GestureResponderEvent, gesture: PanResponderGestureState) => boolean; "
      "onStartShouldSetPanResponder?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => boolean; onMoveShouldSetPanResponderCapture?: "
      "(event: GestureResponderEvent, gesture: PanResponderGestureState) => boolean; "
      "onMoveShouldSetPanResponder?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => boolean; onPanResponderStart?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => void; "
      "onPanResponderMove?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => void; onPanResponderGrant?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => void; "
      "onPanResponderEnd?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => void; onPanResponderRelease?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => void; "
      "onPanResponderReject?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => void; onPanResponderTerminate?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => void; "
      "onPanResponderTerminationRequest?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => boolean; onShouldBlockNativeResponder?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => boolean; }",
      "export interface PressabilityConfig extends PressableProps { onLongPress?: "
      "(event: GestureResponderEvent) => void; onPressMove?: (event: "
      "GestureResponderEvent) => void; delayLongPress?: number; cancelable?: boolean; "
      "}",
      "export type MeasureOnSuccessCallback = "
      "(x:number,y:number,width:number,height:number,pageX:number,pageY:number)=>void;",
      "export type MeasureInWindowOnSuccessCallback = "
      "(x:number,y:number,width:number,height:number)=>void;",
      "export interface NativeMethods { focus():void; blur():void; "
      "measure(callback:MeasureOnSuccessCallback):void; "
      "measureInWindow(callback:MeasureInWindowOnSuccessCallback):void; }",
      "export type HostComponent<P> = (props:P)=>Element;",
      "export interface ViewManagerConfig {uiViewClassName:string; Commands: "
      "Record<string,number|string>; validAttributes?: Record<string,unknown>;}",
      "export interface UIManagerStatic { "
      "measure(tag:number,callback:MeasureOnSuccessCallback):void; "
      "measureInWindow(tag:number,callback:MeasureInWindowOnSuccessCallback):void; "
      "measureLayout(tag:number,relativeTo:number,onFail:()=>void,onSuccess:"
      "MeasureInWindowOnSuccessCallback):void; "
      "getViewManagerConfig(name:string):ViewManagerConfig|null; "
      "hasViewManagerConfig(name:string):boolean; "
      "dispatchViewManagerCommand(target:unknown,command:string|number,args:readonly "
      "unknown[]):void; }",
      "export interface ViewProps extends GestureResponderHandlers {\n"
      "  key?: string | number;\n"
      "  children?: unknown;\n"
      "  style?: StyleProp<ViewStyle>;\n"
      "  ref?: { current: NativeMethods | null } | ((instance: NativeMethods | null) "
      "=> void);\n"
      "  nativeID?: string;\n"
      "  testID?: string;\n"
      "  accessibilityLabel?: string;\n"
      "  accessibilityRole?: string;\n"
      "  className?: string;\n"
      "}",
      "export interface NativeTouchEvent "
      "{pageX:number;pageY:number;identifier:number;timestamp:number}",
      "export interface GestureResponderEvent {\n"
      "  nativeEvent: NativeTouchEvent & { touches: NativeTouchEvent[];changedTouches: "
      "NativeTouchEvent[] };\n"
      "}",
      "export type "
      "LayoutAnimationType='linear'|'easeIn'|'easeOut'|'easeInEaseOut'|'keyboard'|'"
      "spring'",
      "export type LayoutAnimationProperty='opacity'|'scaleX'|'scaleY'|'scaleXY'",
      "export interface LayoutAnimationAnim { type:LayoutAnimationType; "
      "property?:LayoutAnimationProperty; duration?:number;delay?:number; "
      "springDamping?:number;initialVelocity?:number;}",
      "export interface LayoutAnimationConfig { duration:number; "
      "create?:LayoutAnimationAnim;update?:LayoutAnimationAnim;delete?:"
      "LayoutAnimationAnim;}",
      "export interface LayoutAnimationStatic {Types:{[K in "
      "LayoutAnimationType]:K};Properties:{[K in "
      "LayoutAnimationProperty]:K};Presets:Record<'linear'|'spring'|'easeInEaseOut',"
      "LayoutAnimationConfig>;configureNext(config:LayoutAnimationConfig,"
      "onAnimationDidEnd?:()=>void,onAnimationDidFail?:()=>void):void;create(duration:"
      "number,type?:LayoutAnimationType,property?:LayoutAnimationProperty):"
      "LayoutAnimationConfig;linear(onEnd?:()=>void):void;easeInEaseOut(onEnd?:()=>"
      "void):void;spring(onEnd?:()=>void):void;}",
      "export interface DrawerLayoutAndroid {openDrawer():void;closeDrawer():void}",
      "export interface DrawerLayoutAndroidProps extends Omit<ViewProps,'ref'> { "
      "ref?:{current:DrawerLayoutAndroid|null}|((drawer:DrawerLayoutAndroid|null)=>"
      "void); drawerWidth?:number; drawerPosition?:'left'|'right'; "
      "drawerBackgroundColor?:string; "
      "drawerLockMode?:'unlocked'|'locked-open'|'locked-closed'; "
      "keyboardDismissMode?:'none'|'on-drag'; renderNavigationView:()=>Element; "
      "onDrawerSlide?:(event:NativeSyntheticEvent<{offset:number}>)=>void;onDrawerOpen?"
      ":()=>void;onDrawerClose?:()=>void;onDrawerStateChanged?:(state:'Idle'|'Dragging'"
      "|'Settling')=>void;}",
      "export interface PressableProps extends ViewProps {\n"
      "  disabled?: boolean;\n"
      "  onPress?: (event: GestureResponderEvent) => void;\n"
      "  onLongPress?: (event: GestureResponderEvent) => void;\n"
      "  delayLongPress?: number;\n"
      "  onPressIn?: (event: GestureResponderEvent) => void;\n"
      "  onPressOut?: (event: GestureResponderEvent) => void;\n"
      "}",
      "export interface TouchableProps extends PressableProps { activeOpacity?: "
      "number; underlayColor?: string; onShowUnderlay?: () => void; onHideUnderlay?: "
      "() => void; }",
      "export interface ButtonProps extends PressableProps {\n"
      "  title: string;\n"
      "  color?: string;\n"
      "}",
      "export interface TextInputProps extends ViewProps {\n"
      "  value?: string;\n"
      "  defaultValue?: string;\n"
      "  placeholder?: string;\n"
      "  editable?: boolean;\n"
      "  secureTextEntry?: boolean;\n"
      "  multiline?: boolean;\n"
      "  onChange?: (event: { nativeEvent: { text: string } }) => void;\n"
      "  onChangeText?: (value: string) => void;\n"
      "  onSubmitEditing?: (event: { nativeEvent: { text: string } }) => void;\n"
      "}",
      "export interface RippleBackground {type: 'RippleAndroid' | 'ThemeAttrAndroid'; "
      "borderless: boolean; color?:string; rippleRadius?:number; }",
      "export interface TouchableNativeFeedbackProps extends PressableProps { "
      "background?:RippleBackground; }",
      "export interface RefreshControlProps extends ViewProps { refreshing:boolean; "
      "onRefresh?:()=>void; colors?: readonly string[]; enabled?:boolean; "
      "tintColor?:string; size?:'default'|'large'; }",
      "export interface ScrollViewProps extends ViewProps {\n"
      "  refreshControl?: Element;\n"
      "  horizontal?: boolean;\n"
      "  contentContainerStyle?: StyleProp<ViewStyle>;\n"
      "  onScroll?: (event: NativeSyntheticEvent<NativeScrollEvent>) => void;\n"
      "}",
      "export interface NativeSyntheticEvent<T> {\n"
      "  nativeEvent: T;\n"
      "}",
      "export interface NativeScrollEvent {\n"
      "  contentOffset: { x: number; y: number };\n"
      "  contentSize: { width: number; height: number };\n"
      "  layoutMeasurement: { width: number; height: number };\n"
      "}",
      "export interface ItemLayout {\n"
      "  length: number;\n"
      "  offset: number;\n"
      "  index: number;\n"
      "}",
      "export interface SwitchProps extends ViewProps {\n"
      "  value?: boolean;\n"
      "  disabled?: boolean;\n"
      "  onValueChange?: (value: boolean) => void;\n"
      "  onChange?: (event: { nativeEvent: { value: boolean } }) => void;\n"
      "}",
      "export interface ImageProps extends ViewProps {\n"
      "  source: number | Resource | { uri: string };\n"
      "}",
      "export interface ImageBackgroundProps extends ImageProps {\n"
      "  imageStyle?: StyleProp<ImageStyle>;\n"
      "}",
      "export interface DeviceEventEmitterStatic {\n"
      "  addListener: (\n"
      "    type: string,\n"
      "    listener: (...args: any[]) => void\n"
      "  ) => { remove: () => void };\n"
      "  emit: (type: string, ...args: any[]) => void;\n"
      "  listenerCount: (type: string) => number;\n"
      "  removeAllListeners: (type?: string | null) => void;\n"
      "}",
      "export interface FlatListHandle "
      "{scrollToIndex(options:{index:number;viewOffset?:number;viewPosition?:number;"
      "animated?:boolean}):void;scrollToOffset(options:{offset:number;animated?:"
      "boolean}):void;}",
      "export interface ViewToken<T> "
      "{item:T;key:string;index:number;isViewable:boolean}",
      "export interface ListProps<T> extends Omit<ScrollViewProps,'ref'> {\n"
      "ref?:{current:FlatListHandle|null}|((instance:FlatListHandle|null)=>void); "
      "onEndReached?:(info:{distanceFromEnd:number})=>void;onEndReachedThreshold?:"
      "number;onScrollToIndexFailed?:(info:{index:number;highestMeasuredFrameIndex:"
      "number;averageItemLength:number})=>void;onViewableItemsChanged?:(info:{"
      "viewableItems:ViewToken<T>[];changed:ViewToken<T>[]})=>void;"
      "  keyExtractor?: (item: T, index: number) => string;\n"
      "  renderItem: (info: { item: T; index: number }) => Element | null;\n"
      "  ListEmptyComponent?: () => Element;\n"
      "  initialNumToRender?: number;\n"
      "}",
      "export interface FlatListProps<T> extends ListProps<T> {\n"
      "  data: readonly T[];\n"
      "  getItemLayout?: (data: readonly T[], index: number) => ItemLayout;\n"
      "}",
      "export interface VirtualizedListProps<T> extends ListProps<T> {\n"
      "  data: any;\n"
      "  getItemLayout?: (data: any, index: number) => ItemLayout;\n"
      "  getItem: (data: any, index: number) => T;\n"
      "  getItemCount: (data: any) => number;\n"
      "}",
      "export interface StyleSheetStatic {\n"
      "  readonly hairlineWidth: number;\n"
      "  create: <T extends Record<string, ViewStyle>>(styles: T) => T;\n"
      "  flatten: (\n"
      "    styles: ViewStyle | readonly unknown[] | null | false | undefined\n"
      "  ) => ViewStyle | undefined;\n"
      "  compose: (a: StyleProp<ViewStyle>, b: StyleProp<ViewStyle>) => "
      "StyleProp<ViewStyle>;\n"
      "  absoluteFill: ViewStyle;\n"
      "  absoluteFillObject: ViewStyle;\n"
      "}",
      "export interface PlatformStatic {\n"
      "  OS: string;\n"
      "  Version: number | string;\n"
      "  select: <T>(values: Record<string, T>) => T | undefined;\n"
      "}",
      "export interface ScaledSize {\n"
      "  width: number;\n"
      "  height: number;\n"
      "  scale: number;\n"
      "  fontScale: number;\n"
      "}",
      "export interface NativeModuleRegistry {\n"
      "  get: <T>(name: string) => T | null;\n"
      "  getEnforcing: <T>(name: string) => T;\n"
      "}",
      "export type ComponentProvider = () => (props: any) => Element | null;",
      "export interface AppParameters {\n"
      "  rootTag: number;\n"
      "  initialProps?: Record<string, unknown>;\n"
      "}",
      "export type Runnable = (parameters: AppParameters, displayMode: number) => "
      "void;",
      "export type TaskProvider = () => (data: any) => Promise<void>;",
      "export type Runnables = Record<string, Runnable>;",
      "export interface Registry { sections: readonly string[]; runnables: Runnables; "
      "}",
      "export interface AppConfig {\n"
      "  appKey: string;\n"
      "  component?: ComponentProvider;\n"
      "  run?: Runnable;\n"
      "  section?: boolean;\n"
      "}",
      "export interface AppRegistryStatic {\n"
      "  registerComponent: (\n"
      "    key: string,\n"
      "    provider: ComponentProvider,\n"
      "    section?: boolean\n"
      "  ) => string;\n"
      "  registerSection: (key: string, provider: ComponentProvider) => string;\n"
      "  registerRunnable: (key: string, run: Runnable) => "
      "string;\n"
      "  registerConfig: (items: AppConfig[]) => void;\n"
      "  getAppKeys: () => string[];\n"
      "  getRunnable: (key: string) => Runnable | undefined;\n"
      "  getSectionKeys: () => string[];\n"
      "  getSections: () => Record<string, Runnable>;\n"
      "  getRegistry():Registry;"
      "  runApplication(key: string, parameters: AppParameters, displayMode?: "
      "number):void;"
      "  setSurfaceProps(key:string,parameters: AppParameters, "
      "displayMode?:number):void;"
      "  registerHeadlessTask(key:string,provider:TaskProvider):void;"
      "  "
      "registerCancellableHeadlessTask(key:string,provider:TaskProvider,cancel:()=>()=>"
      "void):void;"
      "  startHeadlessTask(id:number,key:string,data:unknown):void;"
      "  cancelHeadlessTask(id:number,key:string):void;"
      "  unmountApplicationComponentAtRootTag: (tag: number) => void;\n"
      "}",
      "export type EasingFunction = (time: number) => number;",
      "export interface EasingStatic {\n"
      "  step0: EasingFunction;\n"
      "  step1: EasingFunction;\n"
      "  linear: EasingFunction;\n"
      "  ease: EasingFunction;\n"
      "  quad: EasingFunction;\n"
      "  cubic: EasingFunction;\n"
      "  sin: EasingFunction;\n"
      "  circle: EasingFunction;\n"
      "  exp: EasingFunction;\n"
      "  bounce: EasingFunction;\n"
      "  poly: (power: number) => EasingFunction;\n"
      "  back: (amount?: number) => EasingFunction;\n"
      "  elastic: (bounciness?: number) => EasingFunction;\n"
      "  bezier: (x1: number, y1: number, x2: number, y2: number) => EasingFunction;\n"
      "  in: (fn: EasingFunction) => EasingFunction;\n"
      "  out: (fn: EasingFunction) => EasingFunction;\n"
      "  inOut: (fn: EasingFunction) => EasingFunction;\n"
      "}");
  make_root = zxv_import("./react.c", "react_native_root");
  wrap_component = zxv_import("./react.c", "react_component");
  state_hook = zxv_import("./react.c", "react_state");
  zx_value make_context = zxv_import("./react.c", "react_context");
  root_context = zxv_call1(make_context, zxv_number(0));
  zxv_export(
      "RootTagContext", root_context,
      "{ Provider: (props: { value: number; children: (() => Element)[] }) => Element; "
      "Consumer: (props: { children: (value: number) => Element }) => Element }");
  zxv_export("ReactNativeVersion", rn_version(),
             "{ major: number; minor: number; patch: number; prerelease: string | "
             "null; getVersionString: () => string }");
  zxv_export("UTFSequence", utf_sequences(), "Record<string, string>");
  zxv_export("VirtualViewMode",
             zxv_record("Visible", zxv_number(0), "Prerender", zxv_number(1), "Hidden",
                        zxv_number(2)),
             "{ Visible: 0; Prerender: 1; Hidden: 2 }");
  zxv_export("SectionList", zxv_callback(section_list),
             "<T>(props: SectionListProps<T>) => Element");
  zxv_export("VirtualizedSectionList", zxv_callback(virtual_sections),
             "(props: SectionListProps<any> & { getItem: (data: any, index: number) => "
             "any; getItemCount: (data: any) => number }) => Element");
  zxv_export("AppRegistry", app_registry(), "AppRegistryStatic");
  zxv_export("renderApplication", zxv_callback(app_view),
             "(rootTag: number) => Element | null");
  gesture_ref = zxv_import("./react.c", "react_ref");
  anim_ref = gesture_ref;
  list_ref_hook = gesture_ref;
  zxv_export("Animated", motion_api(), "AnimatedStatic");
  zxv_export("LayoutAnimation", layout_animation(), "LayoutAnimationStatic");
  zxv_export("useAnimatedValue", zxv_bind(anim_hook, zxv_callback(anim_value)),
             "(initialValue:number,config?:AnimatedConfig) => AnimatedValue");
  zxv_export("useAnimatedValueXY", zxv_bind(anim_hook, zxv_callback(anim_xy)),
             "(initialValue?:AnimatedPoint,config?:AnimatedConfig) => AnimatedValueXY");
  zxv_export("useAnimatedColor", zxv_bind(anim_hook, zxv_callback(anim_color)),
             "(initialValue?:string,config?:AnimatedConfig) => AnimatedColor");
  next_pan = zxv_number(0);
  gesture_view = zxv_call1(wrap_component, zxv_callback(responder_view));
  zxv_export("PanResponder", zxv_record("create", zxv_callback(pan_create)),
             "{ create(config: PanResponderCallbacks): { panHandlers: "
             "GestureResponderHandlers } }");
  zxv_export(
      "usePressability", zxv_callback(use_pressability),
      "{ (config: PressabilityConfig): GestureResponderHandlers; (config: null): null; "
      "(config: PressabilityConfig | null): GestureResponderHandlers | null }");
  managers = zxv_object();
  mounted_views = zxv_object();
  callable_modules = zxv_object();
  last_handle = zxv_number(0);
  manager_layout = zxv_import("./react.c", "react_layout");
  zxv_export("findNodeHandle", zxv_callback(node_handle),
             "(component: unknown) => number | null");
  zxv_export("requireNativeComponent", zxv_callback(require_component),
             "<P = ViewProps>(name:string) => HostComponent<P>");
  zxv_export("codegenNativeComponent", zxv_callback(codegen_view),
             "<P = ViewProps>(name:string,options?:{paperComponentName?:string; "
             "interfaceOnly?:boolean})=>HostComponent<P>");
  zxv_export("codegenNativeCommands", zxv_callback(codegen_commands),
             "<T>(options:{supportedCommands:readonly (keyof T)[]})=>T");
  zxv_export("NativeComponentRegistry",
             zxv_record("get", zxv_callback(component_get),
                        "unstable_hasStaticViewConfig", zxv_callback(has_view)),
             "{ get<P = ViewProps>(name:string,provider:()=>object):HostComponent<P>; "
             "unstable_hasStaticViewConfig(name:string):boolean }");
  zxv_export("UIManager", manager_api(), "UIManagerStatic");
  zxv_export("registerCallableModule", zxv_callback(register_callable),
             "(name:string, factory:()=>object)=>void");
  zxv_export("callRegisteredModule", zxv_callback(call_registered),
             "(name:string, method:string,args:readonly unknown[])=>unknown");
  zxv_export("View", register_view("RCTView", zxv_callback(native_view)),
             "(props: ViewProps) => Element");
  zxv_export("Text", register_view("RCTText", zxv_callback(text)),
             "(props: PressableProps) => Element");
  zxv_export("TouchableOpacity", zxv_call1(wrap_component, zxv_callback(touch_opacity)),
             "(props: TouchableProps) => Element");
  zxv_export("TouchableHighlight",
             zxv_call1(wrap_component, zxv_callback(touch_highlight)),
             "(props: TouchableProps) => Element");
  captured_button = zxv_call1(wrap_component, zxv_callback(pressable_capture));
  captured_child = zxv_call1(wrap_component, zxv_callback(child_capture));
  zxv_export("TouchableWithoutFeedback", zxv_callback(touch_child),
             "(props: PressableProps) => Element");
  zxv_export("Pressable", zxv_callback(touch_button),
             "(props: PressableProps) => Element");
  zxv_export("Button", zxv_callback(touch_button), "(props: ButtonProps) => Element");
  zxv_export("TextInput", register_view("AndroidTextInput", zxv_callback(text_input)),
             "(props: TextInputProps) => Element");
  zxv_export("Switch", register_view("AndroidSwitch", zxv_callback(toggle_input)),
             "(props: SwitchProps) => Element");
  zxv_export("AssetRegistry", asset_registry(),
             "{ registerAsset: (asset: object) => number; getAssetByID: (id: number) "
             "=> any }");
  zxv_export(
      "Image", image_static(),
      "{(props:ImageProps):Element;getSize(uri:string):Promise<{width:number;height:"
      "number}>;getSize(uri:string,success:(width:number,height:number)=>void,failure?:"
      "(error:Error)=>void):void;getSizeWithHeaders(uri:string,headers:Record<string,"
      "string>):Promise<{width:number;height:number}>;getSizeWithHeaders(uri:string,"
      "headers:Record<string,string>,success:(width:number,height:number)=>void,"
      "failure?:(error:Error)=>void):void;prefetch(uri:string,callback?:(id:number)=>"
      "void):Promise<boolean>;abortPrefetch(id:number):void;queryCache(uris:string[]):"
      "Promise<Record<string,string>>;}");
  scroll_delta = zxv_import("ziran/scroll/client.c", "scroll_by");
  refreshing_scroll = zxv_call1(wrap_component, zxv_callback(refresh_view));
  zxv_export("RefreshControl", zxv_callback(refresh_control),
             "(props:RefreshControlProps)=>Element");
  zxv_export(
      "TouchableNativeFeedback", touch_native(),
      "{(props:TouchableNativeFeedbackProps):Element; "
      "Ripple(color:string,borderless:boolean,rippleRadius?:number):RippleBackground; "
      "SelectableBackground(rippleRadius?:number):RippleBackground; "
      "SelectableBackgroundBorderless(rippleRadius?:number):RippleBackground; "
      "canUseNativeForeground():boolean }");
  list_scroll_by = scroll_delta;
  list_imperative = zxv_import("./react.c", "react_imperative");
  zxv_export("ScrollView", register_view("RCTScrollView", zxv_callback(managed_scroll)),
             "(props: ScrollViewProps) => Element");
  zxv_export("FlatList", zxv_callback(flat_list),
             "<T>(props: FlatListProps<T>) => Element");
  zxv_export("VirtualizedList", zxv_callback(virtualized_list),
             "(props: VirtualizedListProps<any>) => Element");
  zxv_export("ImageBackground", zxv_callback(image_background),
             "(props: ImageBackgroundProps) => Element");
  zxv_export("Easing", easing(), "EasingStatic");
  zx_value events = device_events();
  zxv_export("EventEmitter", zxv_callback(new_emitter),
             "new () => DeviceEventEmitterStatic");
  zxv_export("NativeEventEmitter", zxv_bind(new_native_emitter, events),
             "new (module?: { addListener: (name: string) => void; removeListeners: "
             "(count: number) => void } | null) => DeviceEventEmitterStatic");
  zxv_export("DeviceEventEmitter", events, "DeviceEventEmitterStatic");
  zxv_export("NativeAppEventEmitter", events, "DeviceEventEmitterStatic");
  zxv_export("StyleSheet", stylesheet(), "StyleSheetStatic");
  zx_value platform_api = platform();
  android_host = zxv_boolean(u_is(u_get(platform_api, "OS"), "android"));
  system_effect = zxv_import("./react.c", "react_effect");
  zxv_export("Platform", platform_api, "PlatformStatic");
  zxv_export("LogBox", log_box(),
             "{install():void; uninstall():void;isInstalled():boolean; "
             "ignoreLogs(patterns:readonly "
             "(string|RegExp)[]):void;ignoreAllLogs(value?:boolean):void;clearAllLogs()"
             ":void;addLog(log:{level:string;message:string|{content:string}}):void;"
             "addConsoleLog(level:'warn'|'error',...args:unknown[]):void;addException("
             "error:{message:string;isFatal?:boolean}):void;}");
  apple_events = events;
  zxv_export("Settings", preference_api(),
             "{get(key:string):any;set(values:object):void;watchKeys(keys:string|"
             "string[],callback:()=>void):number;clearWatch(id:number):void}");
  zxv_export(
      "ActionSheetIOS", sheet_api(),
      "{ "
      "showActionSheetWithOptions(options:ActionSheetIOSOptions,callback:(index:number)"
      "=>void):void;showShareActionSheetWithOptions(options:{message?:string;url?:"
      "string;subject?:string;anchor?:number;tintColor?:string;excludedActivityTypes?:"
      "string[]},failureCallback:(error:any)=>void,successCallback:(success:boolean,"
      "method?:string|null)=>void):void;dismissActionSheet():void;}");
  zxv_export("PushNotificationIOS", notification_api(), "PushNotificationIOSStatic");
  zxv_export("InputAccessoryView", zxv_callback(input_accessory),
             "(props:ViewProps & {backgroundColor?:string})=>Element|null");
  zxv_export("DynamicColorIOS", zxv_callback(dynamic_color),
             "(colors:DynamicColorIOSTuple)=>{dynamic:DynamicColorIOSTuple}");
  developer_items = zxv_object();
  zxv_export("DevSettings",
             zxv_record("reload", zxv_callback(developer_reload), "addMenuItem",
                        zxv_callback(developer_item)),
             "{reload(reason?:string):void;addMenuItem(title:string,handler:()=>"
             "unknown):void}");
  zxv_export("DevMenu", zxv_record("show", zxv_callback(developer_menu)),
             "{show():void}");
  zxv_export(
      "StatusBar", status_bar(),
      "{(props:StatusBarProps): Element | null; currentHeight?:number; "
      "setHidden(hidden:boolean,animation?:'fade'|'slide'|'none'):void; "
      "setBarStyle(style:StatusBarStyle,animated?:boolean):void; "
      "pushStackEntry(props:StatusBarProps):StatusBarProps; "
      "popStackEntry(entry:StatusBarProps):void; "
      "replaceStackEntry(entry:StatusBarProps,props:StatusBarProps):StatusBarProps }");
  zxv_export("Systrace", systrace(),
             "{isEnabled():boolean; trace<T>(name:string | (()=>string), fn:()=>T):T; "
             "beginEvent(name:string | (()=>string),args?:object):void; "
             "endEvent():void; beginAsyncEvent(name:string | (()=>string)):number; "
             "endAsyncEvent(name:string | (()=>string),cookie:number):void; "
             "counterEvent(name:string | (()=>string),value:number):void }");
  back_listeners = zxv_array();
  if (zxv_truth(android_host)) {
    back_callback = zxv_callback(back_key);
  }
  zxv_export("BackHandler",
             zxv_record("addEventListener", zxv_callback(add_back), "exitApp",
                        host_method("exitApp")),
             "{ addEventListener(name:'hardwareBackPress', handler:()=> boolean | null "
             "| undefined):NativeEventSubscription; exitApp():void }");
  drawer_imperative = zxv_import("./react.c", "react_imperative");
  zxv_export("DrawerLayoutAndroid",
             zxv_call1(wrap_component, zxv_callback(drawer_view)),
             "(props:DrawerLayoutAndroidProps)=>Element");
  zxv_export("Modal", zxv_call1(wrap_component, zxv_callback(modal)),
             "(props: ModalProps) => Element | null");
  zxv_export("SafeAreaView", register_view("RCTSafeAreaView", zxv_callback(safe_area)),
             "(props:ViewProps)=>Element");
  zxv_export("KeyboardAvoidingView",
             zxv_call1(wrap_component, zxv_callback(avoiding_view)),
             "(props:KeyboardAvoidingViewProps)=>Element");
  zx_value indicator = zxv_call1(wrap_component, zxv_callback(progress_indicator));
  zxv_export("ActivityIndicator", register_view("RCTActivityIndicatorView", indicator),
             "(props:ActivityIndicatorProps)=>Element");
  zxv_export("ProgressBarAndroid", register_view("AndroidProgressBar", indicator),
             "(props:ProgressBarAndroidProps)=>Element");
  zxv_export("Networking", networking(events),
             "{addListener(event:string,listener:(args:any[])=>void,context?:unknown):"
             "NativeEventSubscription;sendRequest(method:string,trackingName:string|"
             "undefined,url:string,headers:Record<string,string>,data:string|{base64:"
             "string}|{string:string}|{uri:string}|{blob:BlobData}|{formData:"
             "NetworkPart[]}|null|undefined,responseType:'text'|'base64'|'blob',"
             "incrementalUpdates:boolean,timeout:number,callback:(requestId:number)=>"
             "void,withCredentials:boolean):void;abortRequest(requestId:number):void;"
             "clearCookies(callback:(cleared:boolean)=>void):void;}");
#include "native_system_exports.h"
  if (zxv_truth(android_host)) {
    install_android(events, linking, toast, clipboard, appearance);
  }
  zxv_export(
      "processColor", zxv_callback(process_color),
      "(color: string | number | null | undefined) => number | null | undefined");
  zxv_export("PlatformColor", zxv_bind(platform_color, zxv_undefined()),
             "(...colors: string[]) => string");
  zxv_export("Dimensions",
             zxv_record("get", zxv_callback(dimensions), "addEventListener",
                        zxv_callback(subscribe_dimensions)),
             "{get: (name: 'window' | 'screen') => "
             "ScaledSize;addEventListener(event:'change',listener:(dims:{window:"
             "ScaledSize;screen:ScaledSize})=>void):NativeEventSubscription}");
  zxv_export("useWindowDimensions", zxv_callback(window_size), "() => ScaledSize");
  zxv_export(
      "PixelRatio", pixel_ratio(),
      "{get: () => number; getFontScale: () => number; getPixelSizeForLayoutSize: "
      "(size: number) => number; roundToNearestPixel: (size: number) => number}");
  zx_value device = zxv_record("getConstants", zxv_callback(device_constants));
  u_set(native_modules, "DeviceInfo", device);
  zxv_export("DeviceInfo", device,
             "{ getConstants: () => { Dimensions: { window: ScaledSize; screen: "
             "ScaledSize } } }");
  zxv_export("NativeModules", native_modules, "Record<string, any>");
  zxv_export("TurboModuleRegistry", registry(), "NativeModuleRegistry");
}
