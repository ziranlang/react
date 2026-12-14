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

static zx_value attributes(zx_value props, int box) {
  zx_value out = zxv_object();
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
    u_set(event, "pageX", u_get(source, "x"));
    u_set(event, "pageY", u_get(source, "y"));
  }
  u_number(event, "timestamp", zxv_now() * 1000);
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

static zx_value image(zx_value props) {
  zx_value out = attributes(props, 0), source = u_read(props, "source");
  zx_value uri = u_is_object(source) ? u_get(source, "uri") : zxv_undefined();
  u_set(out, "src", u_is_undefined(uri) ? source : uri);
  return u_element(zxv_string("img"), out, zxv_array());
}

static zx_value scroll(zx_value props, zx_value children) {
  int horizontal = zxv_truth(u_read(props, "horizontal"));
  zx_value out = attributes(props, 0), style = u_get(out, "style");
  if (u_is_undefined(style)) {
    style = zxv_string("");
  }
  u_set(out, "style",
        u_suffix(style, horizontal ? "overflow-x:auto;overflow-y:hidden;"
                                   : "overflow-y:auto;overflow-x:hidden;"));
  zx_value inner = zxv_object();
  if (horizontal) {
    u_set(inner, "flexDirection", zxv_string("row"));
  }
  merge(inner, u_read(props, "contentContainerStyle"));
  zx_value container = view(zxv_record("style", inner, "children", children));
  return u_element(zxv_string("div"), out, u_children(container));
}

static zx_value scroll_view(zx_value props) {
  return scroll(props, content(props));
}

static zx_value flat_list(zx_value props) {
  zx_value items = u_read(props, "data"), rows = zxv_array();
  zx_value render = u_get(props, "renderItem"), key = u_get(props, "keyExtractor");
  for (size_t i = 0; i < u_length(items); i++) {
    zx_value item = u_at(items, i), index = zxv_number(i);
    zx_value row = zxv_call1(render, zxv_record("item", item, "index", index));
    if (u_is_null(row)) {
      continue;
    }
    zx_value id = u_is_function(key) ? zxv_call2(key, item, index) : zxv_undefined();
    if (u_is_undefined(id) && u_is_object(item)) {
      id = u_get(item, "key");
    }
    if (u_is_undefined(id) && u_is_object(item)) {
      id = u_get(item, "id");
    }
    zx_value wrapper = view(zxv_record("children", row));
    u_set(wrapper, "key", zxv_to_string(u_is_undefined(id) ? index : id));
    u_push(rows, wrapper);
  }
  if (!u_length(items) && u_is_function(u_get(props, "ListEmptyComponent"))) {
    u_push(rows, u_read(props, "ListEmptyComponent"));
  }
  return scroll(props, rows);
}

#include "native_platform.h"
#include "native_registry.h"

static void zx_module_init(void) {
  zxv_types("./native.types.d.ts");
  make_root = zxv_import("./react.c", "react_native_root");
  wrap_component = zxv_import("./react.c", "react_component");
  zxv_export("AppRegistry", app_registry(), "AppRegistryStatic");
  zxv_export("renderApplication", zxv_callback(app_view),
             "(rootTag: number) => Element | null");
  zxv_export("View", zxv_callback(view), "(props: ViewProps) => Element");
  zxv_export("Text", zxv_callback(text), "(props: PressableProps) => Element");
  zxv_export("Pressable", zxv_callback(pressable),
             "(props: PressableProps) => Element");
  zxv_export("Button", zxv_callback(pressable), "(props: ButtonProps) => Element");
  zxv_export("TextInput", zxv_callback(text_input),
             "(props: TextInputProps) => Element");
  zxv_export("Switch", zxv_callback(toggle_input), "(props: SwitchProps) => Element");
  zxv_export("Image", zxv_callback(image), "(props: ImageProps) => Element");
  zxv_export("ScrollView", zxv_callback(scroll_view),
             "(props: ScrollViewProps) => Element");
  zxv_export("FlatList", zxv_callback(flat_list),
             "<T>(props: FlatListProps<T>) => Element");
  zxv_export("StyleSheet", stylesheet(), "StyleSheetStatic");
  zxv_export("Platform", platform(), "PlatformStatic");
  zxv_export("Dimensions", zxv_record("get", zxv_callback(dimensions)),
             "{get: (name: 'window' | 'screen') => ScaledSize}");
  zxv_export("useWindowDimensions", zxv_callback(window_size), "() => ScaledSize");
  zxv_export(
      "PixelRatio", pixel_ratio(),
      "{get: () => number; getFontScale: () => number; getPixelSizeForLayoutSize: "
      "(size: number) => number; roundToNearestPixel: (size: number) => number}");
  zxv_export("NativeModules", native_modules, "Record<string, any>");
  zxv_export("TurboModuleRegistry", registry(), "NativeModuleRegistry");
}
