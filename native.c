#include "../ui/components.h"
#include "later.h"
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

/* React Native callers may leave out trailing arguments. */
static zx_value call_padded(zx_value function, zx_value args) {
  return zxv_call3(function, u_at(args, 0), u_at(args, 1), u_at(args, 2));
}

static zx_value optional_args(zx_value function) {
  return zxv_bind(call_padded, function);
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
static zx_value style_processors;
static zx_value set_processor(zx_value property, zx_value process);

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
  style_processors = zxv_object();
  u_set(sheet, "setStyleAttributePreprocessor", zxv_callback(set_processor));
  double density = scale();
  u_number(sheet, "hairlineWidth", fmax(1, floor(0.4 * density + 0.5)) / density);
  u_set(sheet, "absoluteFill", fill);
  u_set(sheet, "absoluteFillObject", fill);
  return sheet;
}

static zx_value android_host;

#include "native_styles.h"
#include "native_access.h"

static zx_value content(zx_value props) {
  zx_value children = u_get(props, "children");
  return zxv_is_array(children) ? children : u_children(children);
}

static zx_value back_callback;
static zx_value text_content(zx_value props);

/* The base styles live in native.css. */
enum { BOX_OTHER, BOX_VIEW, BOX_TEXT, BOX_SCROLL, BOX_MODAL };

static const char *const box_names[] = {NULL, "rn-view", "rn-text", "rn-view rn-scroll",
                                        "rn-view rn-modal"};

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
  zx_value key = u_get(props, "key");
  if (!u_is_undefined(key) && !u_is_null(key)) {
    u_set(out, "key", key);
  }
  /* className is a ZX extension. The app's stylesheet then decides the look, and
   * the element brings nothing but the column of a view. */
  zx_value names = u_get(props, "className"), column = zxv_undefined();
  if (!u_is_undefined(names)) {
    u_set(out, "className", names);
    if (box == BOX_VIEW || box == BOX_MODAL) {
      column = zxv_string("display:flex;flex-direction:column;flex-shrink:0;");
    }
  } else if (box != BOX_OTHER) {
    u_set(out, "className", zxv_string(box_names[box]));
  }
  access_props(out, props);
  zx_value style = zxv_object();
  merge(style, u_read(props, "style"));
  native_style(style);
  if (!u_is_undefined(u_get(props, "color"))) {
    u_set(style, "backgroundColor", u_read(props, "color"));
  }
  if (u_length(zxv_keys(style))) {
    zx_value text = style_text(style);
    u_set(out, "style", u_is_undefined(column) ? text : zxv_concat(column, text));
  } else if (!u_is_undefined(column)) {
    u_set(out, "style", column);
  }
  return out;
}

static void add_style(zx_value attrs, zx_value style) {
  zx_value previous = u_get(attrs, "style"), text = style_text(style);
  u_set(attrs, "style", u_is_undefined(previous) ? text : zxv_concat(previous, text));
}

static zx_value view(zx_value props) {
  return u_element(zxv_string("div"), attributes(props, BOX_VIEW), content(props));
}

static zx_value press(zx_value fn, zx_value args) {
  zx_value source = u_at(args, 0), event = zxv_object();
  if (u_is_object(source)) {
    u_set(event, "pageX", u_get(source, "clientX"));
    u_set(event, "pageY", u_get(source, "clientY"));
    u_set(event, "locationX", u_get(source, "offsetX"));
    u_set(event, "locationY", u_get(source, "offsetY"));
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
  zx_value out = attributes(props, BOX_TEXT);
  double lines = u_num(props, "numberOfLines");
  if (lines == 1) {
    int clip = u_is(u_read(props, "ellipsizeMode"), "clip");
    add_style(out, zxv_record("whiteSpace", zxv_string("nowrap"), "overflow",
                              zxv_string("hidden"), "textOverflow",
                              zxv_string(clip ? "clip" : "ellipsis")));
  } else if (lines > 1) {
    add_style(out, zxv_record("overflow", zxv_string("hidden"), "lineClamp",
                              zxv_number(lines)));
  }
  press_handlers(out, props);
  return u_element(zxv_string("span"), out, text_content(props));
}

/* Return and Space press the focused view, as they do for a platform button. */
static zx_value press_key(zx_value attrs, zx_value args) {
  zx_value event = u_at(args, 0), key = u_get(event, "key"),
           click = u_get(attrs, "onClick");
  if ((u_is(key, "Enter") || u_is(key, " ")) && u_is_function(click)) {
    zxv_call1(click, event);
    return zxv_boolean(1);
  }
  return u_is_function(back_callback) ? zxv_call1(back_callback, event)
                                      : zxv_boolean(0);
}

/* A press surface is an ordinary view. A button element would impose its own
 * text layout on the children. */
static zx_value press_surface(zx_value attrs, zx_value props, zx_value children) {
  if (zxv_truth(u_get(attrs, "disabled"))) {
    u_set(attrs, "aria-disabled", zxv_boolean(1));
  } else if (!zxv_equal(u_read(props, "focusable"), zxv_boolean(0))) {
    u_number(attrs, "tabIndex", 0);
    u_set(attrs, "onKeyDown", zxv_bind(press_key, attrs));
  }
  return u_element(zxv_string("div"), attrs, children);
}

static zx_value button(zx_value props) {
  zx_value out = attributes(props, BOX_OTHER);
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

static zx_value text_input(zx_value props) {
  zx_value out = attributes(props, BOX_OTHER), value = u_read(props, "value");
  if (u_is_undefined(value)) {
    value = u_read(props, "defaultValue");
  }
  if (!u_is_undefined(value)) {
    u_set(out, "value", value);
  }
  if (zxv_truth(u_read(props, "disabled")) ||
      zxv_equal(u_read(props, "editable"), zxv_boolean(0))) {
    u_set(out, "disabled", zxv_boolean(1));
  }
  u_set(out, "placeholder", u_get(props, "placeholder"));
  if (zxv_truth(u_read(props, "secureTextEntry"))) {
    u_set(out, "type", zxv_string("password"));
  }
  zx_value state = zxv_record("props", props, "key", zxv_string("text"), "last", value);
  u_set(out, "onInput", zxv_bind(input_event, state));
  if (u_is_function(u_get(props, "onSubmitEditing"))) {
    u_set(out, "onSubmit", zxv_bind(submit, state));
  }
  int multiline = zxv_truth(u_read(props, "multiline")) &&
                  !zxv_truth(u_read(props, "secureTextEntry"));
  return u_element(zxv_string(multiline ? "textarea" : "input"), out, zxv_array());
}

#include "native_assets.h"

static zx_value image(zx_value props) {
  zx_value input = zxv_object(), style = zxv_object();
  merge(input, props);
  merge(style, u_read(props, "style"));
  zx_value mode = u_read(props, "resizeMode");
  if (u_is_undefined(mode)) {
    mode = u_get(style, "resizeMode");
  }
  if (u_is_undefined(u_get(style, "objectFit"))) {
    u_set(style, "objectFit",
          u_is(mode, "contain")   ? zxv_string("contain")
          : u_is(mode, "stretch") ? zxv_string("fill")
                                  : zxv_string("cover"));
  }
  u_set(input, "style", style);
  zx_value out = attributes(input, BOX_OTHER),
           source = numbered_resource(u_read(props, "source"));
  if (zxv_is_number(source)) {
    source = get_asset(source);
    if (!u_is_object(source)) {
      zxv_throw(zxv_error(zxv_string("Unregistered image asset")));
    }
  }
  zx_value uri = u_is_object(source) ? u_get(source, "uri") : zxv_undefined(),
           resource = react_resource(uri);
  u_set(out, "src",
        !u_is_undefined(resource) ? resource
        : u_is_undefined(uri)     ? source
                                  : uri);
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
  return u_element(zxv_string("div"), attributes(wrapper, BOX_VIEW), layers);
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
  zx_value out = attributes(props, BOX_SCROLL);
  add_style(out, zxv_record("overflowX", zxv_string(horizontal ? "auto" : "hidden"),
                            "overflowY", zxv_string(horizontal ? "hidden" : "auto")));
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

#include "native_list_layout.h"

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
  zx_value state = u_get(binding, "state");
  double count = u_num(state, "count");
  if (!zxv_truth(u_get(binding, "layout")) || count < 1 || !u_is_object(node)) {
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
  zx_value props = u_get(state, "props"), items = u_get(state, "items");
  double first = list_boundary(props, items, count, fmax(0, offset - viewport), 1);
  double last = list_boundary(props, items, count, offset + 2 * viewport, 0);
  if (first >= count) {
    first = count - 1;
  }
  if (last < first + 1) {
    last = first + 1;
  }
  if (last > count) {
    last = count;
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

/* Known layouts keep one cell per index so the spacer sums stay exact.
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

/* React Native accepts either a component type or an element for list chrome. */
static void list_component(zx_value rows, zx_value component) {
  if (u_is_function(component)) {
    u_push(rows, u_element(component, zxv_object(), zxv_array()));
  } else if (u_is_object(component)) {
    u_push(rows, component);
  }
}

static zx_value render_list(zx_value props, zx_value items, zx_value getter,
                            double count) {
  int laid_out = u_is_function(u_get(props, "getItemLayout")) && count > 0;
  int horizontal = zxv_truth(u_read(props, "horizontal"));
  zx_value render = u_get(props, "renderItem"),
           extractor = u_get(props, "keyExtractor");

  /* The hooks run on every render in this order, before any branch. */
  zx_value hooks =
      zxv_call1(state_hook, zxv_record("start", zxv_number(0), "span",
                                       zxv_number(list_initial_window(props, count))));
  zx_value window = u_at(hooks, 0), dispatch = u_at(hooks, 1);
  zx_value binding = zxv_record(
      "dispatch", dispatch, "horizontal", zxv_boolean(horizontal), "layout",
      zxv_boolean(laid_out), "onScroll", u_get(props, "onScroll"), "window", window);

  zx_value state = list_bind(binding, props, items, getter, count);
  zx_value rows = zxv_array();
  if (count < 1) {
    list_component(rows, u_get(props, "ListEmptyComponent"));
  } else if (laid_out) {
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
      u_push(rows,
             spacer_view(horizontal, u_num(list_frame(props, items, start), "offset")));
    }
    for (double index = start; index < start + span; index++) {
      double length = u_num(list_frame(props, items, index), "length");
      list_row(rows, render, extractor, items, getter, (size_t)index, length,
               horizontal);
    }
    if (start + span < count) {
      zx_value last = list_frame(props, items, start + span - 1);
      double end = u_num(last, "offset") + u_num(last, "length");
      u_push(rows,
             spacer_view(horizontal, fmax(0, list_extent(props, items, count) - end)));
    }
  } else {
    for (size_t i = 0; i < count; i++) {
      list_row(rows, render, extractor, items, getter, i, 0, horizontal);
    }
  }

  list_component(rows, u_get(props, "ListFooterComponent"));

  zx_value extra = zxv_record("onScroll", zxv_bind(list_scrolled, binding));
  u_set(extra, "id", u_get(state, "id"));
  if (laid_out || u_is_function(u_get(props, "onEndReached")) ||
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
#include "native_switch.h"
#include "native_animated.h"
#include "native_motion.h"
#include "native_managers.h"

/* Public signatures share the C99 descriptor used by every frontend. */

/* The compiler reads this name: in a program that imports AppRegistry, component
 * tags make React elements. */
typedef enum { ZX_NAME("AppRegistry") app_root } JSXRoot;

enum BackEvent { hardwareBackPress };

typedef union BackResult {
  _Bool handled;
  ZX_NULL zx_value null_result;
  ZX_UNDEFINED zx_value undefined_result;
} BackResult;

typedef struct BackSubscription {
  void (*remove)(void);
} BackSubscription;

typedef struct BackHandlerAPI {
  BackSubscription (*addEventListener)(enum BackEvent eventName,
                                       BackResult (*handler)(void));
  void (*exitApp)(void);
} BackHandlerAPI;

extern const BackHandlerAPI BackHandler;

typedef struct ScaledSize {
  double width;
  double height;
  double scale;
  double fontScale;
} ScaledSize;

typedef struct DimensionSizes {
  ScaledSize window;
  ScaledSize screen;
} DimensionSizes;

enum DimensionName { window, screen };

enum DimensionEvent { change };

typedef struct EmitterSubscription {
  void (*remove)(void);
} EmitterSubscription;

typedef struct DimensionsAPI {
  ScaledSize (*get)(enum DimensionName dim);
  EmitterSubscription (*addEventListener)(enum DimensionEvent type,
                                          void (*handler)(DimensionSizes sizes));
  void (*set)(zx_value dims);
} DimensionsAPI;

extern const DimensionsAPI Dimensions;
extern ScaledSize useWindowDimensions(void);

typedef struct AlertButton {
  ZX_OPTIONAL const char *text;
  ZX_OPTIONAL const char *style;
  ZX_OPTIONAL void (*onPress)(void);
} AlertButton;

typedef struct AlertOptions {
  ZX_OPTIONAL _Bool cancelable;
  ZX_OPTIONAL void (*onDismiss)(void);
} AlertOptions;

/* An annotation applies to the first declaration on its source line. */
// clang-format off
typedef struct AlertStatic {
  void (*alert)(const char *title,
                ZX_OPTIONAL const char *message,
                ZX_OPTIONAL ZX_ARRAY AlertButton buttons,
                ZX_OPTIONAL AlertOptions options);
} AlertStatic;

// clang-format on

extern const AlertStatic Alert;

/* These props type the callbacks that applications pass. Every other view prop
 * is accepted without a check. */
typedef struct PressableStateCallbackType {
  _Bool pressed;
} PressableStateCallbackType;

typedef struct StyleRecord {
  ZX_STRING_INDEX zx_value field;
} StyleRecord;

typedef union PressableStyle {
  StyleRecord style;
  zx_value list[1];
  zx_value (*pressed)(PressableStateCallbackType state);
  ZX_NULL zx_value null_style;
  ZX_UNDEFINED zx_value undefined_style;
} PressableStyle;

typedef struct PressableProps {
  ZX_OPTIONAL PressableStyle style;
  ZX_OPTIONAL void (*onPress)(zx_value event);
  ZX_STRING_INDEX zx_value prop;
} PressableProps;

extern zx_value Pressable(PressableProps props);

typedef struct SwitchProps {
  ZX_OPTIONAL _Bool value;
  ZX_OPTIONAL void (*onValueChange)(_Bool value);
  ZX_STRING_INDEX zx_value prop;
} SwitchProps;

extern zx_value Switch(SwitchProps props);

/* Animated names both an object and a namespace of types. Numbers, colors and
 * props of the animated components are accepted without a check. */
// clang-format off
typedef struct AnimatedEndResult {
  _Bool finished;
} AnimatedEndResult;

typedef struct AnimatedValueState {
  double value;
} AnimatedValueState;

ZX_TYPE_NAME("Animated.InterpolationConfigType") typedef struct AnimatedInterpolationConfig {
  ZX_ARRAY double inputRange;
  ZX_ARRAY zx_value outputRange;
  ZX_OPTIONAL double (*easing)(double input);
  ZX_OPTIONAL const char *extrapolate;
  ZX_OPTIONAL const char *extrapolateLeft;
  ZX_OPTIONAL const char *extrapolateRight;
} AnimatedInterpolationConfig;

ZX_TYPE_NAME("Animated.AnimatedInterpolation") typedef struct AnimatedInterpolation {
  struct AnimatedInterpolation (*interpolate)(AnimatedInterpolationConfig config);
  const char *(*addListener)(void (*callback)(AnimatedValueState state));
  void (*removeListener)(const char *id);
  void (*removeAllListeners)(void);
  _Bool (*hasListeners)(void);
} AnimatedInterpolation;

ZX_TYPE_NAME("Animated.Value") typedef struct AnimatedValue {
  void (*setValue)(double value);
  void (*setOffset)(double offset);
  void (*flattenOffset)(void);
  void (*extractOffset)(void);
  const char *(*addListener)(void (*callback)(AnimatedValueState state));
  void (*removeListener)(const char *id);
  void (*removeAllListeners)(void);
  _Bool (*hasListeners)(void);
  void (*stopAnimation)(
      ZX_OPTIONAL void (*callback)(double value));
  void (*resetAnimation)(
      ZX_OPTIONAL void (*callback)(double value));
  AnimatedInterpolation (*interpolate)(AnimatedInterpolationConfig config);
} AnimatedValue;

typedef struct AnimatedPoint {
  double x;
  double y;
} AnimatedPoint;

ZX_TYPE_NAME("Animated.ValueXY") typedef struct AnimatedValueXY {
  AnimatedValue x;
  AnimatedValue y;
  void (*setValue)(AnimatedPoint value);
  void (*setOffset)(AnimatedPoint offset);
  void (*flattenOffset)(void);
  void (*extractOffset)(void);
  const char *(*addListener)(void (*callback)(AnimatedPoint value));
  void (*removeListener)(const char *id);
  void (*removeAllListeners)(void);
  void (*stopAnimation)(
      ZX_OPTIONAL void (*callback)(AnimatedPoint value));
  void (*resetAnimation)(
      ZX_OPTIONAL void (*callback)(AnimatedPoint value));
  zx_value (*getLayout)(void);
  zx_value (*getTranslateTransform)(void);
} AnimatedValueXY;

ZX_TYPE_NAME("Animated.CompositeAnimation") typedef struct AnimatedComposite {
  void (*start)(
      ZX_OPTIONAL void (*callback)(AnimatedEndResult result));
  void (*stop)(void);
  void (*reset)(void);
} AnimatedComposite;

ZX_TYPE_NAME("Animated.TimingAnimationConfig") typedef struct AnimatedTimingConfig {
  zx_value toValue;
  _Bool useNativeDriver;
  ZX_OPTIONAL double (*easing)(double value);
  ZX_OPTIONAL double duration;
  ZX_OPTIONAL double delay;
  ZX_OPTIONAL _Bool isInteraction;
} AnimatedTimingConfig;

ZX_TYPE_NAME("Animated.SpringAnimationConfig") typedef struct AnimatedSpringConfig {
  zx_value toValue;
  _Bool useNativeDriver;
  ZX_OPTIONAL _Bool overshootClamping;
  ZX_OPTIONAL double restDisplacementThreshold;
  ZX_OPTIONAL double restSpeedThreshold;
  ZX_OPTIONAL zx_value velocity;
  ZX_OPTIONAL double bounciness;
  ZX_OPTIONAL double speed;
  ZX_OPTIONAL double tension;
  ZX_OPTIONAL double friction;
  ZX_OPTIONAL double stiffness;
  ZX_OPTIONAL double mass;
  ZX_OPTIONAL double damping;
  ZX_OPTIONAL double delay;
  ZX_OPTIONAL _Bool isInteraction;
} AnimatedSpringConfig;

ZX_TYPE_NAME("Animated.DecayAnimationConfig") typedef struct AnimatedDecayConfig {
  zx_value velocity;
  _Bool useNativeDriver;
  ZX_OPTIONAL double deceleration;
  ZX_OPTIONAL _Bool isInteraction;
} AnimatedDecayConfig;

ZX_TYPE_NAME("Animated.LoopAnimationConfig") typedef struct AnimatedLoopConfig {
  ZX_OPTIONAL double iterations;
  ZX_OPTIONAL _Bool resetBeforeIteration;
} AnimatedLoopConfig;

typedef struct AnimatedParallelConfig {
  ZX_OPTIONAL _Bool stopTogether;
} AnimatedParallelConfig;

typedef struct AnimatedNativeConfig {
  _Bool useNativeDriver;
} AnimatedNativeConfig;

typedef struct AnimatedValueClass {
  ZX_NAME("new") AnimatedValue (*create)(double value,
                                         ZX_OPTIONAL AnimatedNativeConfig config);
} AnimatedValueClass;

typedef struct AnimatedValueXYClass {
  ZX_NAME("new") AnimatedValueXY (*create)(
      ZX_OPTIONAL zx_value value,
      ZX_OPTIONAL AnimatedNativeConfig config);
} AnimatedValueXYClass;

typedef struct AnimatedAPI {
  AnimatedValueClass Value;
  AnimatedValueXYClass ValueXY;
  zx_value Color;
  zx_value View;
  zx_value Text;
  zx_value Image;
  zx_value ScrollView;
  zx_value FlatList;
  zx_value SectionList;
  zx_value Event;
  zx_value Interpolation;
  zx_value Node;
  zx_value (*createAnimatedComponent)(zx_value component);
  AnimatedComposite (*timing)(zx_value value, AnimatedTimingConfig config);
  AnimatedComposite (*spring)(zx_value value, AnimatedSpringConfig config);
  AnimatedComposite (*decay)(zx_value value, AnimatedDecayConfig config);
  AnimatedInterpolation (*add)(zx_value a, zx_value b);
  AnimatedInterpolation (*subtract)(zx_value a, zx_value b);
  AnimatedInterpolation (*multiply)(zx_value a, zx_value b);
  AnimatedInterpolation (*divide)(zx_value a, zx_value b);
  AnimatedInterpolation (*modulo)(zx_value a, double modulus);
  AnimatedInterpolation (*diffClamp)(zx_value a, double min, double max);
  AnimatedComposite (*delay)(double time);
  AnimatedComposite (*sequence)(
      ZX_ARRAY AnimatedComposite animations);
  AnimatedComposite (*parallel)(
      ZX_ARRAY AnimatedComposite animations,
      ZX_OPTIONAL AnimatedParallelConfig config);
  AnimatedComposite (*stagger)(double time,
                               ZX_ARRAY AnimatedComposite animations);
  AnimatedComposite (*loop)(AnimatedComposite animation,
                            ZX_OPTIONAL AnimatedLoopConfig config);
  zx_value (*event)(
      ZX_ARRAY zx_value argMapping,
      ZX_OPTIONAL zx_value config);
  zx_value (*forkEvent)(zx_value event, zx_value listener);
  void (*unforkEvent)(zx_value event, zx_value listener);
} AnimatedAPI;

// clang-format on

extern const AnimatedAPI Animated;
extern AnimatedValue useAnimatedValue(double initialValue);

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
  zxv_declared_public();
  zxv_load("./native.css");
  make_root = zxv_import("./react.c", "react_native_root");
  wrap_component = zxv_import("./react.c", "react_component");
  state_hook = zxv_import("./react.c", "react_state");
  zx_value make_context = zxv_import("./react.c", "react_context");
  root_context = zxv_call1(make_context, zxv_number(0));
  zxv_export("RootTagContext", root_context);
  zxv_export("ReactNativeVersion", rn_version());
  zxv_export("UTFSequence", utf_sequences());
  zxv_export("VirtualViewMode", view_modes());
  zx_value sections = zxv_call1(wrap_component, zxv_callback(section_list));
  zxv_export("SectionList", sections);
  zxv_export("VirtualizedSectionList",
             zxv_call1(wrap_component, zxv_callback(virtual_sections)));
  zxv_export("AppRegistry", app_registry());
  zxv_export("renderApplication", zxv_callback(app_view));
  gesture_ref = zxv_import("./react.c", "react_ref");
  anim_ref = gesture_ref;
  ahead_host = zxv_undefined();
  list_ref_hook = gesture_ref;
  zxv_export("LayoutAnimation", layout_animation());
  zxv_export("useAnimatedValue", zxv_bind(anim_hook, zxv_callback(anim_value)));
  zxv_export("useAnimatedValueXY", zxv_bind(anim_hook, zxv_callback(anim_xy)));
  zxv_export("useAnimatedColor", zxv_bind(anim_hook, zxv_callback(anim_color)));
  next_pan = zxv_number(0);
  gesture_view = zxv_call1(wrap_component, zxv_callback(responder_view));
  zxv_export("PanResponder", zxv_record("create", zxv_callback(pan_create)));
  zxv_export("usePressability", zxv_callback(use_pressability));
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
  zx_value view_component = register_view("RCTView", zxv_callback(native_view)),
           text_component = register_view("RCTText", zxv_callback(text));
  plain_view = view_component;
  plain_text = text_component;
#include "native_virtual_exports.h"
  zxv_export("View", view_component);
  zxv_export("Text", text_component);
  zxv_export("TouchableOpacity",
             zxv_call1(wrap_component, zxv_callback(touch_opacity)));
  zxv_export("TouchableHighlight",
             zxv_call1(wrap_component, zxv_callback(touch_highlight)));
  captured_button = zxv_call1(wrap_component, zxv_callback(pressable_capture));
  captured_child = zxv_call1(wrap_component, zxv_callback(child_capture));
  zxv_export("TouchableWithoutFeedback", zxv_callback(touch_child));
  feedback_button = zxv_call1(wrap_component, zxv_callback(pressable_feedback));
  zxv_export("Pressable", zxv_callback(touch_pressable));
  zxv_export("Button", zxv_callback(touch_button));
  zxv_export("TextInput", register_view("AndroidTextInput", zxv_callback(text_input)));
  zxv_export("Switch", register_view("AndroidSwitch", zxv_callback(switch_view)));
  zxv_export("AssetRegistry", asset_registry());
  zx_value image_component = image_static();
  zxv_export("Image", image_component);
  scroll_delta = zxv_import("ziran/scroll", "scrollBy");
  refreshing_scroll = zxv_call1(wrap_component, zxv_callback(refresh_view));
  zxv_export("RefreshControl", zxv_callback(refresh_control));
  zxv_export("TouchableNativeFeedback", touch_native());
  list_scroll_by = scroll_delta;
  list_imperative = zxv_import("./react.c", "react_imperative");
  zx_value scroll_component =
      register_view("RCTScrollView", zxv_callback(scroll_entry));
  zxv_export("ScrollView", scroll_component);
  observers = zxv_array();
  watch_system = zxv_import("./react.c", "react_watch");
  react_updates = zxv_import("./react.c", "react_update_count");
  anim_hosts =
      zxv_list(view_component, text_component, image_component, scroll_component);
  zx_value animated_api = motion_api(),
           flat = zxv_call1(wrap_component, zxv_callback(flat_list));
  u_set(animated_api, "FlatList", anim_component(flat));
  u_set(animated_api, "SectionList", anim_component(sections));
  zxv_export("Animated", animated_api);
  zxv_export("FlatList", flat);
  zxv_export("VirtualizedList",
             zxv_call1(wrap_component, zxv_callback(virtualized_list)));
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
  system_events = events;
  zxv_export("Settings", preference_api());
  zxv_export("ActionSheetIOS", sheet_api());
  zxv_export("PushNotificationIOS", notification_api());
  zxv_export("InputAccessoryView", zxv_callback(input_accessory));
  zxv_export("DynamicColorIOS", zxv_callback(dynamic_color));
  developer_items = zxv_object();
  zxv_export("DevSettings",
             zxv_record("reload", optional_args(zxv_callback(developer_reload)),
                        "addMenuItem", zxv_callback(developer_item)));
  zxv_export("DevMenu", zxv_record("show", zxv_callback(developer_menu)));
  zxv_export("StatusBar", status_bar());
  zxv_export("Systrace", systrace());
  back_listeners = zxv_array();
  back_callback = zxv_callback(back_key);
  zxv_method2(events, "addListener", zxv_string("hardwareBackPress"),
              optional_args(zxv_callback(back_event)));
  zxv_export("BackHandler", zxv_record("addEventListener", zxv_callback(add_back),
                                       "exitApp", host_method("exitApp")));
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
  zxv_export("processColor", zxv_callback(process_color));
  zxv_export("PlatformColor", zxv_bind(platform_color, zxv_undefined()));
  zxv_export("Dimensions", zxv_record("get", zxv_callback(dimensions), "set",
                                      zxv_callback(set_dimensions), "addEventListener",
                                      zxv_callback(subscribe_dimensions)));
  zxv_export("useWindowDimensions", zxv_callback(use_window_size));
  zxv_export("PixelRatio", pixel_ratio());
  zx_value device = zxv_record("getConstants", zxv_callback(device_constants));
  u_set(native_modules, "DeviceInfo", device);
  zxv_export("DeviceInfo", device);
  zxv_export("NativeModules", native_modules);
  zxv_export("TurboModuleRegistry", registry());
}
