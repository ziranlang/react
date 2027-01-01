#include "../ui/components.h"
#include "later.h"
#include "styles.h"

/* Styles are flattened left to right. Numeric React Native line heights are
 * device-independent lengths, unlike unitless line heights in DOM styles. */
static void merge(zx_value target, zx_value style) {
  if (zxv_is_array(style)) {
    for (size_t i = 0; i < (size_t)zxv_length(style); i++) {
      merge(target, u_at(style, i));
    }
  } else if (u_is_object(style)) {
    zx_value keys = zxv_keys(style);
    for (size_t i = 0; i < (size_t)zxv_length(keys); i++) {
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
static zx_value host_sync(zx_value op, zx_value args);
static zx_value window_sized(zx_value box);
static zx_value style_processors, processor_keys;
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
  processor_keys = zxv_array();
  u_set(sheet, "setStyleAttributePreprocessor", zxv_callback(set_processor));
  double density = scale();
  u_number(sheet, "hairlineWidth", fmax(1, floor(0.4 * density + 0.5)) / density);
  u_set(sheet, "absoluteFill", fill);
  u_set(sheet, "absoluteFillObject", fill);
  return sheet;
}

static zx_value android_host, ios_host;

#include "native_looks.h"
#include "native_styles.h"
#include "native_synthetic.h"
#include "native_access.h"

static int is_nothing(zx_value value) {
  return u_is_undefined(value) || u_is_null(value);
}

static int includes_number(zx_value numbers, double wanted) {
  for (size_t i = 0; i < u_length(numbers); i++) {
    if (u_at_number(numbers, i) == wanted) {
      return 1;
    }
  }
  return 0;
}

static zx_value content(zx_value props) {
  zx_value children = u_get(props, "children");
  return zxv_is_array(children) ? children : u_children(children);
}

static zx_value back_callback;
static zx_value text_content(zx_value props);
static zx_value color_css(zx_value input);

/* The base styles live in native.css. */
enum { BOX_OTHER, BOX_VIEW, BOX_TEXT, BOX_SCROLL, BOX_MODAL, BOX_FIELD };

static const char *const box_names[] = {
    NULL, "rn-view", "rn-text", "rn-view rn-scroll", "rn-view rn-modal", NULL};

static void add_class(zx_value out, const char *name) {
  zx_value names = u_get(out, "className");
  u_set(out, "className",
        zxv_is_string(names) ? u_suffix(u_suffix(names, " "), name) : zxv_string(name));
}

/* Which of a view and its contents a touch can reach. The prop wins over the style. */
static void touch_through(zx_value out, zx_value style, zx_value events) {
  if (!zxv_is_string(events)) {
    events = u_get(style, "pointerEvents");
  }
  if (u_is(events, "box-none") || u_is(events, "box-only")) {
    add_class(out, u_is(events, "box-none") ? "rn-box-none" : "rn-box-only");
    events = zxv_undefined();
  }
  if (zxv_is_string(events)) {
    u_set(style, "pointerEvents", events);
  } else {
    zxv_delete_property(style, zxv_string("pointerEvents"));
  }
}

/* The name of a view: `id` counts more than its older spelling. */
static zx_value view_id(zx_value props) {
  zx_value id = u_read(props, "id");
  return u_is_undefined(id) ? u_read(props, "nativeID") : id;
}

#include "native_font_scale.h"
#include "native_props.h"

/* Android moves the lines of a text to the middle or end of a higher box. */
static void place_text(zx_value style) {
  static const char *const places[][2] = {
      {"center", "center"}, {"middle", "center"}, {"bottom", "end"}};
  zx_value place = u_get(style, "verticalAlign");
  if (is_nothing(place)) {
    place = u_get(style, "textAlignVertical");
  }
  if (is_nothing(place)) {
    return;
  }
  zxv_delete_property(style, zxv_string("verticalAlign"));
  zxv_delete_property(style, zxv_string("textAlignVertical"));
  for (size_t i = 0; i < u_count(places); i++) {
    if (u_is(place, places[i][0])) {
      u_set(style, "alignContent", zxv_string(places[i][1]));
    }
  }
}

/* How Android breaks the lines of a text, and whether it leaves the room that the font
 * wants above and below. */
static void break_text(zx_value style, zx_value props) {
  zx_value room = u_get(style, "includeFontPadding"),
           way = u_read(props, "textBreakStrategy"),
           hyphens = u_read(props, "android_hyphenationFrequency"),
           mark = u_read(props, "ellipsizeMode");
  const int bare = zxv_equal(room, zxv_boolean(0)), simple = u_is(way, "simple"),
            some = u_is(hyphens, "normal"), all = u_is(hyphens, "full"),
            head = u_is(mark, "head"), middle = u_is(mark, "middle");
  zxv_delete_property(style, zxv_string("includeFontPadding"));
  if (bare || simple || some || all || head || middle) {
    zx_value text = zxv_string("on");
    text = bare ? u_suffix(text, " bare") : text;
    text = simple ? u_suffix(text, " simple") : text;
    text = some  ? u_suffix(text, " hyphens")
           : all ? u_suffix(text, " all-hyphens")
                 : text;
    text = head ? u_suffix(text, " head") : middle ? u_suffix(text, " middle") : text;
    u_set(style, "ZxParagraph", text);
  }
}

/* React Native's name for the CSS property `direction`. "auto" is the usual way. */
static void direct_text(zx_value style) {
  zx_value way = u_get(style, "writingDirection");
  if (u_is_undefined(way)) {
    return;
  }
  zxv_delete_property(style, zxv_string("writingDirection"));
  if (u_is(way, "ltr") || u_is(way, "rtl")) {
    u_set(style, "direction", way);
  }
}

/* Images pass their own flattened style. Other views only need a private
 * object when they have declarations to process or add. */
static zx_value box_style(zx_value out, zx_value props, int box, zx_value style) {
  if (u_is_undefined(style)) {
    zx_value input = u_read(props, "style");
    if (!is_nothing(input)) {
      style = zxv_object();
      merge(style, input);
    }
  }
  zx_value events = u_read(props, "pointerEvents");
  int text = box == BOX_TEXT || box == BOX_FIELD;
  int pointer = zxv_is_string(events);
  if (!u_is_undefined(style) || text || pointer || zxv_length(processor_keys)) {
    if (u_is_undefined(style)) {
      style = zxv_object();
    }
    /* An explicit undefined still needs removing from the flattened keys. */
    if (pointer || zxv_property_has(style, zxv_string("pointerEvents"))) {
      touch_through(out, style, events);
    }
    if (text) {
      scale_text(out, style, props);
      begin_text(style);
      direct_text(style);
    }
    if (box == BOX_TEXT) {
      place_text(style);
      break_text(style, props);
    }
    if (u_is(u_read(props, "textBreakStrategy"), "balanced")) {
      u_set(style, "textWrapStyle", zxv_string("balance"));
    }
    if (text || box == BOX_OTHER) {
      /* On Android only plain views have a back. */
      look_take(style, "backfaceVisibility");
    }
    native_style(style);
  }
  /* The color prop overrides the processed background. */
  if (!u_is_undefined(u_get(props, "color"))) {
    if (u_is_undefined(style)) {
      style = zxv_object();
    }
    u_set(style, "backgroundColor", u_read(props, "color"));
  }
  if (u_is_undefined(style)) {
    return zxv_undefined();
  }
  zx_value keys = zxv_keys(style);
  return zxv_length(keys) ? ranked_style_text(style, keys) : zxv_undefined();
}

static zx_value styled_attributes(zx_value props, int box, zx_value style) {
  zx_value out = zxv_object();
  if (u_is_function(back_callback)) {
    u_set(out, "onKeyDown", back_callback);
  }
  zx_value id = view_id(props);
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
  zx_value place = u_get(props, "placeHandler");
  if (u_is_function(place)) {
    u_set(out, "onLayout", place);
    if (zxv_is_string(u_get(props, "layoutDetail"))) {
      u_set(out, "layoutDetail", u_get(props, "layoutDetail"));
    }
  }
  int access_groups = attach_listeners(out, props, box);
  /* className is a ZX extension. The app's stylesheet then decides the look, and
   * the element brings nothing but the column of a view. */
  zx_value names = u_get(props, "className"), column = zxv_undefined();
  if (!u_is_undefined(names)) {
    u_set(out, "className", names);
    if (box == BOX_VIEW || box == BOX_MODAL) {
      column = zxv_string("display:flex;flex-direction:column;flex-shrink:0;");
    }
  } else if (box_names[box]) {
    u_set(out, "className", zxv_string(box_names[box]));
  }
  if (access_groups) {
    access_props(out, props, access_groups);
  }
  /* A tab index overrides focusable. Keep a negative index on fields and
   * buttons too, since they otherwise participate in keyboard traversal. */
  zx_value tab = u_read(props, "tabIndex"), focusable = u_read(props, "focusable");
  if (zxv_is_number(tab)) {
    u_number(out, "tabIndex", u_value_number(tab) == 0 ? 0 : -1);
  } else if (zxv_equal(focusable, zxv_boolean(1)) ||
             zxv_equal(focusable, zxv_boolean(0))) {
    u_number(out, "tabIndex", zxv_truth(focusable) ? 0 : -1);
  }
  if (zxv_equal(u_read(props, "hasTVPreferredFocus"), zxv_boolean(1))) {
    /* As setTVPreferredFocus of Android's ReactViewManager. */
    u_number(out, "tabIndex", 0);
    u_set(out, "autoFocus", zxv_boolean(1));
  }
  zx_value text = box_style(out, props, box, style);
  if (!u_is_undefined(column)) {
    text = u_is_undefined(text) ? column : zxv_concat(column, text);
  }
  zx_value stuck = u_get(props, "stuck");
  if (zxv_is_number(stuck)) {
    /* A sticky header stays at the top until the next one pushes it away. */
    u_set(out, "stickyPushed", stuck);
    zx_value sticky = zxv_string("position:sticky;top:0;z-index:10;");
    text = u_is_undefined(text) ? sticky : zxv_concat(text, sticky);
  }
  if (!u_is_undefined(text)) {
    u_set(out, "style", text);
  }
  return out;
}

static zx_value attributes(zx_value props, int box) {
  return styled_attributes(props, box, zxv_undefined());
}

static void add_style(zx_value attrs, zx_value style) {
  zx_value previous = u_get(attrs, "style"), text = style_text(style);
  u_set(attrs, "style", u_is_undefined(previous) ? text : zxv_concat(previous, text));
}

/* The box of a view. Its look comes from native.css unless it has a class of its own;
 * then Yoga's rules for positioned children apply, too, and lists count from their
 * start. That stands beside the attributes, where neither those nor CSS of an app
 * reach. */
static zx_value native_box(const char *tag, zx_value attrs, zx_value children) {
  zx_value box = u_element(zxv_string(tag), attrs, children);
  zx_value names = u_get(attrs, "className");
  if (zxv_is_string(names) && zxv_starts_with(names, zxv_string("rn-view"))) {
    u_set(box, "yoga", zxv_boolean(1));
  }
  return box;
}

static zx_value rippled(zx_value out, zx_value props, zx_value children);

static zx_value view(zx_value props) {
  zx_value out = attributes(props, BOX_VIEW);
  return native_box("div", out, rippled(out, props, content(props)));
}

static zx_value responder_told(zx_value packet, const char *name);

/* Keep the host click modifiers on both direct and captured desktop presses. */
static void press_modifiers(zx_value event, zx_value source) {
  if (zxv_truth(u_get(source, "ctrlKey"))) {
    u_set(event, "ctrlKey", zxv_boolean(1));
  }
  if (zxv_truth(u_get(source, "shiftKey"))) {
    u_set(event, "shiftKey", zxv_boolean(1));
  }
}

static zx_value press(zx_value fn, zx_value args) {
  if (press_lost) {
    return zxv_undefined();
  }
  zx_value source = u_at(args, 0), event = zxv_object();
  if (u_is_object(source)) {
    press_modifiers(event, source);
    u_set(event, "pageX", u_get(source, "clientX"));
    u_set(event, "pageY", u_get(source, "clientY"));
    u_set(event, "locationX", u_get(source, "offsetX"));
    u_set(event, "locationY", u_get(source, "offsetY"));
  }
  u_number(event, "timestamp", zxv_now());
  return zxv_call1(fn,
                   responder_told(zxv_record("nativeEvent", event, "source", source),
                                  "onResponderRelease"));
}

static void touch_sound(zx_value config);

/* As on Android, a finger or mouse makes a sound and a key does not. A click by a key
 * has no detail. */
static zx_value loud_press(zx_value props, zx_value args) {
  zx_value source = u_at(args, 0);
  if (!press_lost && u_is_object(source) && u_num(source, "detail") > 0) {
    touch_sound(props);
  }
  return press(u_get(props, "onPress"), args);
}

static void press_handlers(zx_value out, zx_value props) {
  int disabled = zxv_truth(u_read(props, "disabled"));
  if (disabled) {
    u_set(out, "disabled", zxv_boolean(1));
    return;
  }
  u_set(out, "onResponder", zxv_bind(press_responds, props));
  if (u_is_function(u_get(out, "onPointerDown"))) {
    /* The finger of a view that answers to contacts; here a click has to arrive. */
    zxv_delete_property(out, zxv_string("onPointerDown"));
  }
  /* Press-in and press-out require capture. Only the mounted owner dispatches
   * those events. Keyboard and secondary clicks still reach these actions. */
  zx_value hold = u_get(props, "onLongPress"), click = u_get(props, "onPress");
  if (u_is_function(hold)) {
    u_set(out, "onContextMenu", zxv_bind(press, hold));
  }
  click_handlers(out, props,
                 u_is_function(click) ? zxv_bind(loud_press, props) : zxv_undefined(),
                 1);
}

/* A text answers to presses once it has one of these. */
static int text_presses(zx_value props) {
  return !zxv_truth(u_read(props, "disabled")) &&
         (u_is_function(u_get(props, "onPress")) ||
          u_is_function(u_get(props, "onLongPress")) ||
          u_is_function(u_get(props, "onStartShouldSetResponder")));
}

/* Whether a text can be selected: its style decides before the property. */
static int text_selects(zx_value props) {
  zx_value style = zxv_object();
  merge(style, u_read(props, "style"));
  zx_value chosen = u_get(style, "userSelect");
  return zxv_is_string(chosen) ? !u_is(chosen, "none")
                               : zxv_truth(u_read(props, "selectable"));
}

static zx_value color_css(zx_value input);

static void selected_color(zx_value out, zx_value props) {
  zx_value color = color_css(u_read(props, "selectionColor"));
  if (zxv_is_string(color)) {
    u_set(out, "selectionColor", color);
  }
}

/* The size to which adjustsFontSizeToFit may go down. */
static double smallest_text(zx_value props) {
  enum { LEAST = 4, USUAL = 14 };

  zx_value part = u_read(props, "minimumFontScale"),
           style = flatten(u_read(props, "style")),
           size = u_is_object(style) ? u_get(style, "fontSize") : zxv_undefined();
  if (!zxv_is_number(part)) {
    return LEAST;
  }
  return fmax(1, u_value_number(part) *
                     (zxv_is_number(size) ? u_value_number(size) : USUAL) *
                     font_scale());
}

static zx_value text_box(zx_value props) {
  zx_value out = attributes(props, BOX_TEXT);
  double lines = u_num(props, "numberOfLines");
  int fits = zxv_truth(u_read(props, "adjustsFontSizeToFit"));
  if (fits) {
    u_number(out, "textFit", smallest_text(props));
  }
  if (lines >= 1) {
    zx_value clamp = zxv_to_string(zxv_number(lines));
    if (u_is(u_read(props, "ellipsizeMode"), "clip")) {
      clamp = u_suffix(clamp, " no-ellipsis");
    }
    add_style(out, zxv_record("overflow", zxv_string("hidden"), "lineClamp", clamp));
  }
  selected_color(out, props);
  if (text_selects(props)) {
    /* A selection stays in its own text, as in an Android text view. */
    add_style(out, zxv_record("userSelect", zxv_string("contain")));
  }
  if (text_presses(props) && u_is_undefined(u_get(out, "role"))) {
    u_set(out, "role", zxv_string("link"));
  }
  return u_element(zxv_string("span"), out, text_content(props));
}

static zx_value captured_text;

static zx_value text(zx_value props) {
  const char *more[] = {"onLongPress",        "onPressIn",
                        "onPressOut",         "onStartShouldSetResponder",
                        "onResponderGrant",   "onResponderMove",
                        "onResponderRelease", "onResponderTerminate"};
  if (text_presses(props)) {
    if (!is_nothing(u_read(props, "pressRetentionOffset"))) {
      return zxv_call1(captured_text, props);
    }
    for (size_t i = 0; i < u_count(more); i++) {
      if (u_is_function(u_get(props, more[i]))) {
        return zxv_call1(captured_text, props);
      }
    }
  }
  zx_value node = text_box(props);
  if (text_presses(props) || zxv_truth(u_read(props, "disabled"))) {
    press_handlers(u_get(node, "props"), props);
  }
  if (text_presses(props)) {
    u_set(u_get(node, "props"), "onResponder", zxv_bind(text_responds, props));
  }
  return node;
}

/* Return and Space press the focused view, as they do for a platform button. */
static zx_value press_key(zx_value binding, zx_value args) {
  zx_value attrs = u_at(binding, 0), prior = u_at(binding, 1);
  zx_value event = u_at(args, 0), key = u_get(event, "key"),
           click = u_get(attrs, "onClick");
  if ((u_is(key, "Enter") || u_is(key, " ")) && u_is_function(click)) {
    u_set(event, "element", attrs);
    zxv_call1(click, event);
    return zxv_boolean(1);
  }
  return u_is_function(prior) ? zxv_call1(prior, event) : zxv_boolean(0);
}

/* A press surface is an ordinary view. A button element would impose its own
 * text layout on the children. */
static zx_value press_surface(zx_value attrs, zx_value props, zx_value children) {
  if (zxv_truth(u_get(attrs, "disabled"))) {
    u_set(attrs, "aria-disabled", zxv_boolean(1));
  } else if (!zxv_equal(u_get(attrs, "tabIndex"), zxv_number(-1))) {
    u_number(attrs, "tabIndex", 0);
    u_set(attrs, "onKeyDown",
          zxv_bind(press_key, zxv_list(attrs, u_get(attrs, "onKeyDown"))));
  }
  return native_box("div", attrs, children);
}

static zx_value button(zx_value props) {
  zx_value out = attributes(props, BOX_OTHER);
  press_handlers(out, props);
  zx_value title = u_get(props, "title");
  return u_element(zxv_string("button"), out,
                   u_is_undefined(title) ? content(props) : u_children(title));
}

/* An event of the field or switch that STATE belongs to. */
static zx_value field_event(zx_value state, const char *name, zx_value payload,
                            int mode) {
  zx_value event = target_event(zxv_string(name), payload, mode),
           view = u_get(state, "view");
  event_views(event, view, view);
  return event;
}

static zx_value input_event(zx_value state, zx_value args) {
  zx_value props = u_get(state, "props"), value = u_at(args, 0);
  int toggle = u_is(u_get(state, "key"), "value");
  u_set(state, "last", value);
  zx_value change = u_get(props, "onChange");
  if (u_is_function(change)) {
    zx_value event = zxv_object();
    zxv_set(event, u_get(state, "key"), value);
    zxv_call1(change, field_event(state, "onChange", event, EVENT_PHASED));
  }
  zx_value set = toggle ? u_get(props, "onValueChange") : u_get(props, "onChangeText");
  return u_is_function(set) ? zxv_call1(set, value) : zxv_undefined();
}

static void text_event(zx_value state, const char *name, zx_value text) {
  zx_value handler = u_get(u_get(state, "props"), name);
  if (u_is_function(handler)) {
    zxv_call1(handler,
              field_event(state, name, zxv_record("text", text), EVENT_PHASED));
  }
}

enum { RETURN_NEWLINE, RETURN_SUBMIT, RETURN_BLUR };

/* What Return does in a field, by React Native's rules. */
static int return_key(zx_value props, int multiline) {
  zx_value behavior = u_read(props, "submitBehavior"),
           blur = u_read(props, "blurOnSubmit");
  if (zxv_is_string(behavior)) {
    return u_is(behavior, "submit")                 ? RETURN_SUBMIT
           : multiline && u_is(behavior, "newline") ? RETURN_NEWLINE
                                                    : RETURN_BLUR;
  }
  if (multiline) {
    return zxv_equal(blur, zxv_boolean(1)) ? RETURN_BLUR : RETURN_NEWLINE;
  }
  return zxv_equal(blur, zxv_boolean(0)) ? RETURN_SUBMIT : RETURN_BLUR;
}

static int is_multiline(zx_value props) {
  return zxv_truth(u_read(props, "multiline")) &&
         !zxv_truth(u_read(props, "secureTextEntry"));
}

/* The focus goes away first: a handler often gives it to the next field. */
static zx_value field_key(zx_value state, zx_value args) {
  zx_value props = u_get(state, "props"), key = u_get(u_at(args, 0), "key"),
           press = u_get(props, "onKeyPress");
  if (move_focus(props, u_at(args, 0))) {
    return zxv_boolean(1);
  }
  int typed = u_is(key, "Enter") || u_is(key, "Backspace") ||
              (zxv_length(key) == 1 && !zxv_truth(u_get(u_at(args, 0), "ctrlKey")));
  if (typed && u_is_function(press)) {
    zxv_call1(press,
              field_event(state, "onKeyPress", zxv_record("key", key), EVENT_PHASED));
  }
  int action = return_key(props, is_multiline(props));
  if (!u_is(key, "Enter") || action == RETURN_NEWLINE) {
    return zxv_boolean(0);
  }
  if (action == RETURN_BLUR) {
    zxv_focus(zxv_string(""));
  }
  text_event(state, "onSubmitEditing", u_get(state, "last"));
  return zxv_boolean(1);
}

/* Imperative focus changes are visible before the host sends its event. */
static zx_value focused_input;

static void set_input_focus(zx_value state, int focused) {
  if (focused) {
    if (u_is_object(focused_input) && !zxv_equal(focused_input, state)) {
      u_set(focused_input, "focused", zxv_boolean(0));
    }
    focused_input = state;
  } else if (zxv_equal(focused_input, state)) {
    focused_input = zxv_undefined();
  }
  u_set(state, "focused", zxv_boolean(focused));
}

static void field_focus_event(zx_value state, zx_value text, int focused) {
  const char *type = focused ? "onFocus" : "onBlur";
  zx_value props = u_get(state, "props"), name = zxv_string(type);
  zx_value event = field_event(state, type, zxv_record("text", text), EVENT_PHASED);
  notify_target(zxv_get(props, u_suffix(name, "Capture")), event);
  set_input_focus(state, focused);
  notify_target(zxv_get(props, name), event);
}

static zx_value field_focused(zx_value state, zx_value args) {
  field_focus_event(state, u_at(args, 0), 1);
  return zxv_undefined();
}

/* Android tells about the lost focus first and then about the finished text. */
static zx_value field_blurred(zx_value state, zx_value args) {
  field_focus_event(state, u_at(args, 0), 0);
  text_event(state, "onEndEditing", u_at(args, 0));
  return zxv_undefined();
}

static zx_value state_hook;

static zx_value use_pressability(zx_value config);

#include "native_fields.h"

static void field_underline(zx_value out, zx_value props);

static zx_value text_input(zx_value props) {
  zx_value out = attributes(props, BOX_FIELD), first = u_read(props, "defaultValue");
  if (u_is_undefined(first)) {
    first = zxv_string("");
  }
  /* Without a value the field keeps its own text, also when it is drawn again. */
  zx_value state = u_at(
      zxv_call1(state_hook, zxv_record("key", zxv_string("text"), "last", first)), 0);
  u_set(state, "props", props);
  u_set(state, "view", out);
  u_set(state, "redraw", u_at(zxv_call1(state_hook, zxv_number(0)), 1));
  if (u_is_object(u_get(props, "fieldHandle"))) {
    u_set(u_get(props, "fieldHandle"), "_field", state);
    u_set(state, "handle", u_get(props, "fieldHandle"));
  }
  field_text(out, props, state, field_children(props, state, first));
  field_selection(out, props, state);
  if (u_is_function(u_get(props, "onSelectionChange")) ||
      u_is_object(u_read(props, "selection"))) {
    u_set(out, "onSelectionChange", zxv_bind(selection_changed, state));
  }
  field_presses(out, props);
  field_props(out, props);
  field_underline(out, props);
  u_set(out, "placeholder", u_get(props, "placeholder"));
  zx_value names = u_get(out, "className");
  if (!zxv_is_string(names)) {
    names = zxv_string("rn-field");
    u_set(out, "className", names);
  }
  zx_value placeholder = color_css(u_read(props, "placeholderTextColor"));
  if (!u_is_undefined(placeholder) && !u_is_null(placeholder)) {
    u_set(out, "className", u_suffix(names, " rn-input"));
    add_style(out, zxv_record("--rn-placeholder-color", placeholder));
  }
  if (zxv_truth(u_read(props, "secureTextEntry"))) {
    u_set(out, "type", zxv_string("password"));
  }
  u_set(out, "onInput", zxv_bind(field_input, state));
  u_set(out, "onFocus", zxv_bind(field_focused, state));
  u_set(out, "onBlur", zxv_bind(field_blurred, state));
  u_set(out, "onKeyDown", zxv_bind(field_key, state));
  return u_element(zxv_string(is_multiline(props) ? "textarea" : "input"), out,
                   zxv_array());
}

#include "native_assets.h"

/* The first of NAMES that STYLE sets, as CSS text. */
static zx_value image_side(zx_value style, const char *const names[4]) {
  for (int i = 0; i < 4 && names[i]; i++) {
    zx_value value = u_get(style, names[i]);
    if (zxv_is_number(value)) {
      return zxv_concat(zxv_to_string(value), zxv_string("px"));
    }
    if (zxv_is_string(value) && !u_is(value, "auto")) {
      return value;
    }
  }
  return zxv_undefined();
}

/* CSS never stretches a picture between two insets, but React Native does. */
static void stretch_image(zx_value style) {
  static const char *const sides[4][4] = {{"left", "start", "insetInline", "inset"},
                                          {"right", "end", "insetInline", "inset"},
                                          {"top", "insetBlock", "inset"},
                                          {"bottom", "insetBlock", "inset"}};
  if (!u_is(u_get(style, "position"), "absolute")) {
    return;
  }
  for (int i = 0; i < 2; i++) {
    zx_value size = i ? zxv_string("height") : zxv_string("width");
    /* Gallery thumbnails already have both dimensions. Only convert insets
     * to CSS for an axis that still needs a size. */
    if (!u_is_undefined(zxv_get(style, size))) {
      continue;
    }
    zx_value first = image_side(style, sides[2 * i]);
    if (u_is_undefined(first)) {
      continue;
    }
    zx_value last = image_side(style, sides[2 * i + 1]);
    if (!u_is_undefined(last)) {
      zx_value text = zxv_concat(zxv_string("calc(100% - "), first);
      text = zxv_concat(zxv_concat(text, zxv_string(" - ")), last);
      zxv_set(style, size, zxv_concat(text, zxv_string(")")));
    }
  }
}

/* A size that the source or the props name counts unless the style has its own. */
static void image_dimension(zx_value style, zx_value source, zx_value props,
                            zx_value size) {
  zx_value value = u_is_object(source) ? zxv_get(source, size) : zxv_undefined();
  if (!zxv_is_number(value)) {
    value = u_eval(zxv_get(props, size));
  }
  if (u_is_undefined(zxv_get(style, size)) && !u_is_undefined(value)) {
    zxv_set(style, size, value);
  }
}

/* The one of several sources whose size is nearest to the size of the image. */
static zx_value nearest_source(zx_value sources, zx_value style) {
  zx_value best = u_at(sources, 0);
  double wanted = u_is_object(style) ? u_num(style, "width") * u_num(style, "height") *
                                           scale() * scale()
                                     : 0,
         least = INFINITY;
  for (size_t i = 0; u_length(sources) > 1 && i < u_length(sources); i++) {
    zx_value source = u_at(sources, i), density = u_get(source, "scale");
    double own = zxv_is_number(density) ? u_value_number(density) : 1,
           area = u_num(source, "width") * u_num(source, "height") * own * own,
           distance =
               wanted > 0 && area > 0 ? fabs(1 - area / wanted) : fabs(own - scale());
    if (distance < least) {
      least = distance;
      best = source;
    }
  }
  return best;
}

#include "native_image_sources.h"

static zx_value image_source(zx_value props) {
  zx_value address = u_read(props, "src"), set = u_read(props, "srcSet"),
           source = zxv_is_string(set) ? image_candidates(props, set, address)
                    : zxv_is_string(address)
                        ? zxv_record("uri", address)
                        : numbered_resource(u_read(props, "source"));
  int array_source = zxv_is_array(source) && !zxv_is_string(set);
  if (zxv_is_array(source)) {
    source = nearest_source(source, flatten(u_read(props, "style")));
  }
  if (zxv_is_number(source)) {
    source = get_asset(source);
    if (!u_is_object(source)) {
      zxv_throw(zxv_error(zxv_string("Unregistered image asset")));
    }
  }
  return array_source ? source : image_headers(props, source);
}

/* The file of the app or the picture of a service that a source stands for, or
 * undefined. */
static zx_value image_resource(zx_value source) {
  if (!u_is_object(source)) {
    return zxv_undefined();
  }
  return zxv_is_number(u_get(source, "__ziranResource")) ||
                 zxv_is_number(u_get(source, "__ziranImage"))
             ? source
             : react_resource(u_get(source, "uri"));
}

/* The milliseconds in which a picture appears that wasn't there with its place. As on
 * Android, files of the app don't fade by themselves. */
static double image_fade(zx_value props, zx_value picture) {
  enum { REMOTE_FADE = 300 };

  zx_value fade = u_read(props, "fadeDuration");
  return zxv_is_number(fade) && u_value_number(fade) >= 0 ? u_value_number(fade)
         : u_is_object(picture) && zxv_is_number(u_get(picture, "__ziranResource"))
             ? 0
             : REMOTE_FADE;
}

static int waits_for_image(zx_value props) {
  return u_is_function(u_get(props, "onLoadStart")) ||
         u_is_function(u_get(props, "onLoad")) ||
         u_is_function(u_get(props, "onLoadEnd"));
}

static zx_value image_loader;

static void require(int holds, const char *message);

static zx_value image(zx_value props) {
  require(
      is_nothing(u_get(props, "children")),
      "The <Image> component cannot contain children. If you want to render content "
      "on top of the image, consider using the <ImageBackground> component or "
      "absolute positioning.");
  require(
      is_nothing(u_get(props, "defaultSource")) ||
          is_nothing(u_get(props, "loadingIndicatorSource")),
      "The <Image> component cannot have defaultSource and loadingIndicatorSource at "
      "the same time. Please use either defaultSource or loadingIndicatorSource.");
  zx_value source = image_source(props), resource = image_resource(source),
           shown = u_get(props, "shown");
  int own = u_is_object(resource);
  if (u_is_undefined(shown) &&
      (own ? waits_for_image(props)
           : u_is_object(source) && zxv_is_string(u_get(source, "uri")))) {
    return zxv_call1(image_loader, props);
  }
  zx_value style = zxv_object();
  merge(style, u_read(props, "style"));
  zx_value mode = u_read(props, "resizeMode");
  if (u_is_undefined(mode)) {
    mode = u_get(style, "resizeMode");
  }
  zx_value fit = u_get(style, "objectFit");
  if (u_is(fit, "scale-down")) {
    /* React Native maps scale-down to the contain resize mode. */
    u_set(style, "objectFit", zxv_string("contain"));
  } else if (u_is_undefined(fit)) {
    u_set(style, "objectFit",
          u_is(mode, "contain")   ? zxv_string("contain")
          : u_is(mode, "stretch") ? zxv_string("fill")
                                  : zxv_string("cover"));
  }
  image_dimension(style, source, props, zxv_string("width"));
  image_dimension(style, source, props, zxv_string("height"));
  stretch_image(style);
  /* A tint paints the opaque parts of the picture in the text color, which can be half
   * transparent. A picture has no text of its own. */
  zx_value tint = color_css(u_get(style, "tintColor"));
  if (is_nothing(tint)) {
    tint = color_css(u_read(props, "tintColor"));
  }
  if (zxv_is_string(tint)) {
    u_set(style, "color", tint);
  }
  zx_value out = styled_attributes(props, BOX_OTHER, style);
  /* A file of the app keeps its own size, which only its picture tells. */
  if (!own) {
    zx_value names = u_get(out, "className");
    u_set(out, "className",
          zxv_is_string(names) ? u_suffix(names, " rn-picture")
                               : zxv_string("rn-picture"));
  }
  zx_value picture = own ? resource : shown, alt = u_read(props, "alt"),
           fades = u_get(props, "fades");
  if (zxv_is_number(fades) && u_value_number(fades) > 0) {
    add_style(out, zxv_record("animation", u_suffix(zxv_concat(zxv_string("rn-appear "),
                                                               zxv_to_string(fades)),
                                                    "ms")));
  }
  if (zxv_is_string(alt)) {
    u_set(out, "accessible", zxv_boolean(1));
    if (u_is_undefined(u_get(out, "aria-label"))) {
      u_set(out, "aria-label", alt);
    }
  }
  zx_value blur = u_read(props, "blurRadius");
  if (zxv_is_number(blur)) {
    u_set(out, "imageBlur", blur);
  }
  if (!u_is_object(picture)) {
    /* Until there is a picture, the box shows its background and border. It is a
     * picture for a screen reader all the same. */
    if (u_is_undefined(u_get(out, "role"))) {
      u_set(out, "role", zxv_string("img"));
    }
    return u_element(zxv_string("div"), out, zxv_array());
  }
  u_set(out, "src", picture);
  if (zxv_is_string(tint)) {
    u_set(out, "imageColor", zxv_string("currentColor"));
  }
  if (!zxv_is_number(fades)) {
    u_number(out, "fadeDuration", image_fade(props, picture));
  }
  return u_element(zxv_string("img"), out, zxv_array());
}

static zx_value require_component(zx_value name);

static zx_value image_background(zx_value props) {
  zx_value style = zxv_record("position", zxv_string("absolute"), "top", zxv_number(0),
                              "left", zxv_number(0), "width", zxv_string("100%"),
                              "height", zxv_string("100%"));
  merge(style, u_read(props, "imageStyle"));
  /* The picture gets every property. The box around it only has the style, and
   * whether the screen reader looks inside. */
  zx_value picture = zxv_object();
  merge(picture, props);
  u_set(picture, "style", style);
  u_set(picture, "key", zxv_undefined());
  u_set(picture, "ref", u_get(props, "imageRef"));
  zxv_delete_property(picture, zxv_string("children"));
  /* The box decides the size of the picture. */
  zxv_delete_property(picture, zxv_string("width"));
  zxv_delete_property(picture, zxv_string("height"));
  zx_value backdrop =
      u_element(require_component(zxv_string("RCTImageView")), picture, zxv_array());
  zx_value children = content(props), layers = zxv_list(backdrop);
  for (size_t i = 0; i < u_length(children); i++) {
    u_push(layers, u_at(children, i));
  }
  zx_value outer = zxv_record("position", zxv_string("relative"));
  merge(outer, u_read(props, "style"));
  zx_value wrapper = zxv_record("style", outer, "key", u_get(props, "key"),
                                "importantForAccessibility",
                                u_get(props, "importantForAccessibility"));
  /* The reference of the program is the box, which keeps one even without a program's.
   */
  zx_value ref = u_get(props, "ref");
  u_set(wrapper, "ref", is_nothing(ref) ? zxv_object() : ref);
  return u_element(require_component(zxv_string("RCTView")), wrapper, layers);
}

#include "native_scroll.h"

static zx_value scroll_reported(zx_value handler, zx_value source) {
  zx_value report = scroll_event(u_get(source, "currentTarget"));
  return zxv_boolean(notify_target(
      handler,
      event_from(target_event(zxv_string("onScroll"), report, EVENT_DIRECT), source)));
}

static zx_value view_scrolled(zx_value handler, zx_value args) {
  return scroll_reported(handler, u_at(args, 0));
}

static zx_value placed_content(int horizontal, zx_value children);
static zx_value around_views(zx_value props, zx_value children);

static zx_value scroll_element(zx_value props, zx_value children, zx_value extra) {
  int horizontal = zxv_truth(u_read(props, "horizontal"));
  /* After the sticky headers were found among the children themselves. */
  children = placed_content(horizontal, around_views(props, children));
  zx_value out = attributes(props, BOX_SCROLL);
  add_style(out, zxv_record("overflowX", zxv_string(horizontal ? "auto" : "hidden"),
                            "overflowY", zxv_string(horizontal ? "hidden" : "auto")));
  if (zxv_equal(u_read(props, horizontal ? "showsHorizontalScrollIndicator"
                                         : "showsVerticalScrollIndicator"),
                zxv_boolean(0))) {
    add_style(out, zxv_record("scrollbarWidth", zxv_string("none")));
  }
  scroll_motion(out, props);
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
  zx_value placed = u_get(out, "contentPlaced");
  zxv_delete_property(out, zxv_string("contentPlaced"));
  zx_value resized = u_get(props, "onContentSizeChange"), container;
  zx_value ref = u_get(props, "innerViewRef");
  int watch = u_is_function(resized) && u_is_undefined(placed);
  if (watch || u_is_function(ref) || u_is_object(ref)) {
    zx_value config = zxv_record("style", inner, "ref", ref, "placeHandler", placed);
    if (watch) {
      u_set(config, "onLayout", zxv_bind(content_resized, resized));
    }
    container = u_element(require_component(zxv_string("RCTView")), config, children);
  } else {
    container =
        view(zxv_record("style", inner, "children", children, "placeHandler", placed));
  }
  zx_value parts = u_children(container),
           rest = color_css(u_read(props, "endFillColor"));
  if (zxv_is_string(rest)) {
    /* Android paints what lies past the end of short contents. */
    u_push(parts,
           u_element(zxv_string("div"),
                     zxv_record("aria-hidden", zxv_boolean(1), "style",
                                u_suffix(zxv_concat(zxv_string("flex:1 1 0px;"
                                                               "background-color:"),
                                                    rest),
                                         ";")),
                     zxv_array()));
  }
  return native_box("div", out, parts);
}

static zx_value scroll(zx_value props, zx_value children) {
  return scroll_element(props, children, zxv_undefined());
}

static zx_value clone_element;

#include "native_sticky.h"

/* The headers of a scroll view that stay in sight are views around the children with
 * these indices, and take over their styles. */
static void sticky_children(zx_value out, zx_value children, zx_value indices,
                            zx_value stuck, zx_value sticky) {
  for (size_t i = 0; i < u_length(children); i++) {
    zx_value child = u_eval(u_at(children, i));
    if (zxv_is_array(child)) {
      sticky_children(out, child, indices, stuck, sticky);
      continue;
    }
    if (is_nothing(child) || zxv_equal(child, zxv_boolean(0)) ||
        zxv_equal(child, zxv_boolean(1))) {
      continue;
    }
    int sticks = u_is_object(child) && includes_number(indices, u_length(out));
    if (sticks && u_is_object(sticky)) {
      child = sticky_header(sticky, (double)u_length(out), child, zxv_undefined());
    } else if (sticks) {
      zx_value own = u_get(child, "props"), key = u_get(child, "key"),
               fill = zxv_record("style", zxv_record("flex", zxv_number(1)));
      zx_value header = zxv_record(
          "stuck", stuck, "style",
          u_is_object(own) ? u_get(own, "style") : zxv_undefined(), "children",
          zxv_call3(clone_element, child, fill, zxv_undefined()));
      child = view(header);
      u_set(child, "key", key);
    }
    u_push(out, child);
  }
}

/* A component around the scroll view of a list may want to hear of a scroll, too. */
static zx_value both_scrolled(zx_value handlers, zx_value args) {
  zx_value own = zxv_call(u_at(handlers, 0), args);
  return zxv_boolean(zxv_truth(view_scrolled(u_at(handlers, 1), args)) ||
                     zxv_truth(own));
}

/* A list has its rows, their headers and its own listeners ready. */
static zx_value list_scroll_view(zx_value props, zx_value list) {
  zx_value extra = zxv_object(), told = u_get(props, "onScroll");
  if (u_is_object(u_get(props, "refreshMouse"))) {
    merge(extra, u_get(props, "refreshMouse"));
  }
  merge(extra, u_get(list, "extra"));
  if (u_is_function(told) && !zxv_equal(told, u_get(list, "told"))) {
    u_set(extra, "onScroll",
          zxv_bind(both_scrolled, zxv_list(u_get(extra, "onScroll"), told)));
  }
  return scroll_element(props, u_get(props, "children"), extra);
}

static zx_value sticky_scroll_event(zx_value binding, zx_value args) {
  zx_value handler = u_at(binding, 1), updates = zxv_call0(react_updates),
           used =
               u_is_function(handler) ? view_scrolled(handler, args) : zxv_boolean(0);
  sticky_scrolled(u_at(binding, 0), u_at(args, 0));
  return zxv_boolean(zxv_truth(used) || !zxv_equal(updates, zxv_call0(react_updates)));
}

static zx_value sticky_size_event(zx_value sticky, zx_value args) {
  zx_value updates = zxv_call0(react_updates);
  sticky_resized(sticky, u_at(args, 0));
  return zxv_boolean(!zxv_equal(updates, zxv_call0(react_updates)));
}

/* A scroll view with a header component of its own keeps what the headers share. */
static zx_value sticky_scroll;

static zx_value sticky_drawn(zx_value tick, zx_value args) {
  (void)args;
  zxv_call1(u_at(tick, 1), zxv_number(u_value_number(u_at(tick, 0)) + 1));
  return zxv_undefined();
}

static zx_value scroll_view(zx_value props);
static zx_value gesture_ref;

static zx_value sticky_view(zx_value props) {
  zx_value ref = zxv_call1(gesture_ref, zxv_null()),
           tick = zxv_call1(state_hook, zxv_number(0)), sticky = u_get(ref, "current"),
           own = zxv_object();
  if (u_is_null(sticky)) {
    sticky = sticky_new(zxv_undefined());
    u_set(ref, "current", sticky);
  }
  u_set(sticky, "redraw", zxv_bind(sticky_drawn, tick));
  sticky_update(sticky, props, u_read(props, "invertStickyHeaders"));
  merge(own, props);
  u_set(own, "sticky", sticky);
  return scroll_view(own);
}

static zx_value scroll_view(zx_value props) {
  zx_value forward = u_get(props, "onScroll"), extra = u_get(props, "refreshMouse"),
           list = u_get(props, "listParts");
  if (u_is_object(list)) {
    return list_scroll_view(props, list);
  }
  zx_value children = content(props), indices = u_read(props, "stickyHeaderIndices"),
           sticky = u_get(props, "sticky");
  int sticks = zxv_is_array(indices) && u_length(indices);
  if (sticks && u_is_undefined(sticky) && sticky_custom(props)) {
    return zxv_call1(sticky_scroll, props);
  }
  if (u_is_function(forward)) {
    extra = u_is_object(extra) ? extra : zxv_object();
    u_set(extra, "onScroll", zxv_bind(view_scrolled, forward));
  }
  if (u_is_object(sticky)) {
    extra = u_is_object(extra) ? extra : zxv_object();
    u_set(extra, "onScroll", zxv_bind(sticky_scroll_event, zxv_list(sticky, forward)));
    u_set(extra, "onScrollLayout", zxv_bind(sticky_size_event, sticky));
  }
  if (sticks) {
    children = zxv_array();
    int below = zxv_truth(u_read(props, "invertStickyHeaders")),
        hides = zxv_truth(u_read(props, "stickyHeaderHiddenOnScroll"));
    sticky_children(children, content(props), indices,
                    zxv_number((below ? 2 : 1) + (hides ? 4 : 0)), sticky);
  }
  return scroll_element(props, children, extra);
}

/* Hook entry point from react.c, resolved once at module init. FlatList
 * calls it only during its own component render. */

static zx_value spacer_view(int horizontal, double size) {
  zx_value style = zxv_object();
  const char *axis = "height";
  if (horizontal) {
    axis = "width";
  }
  u_set(style, axis, zxv_number(size));
  zx_value spacer = view(zxv_record("style", style));
  /* The renderer can glide through mounted rows while the next window is
   * being built. Its vertical reach stops at either edge of this gap. */
  if (!horizontal && size > 0) {
    u_set(u_get(spacer, "props"), "data-ziran-virtual-gap", zxv_boolean(1));
  }
  return spacer;
}

static zx_value system_info(void);

#include "native_list_layout.h"

#include "native_window.h"
#include "native_lists.h"
#include "native_columns.h"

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
  require(count == 0 || zxv_truth(u_get(props, "renderItem")) ||
              zxv_truth(u_get(props, "ListItemComponent")),
          "VirtualizedList: Either ListItemComponent or renderItem props are required "
          "but none were found.");
  return render_list(props, items, getter, count);
}

#include "native_easing.h"
#include "native_events.h"
#include "native_platform.h"
#include "native_system.h"
#include "native_colors.h"

/* RN's rn_edit_text_material uses the activated drawable even without focus.
 * Its inset is independent of padding. Shift a full-width strip right by 4dp
 * and leave its last 8dp clear to inset both ends without resizing the field. */
static void field_underline(zx_value out, zx_value props) {
  zx_value rgba = color_rgba(u_read(props, "underlineColorAndroid"));
  if (!zxv_is_number(rgba)) {
    return;
  }
  double value = u_value_number(rgba), alpha = color_byte(value, 1);
  if (!alpha) {
    return;
  }
  /* ZX paints one image per box. Preserve an explicit app image. */
  zx_value style = flatten(u_read(props, "style"));
  if (u_is_object(style) && (zxv_truth(u_get(style, "backgroundImage")) ||
                             zxv_truth(u_get(style, "background")))) {
    return;
  }
  int disabled = zxv_truth(u_get(out, "disabled"));
  /* The default nine-patch has one row at alpha 222, one above its bottom. */
  zx_value color =
      rgba_text(color_byte(value, 16777216), color_byte(value, 65536),
                color_byte(value, 256), alpha / 255 * (disabled ? 222.0 / 255 : 1));
  zx_value strip =
      zxv_concat(zxv_string("linear-gradient(to left, transparent 8px, "), color);
  add_style(
      out,
      zxv_record("backgroundImage", u_suffix(strip, " 8px)"), "backgroundRepeat",
                 zxv_string("no-repeat"), "backgroundOrigin", zxv_string("border-box"),
                 "backgroundPosition",
                 zxv_string(disabled ? "left 4px bottom 8px" : "left 4px bottom 7px"),
                 "backgroundSize", zxv_string(disabled ? "100% 1px" : "100% 2px")));
}

#include "native_logbox.h"
#include "native_guard.h"
#include "native_registry.h"
#include "native_notices.h"
#include "native_info.h"
#include "native_sections.h"
#include "native_gestures.h"
#include "native_responder.h"
#include "native_ripple.h"
#include "native_touch.h"
#include "native_switch.h"
#include "native_animated.h"
#include "native_motion.h"
#include "native_managers.h"
#include "native_list_handle.h"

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
  zx_value (*attachNativeEvent)(
      zx_value view, const char *event,
      ZX_ARRAY zx_value mapping);
} AnimatedAPI;

// clang-format on

extern const AnimatedAPI Animated;
extern AnimatedValue useAnimatedValue(double initialValue);

#include "native_surfaces.h"
#include "native_status.h"
#include "native_refresh.h"
#include "native_interactions.h"
#include "native_links.h"
#include "native_virtual.h"
#include "native_drawer.h"
static void event_module(const char *name, zx_value api);
static zx_value constants(zx_value values);
#include "native_binary.h"
#include "native_network.h"
#include "native_layout.h"
#include "native_apple.h"
#include "native_android.h"
#include "native_types.h"
#include "native_ignored.h"

/* The window of a program that only registers its app, as React Native's index.js does.
 * There, too, it is the native side that runs the app. */
static zx_value app_window(void) {
  zx_value running = zxv_keys(mounted_apps), names = registered_keys();
  if (!u_length(running)) {
    if (u_length(names) != 1) {
      zxv_throw(zxv_error(
          u_length(names)
              ? zxv_concat(zxv_string("AppRegistry has several apps and none runs: "),
                           zxv_json_stringify(names))
              : zxv_string("AppRegistry has no app: call registerComponent")));
    }
    zx_value first = zxv_record("rootTag", zxv_number(1), "initialProps", zxv_object());
    run_application(u_at(names, 0), first, zxv_number(1));
    running = zxv_keys(mounted_apps);
  }
  return u_element(zxv_string("window"), zxv_record("title", u_at(names, 0)),
                   zxv_list(app_view(u_at(running, 0))));
}

zx_value react_android_sync(zx_value op, zx_value args) {
  return host_sync(op, args);
}

static void zx_module_init(void) {
  zxv_type_source(
      NATIVE_TYPES IGNORED_TYPES
      "export type PushNotificationEventName = \"notification\" | "
      "\"localNotification\" | \"register\" | \"registrationError\";\n"
      "export interface PushNotificationPermissions { alert: boolean; badge: "
      "boolean; sound: boolean; }\n"
      "export interface PushNotificationIOS { getAlert(): any; getMessage(): any; "
      "getData(): Record<string, any> | undefined; getSound(): string | undefined; "
      "getBadgeCount(): number | undefined; getCategory(): string | undefined; "
      "getThreadID(): string | undefined; getContentAvailable(): number | undefined; "
      "finish(result: string): void; }\n"
      "export interface PushNotificationIOSStatic { new (payload: object): "
      "PushNotificationIOS; FetchResult: { NewData: string; NoData: string; "
      "ResultFailed: string }; addEventListener(type: PushNotificationEventName, "
      "handler: (value: any) => void): void; removeEventListener(type: "
      "PushNotificationEventName): void; presentLocalNotification(details: object): "
      "void; scheduleLocalNotification(details: object): void; "
      "cancelAllLocalNotifications(): void; removeAllDeliveredNotifications(): void; "
      "getDeliveredNotifications(callback: (items: object[]) => void): void; "
      "removeDeliveredNotifications(ids: string[]): void; "
      "setApplicationIconBadgeNumber(number: number): void; "
      "getApplicationIconBadgeNumber(callback: (count: number) => void): void; "
      "cancelLocalNotifications(userInfo: object): void; "
      "getScheduledLocalNotifications(callback: (items: object[]) => void): void; "
      "requestPermissions(permissions?: { alert?: boolean; badge?: boolean; sound?: "
      "boolean }): Promise<PushNotificationPermissions>; abandonPermissions(): void; "
      "checkPermissions(callback: (permissions: PushNotificationPermissions) => "
      "void): void; getInitialNotification(): Promise<PushNotificationIOS | null>; "
      "getAuthorizationStatus(callback: (status: number) => void): void; }\n"
      "export interface ActionSheetIOSOptions { options: string[]; "
      "cancelButtonIndex?: number; destructiveButtonIndex?: number | number[] | "
      "null; title?: string; message?: string; anchor?: number; tintColor?: string; "
      "cancelButtonTintColor?: string; disabledButtonTintColor?: string; "
      "disabledButtonIndices?: number[]; userInterfaceStyle?: string; }\n"
      "export interface DynamicColorIOSTuple { light: string; dark: string; "
      "highContrastLight?: string; highContrastDark?: string; }\n"
      "type ColorValue = string | { dynamic: DynamicColorIOSTuple };\n"
      "export type AppStateStatus = \"active\" | \"background\" | \"inactive\" | "
      "\"unknown\" | \"extension\";\n"
      "export type StatusBarStyle = \"default\" | \"auto\" | \"dark-content\" | "
      "\"light-content\";\n"
      "export interface StatusBarProps { hidden?: boolean; barStyle?: StatusBarStyle "
      "| null; animated?: boolean; showHideTransition?: \"fade\" | \"slide\" | "
      "\"none\" | null; }\n"
      "export type PermissionStatus = \"granted\" | \"denied\" | \"never_ask_again\";\n"
      "export type Permission = \"android.permission.ACCEPT_HANDOVER\" | "
      "\"android.permission.ACCESS_BACKGROUND_LOCATION\" | "
      "\"android.permission.ACCESS_COARSE_LOCATION\" | "
      "\"android.permission.ACCESS_FINE_LOCATION\" | "
      "\"android.permission.ACCESS_LOCAL_NETWORK\" | "
      "\"android.permission.ACCESS_MEDIA_LOCATION\" | "
      "\"android.permission.ACTIVITY_RECOGNITION\" | "
      "\"android.permission.ANSWER_PHONE_CALLS\" | "
      "\"android.permission.BLUETOOTH_ADVERTISE\" | "
      "\"android.permission.BLUETOOTH_CONNECT\" | "
      "\"android.permission.BLUETOOTH_SCAN\" | "
      "\"android.permission.BODY_SENSORS\" | "
      "\"android.permission.BODY_SENSORS_BACKGROUND\" | "
      "\"android.permission.CALL_PHONE\" | \"android.permission.CAMERA\" | "
      "\"android.permission.GET_ACCOUNTS\" | "
      "\"android.permission.NEARBY_WIFI_DEVICES\" | "
      "\"android.permission.POST_NOTIFICATIONS\" | "
      "\"android.permission.PROCESS_OUTGOING_CALLS\" | "
      "\"android.permission.READ_CALENDAR\" | "
      "\"android.permission.READ_CALL_LOG\" | "
      "\"android.permission.READ_CONTACTS\" | "
      "\"android.permission.READ_EXTERNAL_STORAGE\" | "
      "\"android.permission.READ_MEDIA_AUDIO\" | "
      "\"android.permission.READ_MEDIA_IMAGES\" | "
      "\"android.permission.READ_MEDIA_VIDEO\" | "
      "\"android.permission.READ_MEDIA_VISUAL_USER_SELECTED\" | "
      "\"android.permission.READ_PHONE_NUMBERS\" | "
      "\"android.permission.READ_PHONE_STATE\" | "
      "\"android.permission.READ_SMS\" | \"android.permission.RECEIVE_MMS\" | "
      "\"android.permission.RECEIVE_SMS\" | "
      "\"android.permission.RECEIVE_WAP_PUSH\" | "
      "\"android.permission.RECORD_AUDIO\" | \"android.permission.SEND_SMS\" "
      "| \"android.permission.USE_SIP\" | \"android.permission.UWB_RANGING\" "
      "| \"android.permission.WRITE_CALENDAR\" | "
      "\"android.permission.WRITE_CALL_LOG\" | "
      "\"android.permission.WRITE_CONTACTS\" | "
      "\"android.permission.WRITE_EXTERNAL_STORAGE\" | "
      "\"com.android.voicemail.permission.ADD_VOICEMAIL\" | "
      "\"com.android.voicemail.permission.READ_VOICEMAIL\" | "
      "\"com.android.voicemail.permission.WRITE_VOICEMAIL\";\n"
      "export interface Rationale { title: string; message: string; buttonPositive?: "
      "string; buttonNegative?: string; buttonNeutral?: string; }\n"
      "export interface AlertButton { text?: string; onPress?: (value?: any) => any; "
      "style?: \"default\" | \"cancel\" | \"destructive\"; isPreferred?: boolean; }\n"
      "export interface AlertOptions { cancelable?: boolean; userInterfaceStyle?: "
      "\"unspecified\" | \"light\" | \"dark\"; onDismiss?: () => void; }\n"
      "export type ColorSchemeName = \"light\" | \"dark\";\n"
      "export interface KeyboardMetrics { screenX: number; screenY: number; width: "
      "number; height: number; }\n"
      "export interface KeyboardEvent { endCoordinates: KeyboardMetrics; duration: "
      "number; easing: string; }\n"
      "export interface NativeEventSubscription { remove: () => void; }\n"
      "export type StyleProp<T> = T | ReadonlyArray<T | false | null | undefined | "
      "ReadonlyArray<T | false | null | undefined>> | null | undefined | false | "
      "\"\";\n"
      "export interface BlobData { blobId: string; offset: number; size: number; "
      "type?: string; }\n"
      "export interface NetworkPart { headers: ReadonlyArray<ReadonlyArray<string>>; "
      "string?: string; uri?: string; blob?: BlobData; base64?: string; }\n"
      "export type EasingFunction = (time: number) => number;\n"
      "interface TransformItem { perspective?: any; rotate?: any; rotateX?: any; "
      "rotateY?: any; rotateZ?: any; scale?: any; scaleX?: any; scaleY?: any; "
      "translate?: any; translateX?: any; translateY?: any; skewX?: any; skewY?: "
      "any; matrix?: any; }\n"
      "export interface ViewStyle { [name: string]: any; shadowColor?: ColorValue; "
      "shadowOffset?: { width?: number; height?: number; }; shadowOpacity?: number; "
      "shadowRadius?: number; transform?: string | ReadonlyArray<TransformItem>; "
      "transformOrigin?: string | ReadonlyArray<string | number>; "
      "backfaceVisibility?: string; backgroundColor?: ColorValue; borderColor?: "
      "ColorValue; borderCurve?: string; borderBottomColor?: ColorValue; "
      "borderEndColor?: ColorValue; borderLeftColor?: ColorValue; borderRightColor?: "
      "ColorValue; borderStartColor?: ColorValue; borderTopColor?: ColorValue; "
      "borderBlockColor?: ColorValue; borderBlockEndColor?: ColorValue; "
      "borderBlockStartColor?: ColorValue; borderRadius?: string | number; "
      "borderBottomEndRadius?: string | number; borderBottomLeftRadius?: string | "
      "number; borderBottomRightRadius?: string | number; borderBottomStartRadius?: "
      "string | number; borderEndEndRadius?: string | number; borderEndStartRadius?: "
      "string | number; borderStartEndRadius?: string | number; "
      "borderStartStartRadius?: string | number; borderTopEndRadius?: string | "
      "number; borderTopLeftRadius?: string | number; borderTopRightRadius?: string "
      "| number; borderTopStartRadius?: string | number; borderStyle?: string; "
      "borderWidth?: number; borderBottomWidth?: number; borderEndWidth?: number; "
      "borderLeftWidth?: number; borderRightWidth?: number; borderStartWidth?: "
      "number; borderTopWidth?: number; opacity?: number; outlineColor?: ColorValue; "
      "outlineOffset?: number; outlineStyle?: string; outlineWidth?: number; "
      "elevation?: number; pointerEvents?: string; cursor?: string; boxShadow?: "
      "string | ReadonlyArray<any>; filter?: string | ReadonlyArray<any>; "
      "mixBlendMode?: string; backgroundImage?: string | ReadonlyArray<any>; "
      "experimental_backgroundImage?: string | ReadonlyArray<any>; backgroundSize?: "
      "string | ReadonlyArray<any>; experimental_backgroundSize?: string | "
      "ReadonlyArray<any>; backgroundPosition?: string | ReadonlyArray<any>; "
      "experimental_backgroundPosition?: string | ReadonlyArray<any>; "
      "backgroundRepeat?: string | ReadonlyArray<any>; "
      "experimental_backgroundRepeat?: string | ReadonlyArray<any>; isolation?: "
      "string; display?: string; width?: number | string | null; height?: number | "
      "string | null; bottom?: number | string | null; end?: number | string | null; "
      "left?: number | string | null; right?: number | string | null; start?: number "
      "| string | null; top?: number | string | null; inset?: number | string | "
      "null; insetBlock?: number | string | null; insetBlockEnd?: number | string | "
      "null; insetBlockStart?: number | string | null; insetInline?: number | string "
      "| null; insetInlineEnd?: number | string | null; insetInlineStart?: number | "
      "string | null; minWidth?: number | string | null; maxWidth?: number | string "
      "| null; minHeight?: number | string | null; maxHeight?: number | string | "
      "null; margin?: number | string | null; marginBlock?: number | string | null; "
      "marginBlockEnd?: number | string | null; marginBlockStart?: number | string | "
      "null; marginBottom?: number | string | null; marginEnd?: number | string | "
      "null; marginHorizontal?: number | string | null; marginInline?: number | "
      "string | null; marginInlineEnd?: number | string | null; marginInlineStart?: "
      "number | string | null; marginLeft?: number | string | null; marginRight?: "
      "number | string | null; marginStart?: number | string | null; marginTop?: "
      "number | string | null; marginVertical?: number | string | null; padding?: "
      "number | string | null; paddingBlock?: number | string | null; "
      "paddingBlockEnd?: number | string | null; paddingBlockStart?: number | string "
      "| null; paddingBottom?: number | string | null; paddingEnd?: number | string "
      "| null; paddingHorizontal?: number | string | null; paddingInline?: number | "
      "string | null; paddingInlineEnd?: number | string | null; "
      "paddingInlineStart?: number | string | null; paddingLeft?: number | string | "
      "null; paddingRight?: number | string | null; paddingStart?: number | string | "
      "null; paddingTop?: number | string | null; paddingVertical?: number | string "
      "| null; position?: string; flexDirection?: string; flexWrap?: string; "
      "justifyContent?: string; alignItems?: string; alignSelf?: string; "
      "alignContent?: string; overflow?: string; flex?: number; flexGrow?: number; "
      "flexShrink?: number; flexBasis?: string | number; aspectRatio?: string | "
      "number; boxSizing?: string; zIndex?: number; direction?: string; rowGap?: "
      "string | number; columnGap?: string | number; gap?: string | number; }\n"
      "export interface TextStyle extends ViewStyle { color?: ColorValue; "
      "fontFamily?: string; fontSize?: number; fontStyle?: string; fontWeight?: "
      "string | number; fontVariant?: string | ReadonlyArray<string>; "
      "fontVariationSettings?: any; textShadowOffset?: { width: number; height: "
      "number; }; textShadowRadius?: number; textShadowColor?: ColorValue; "
      "letterSpacing?: number; lineHeight?: number; textAlign?: string; "
      "textAlignVertical?: string; includeFontPadding?: boolean; "
      "textDecorationLine?: string; textDecorationStyle?: string; "
      "textDecorationColor?: ColorValue; textTransform?: string; userSelect?: "
      "string; verticalAlign?: string; writingDirection?: string; }\n"
      "export interface ImageStyle extends ViewStyle { resizeMode?: string; "
      "objectFit?: string; tintColor?: ColorValue; overlayColor?: ColorValue; }\n"
      "export interface NativeTouchEvent { locationX: number; locationY: number; "
      "pageX: number; pageY: number; identifier: number; timestamp: number; }\n"
      "export interface GestureResponderEvent extends NativeSyntheticEvent { "
      "nativeEvent: { locationX: number; "
      "locationY: number; pageX: number; pageY: number; identifier: number; "
      "ctrlKey?: boolean; shiftKey?: boolean; "
      "timestamp: number; touches: NativeTouchEvent[]; changedTouches: "
      "NativeTouchEvent[] }; readonly touchHistory: { "
      "readonly touchBank: ReadonlyArray<{ touchActive: boolean; startPageX: number; "
      "startPageY: number; startTimeStamp: number; currentPageX: number; currentPageY: "
      "number; currentTimeStamp: number; previousPageX: number; previousPageY: number; "
      "previousTimeStamp: number }>; readonly numberActiveTouches: number; readonly "
      "indexOfSingleActiveTouch: number; readonly mostRecentTimeStamp: number }; }\n"
      "export interface PanResponderGestureState { stateID: number; moveX: number; "
      "moveY: number; x0: number; y0: number; dx: number; dy: number; vx: number; "
      "vy: number; numberActiveTouches: number; }\n"
      "export interface GestureResponderHandlers { "
      "onStartShouldSetResponderCapture?: (event: GestureResponderEvent) => boolean; "
      "onStartShouldSetResponder?: (event: GestureResponderEvent) => boolean; "
      "onMoveShouldSetResponderCapture?: (event: GestureResponderEvent) => boolean; "
      "onMoveShouldSetResponder?: (event: GestureResponderEvent) => boolean; "
      "onResponderStart?: (event: GestureResponderEvent) => void; onResponderMove?: "
      "(event: GestureResponderEvent) => void; onResponderGrant?: (event: "
      "GestureResponderEvent) => any; onResponderEnd?: (event: "
      "GestureResponderEvent) => void; onResponderRelease?: (event: "
      "GestureResponderEvent) => void; onResponderReject?: (event: "
      "GestureResponderEvent) => void; onResponderTerminate?: (event: "
      "GestureResponderEvent) => void; onResponderTerminationRequest?: (event: "
      "GestureResponderEvent) => boolean; onShouldBlockNativeResponder?: (event: "
      "GestureResponderEvent) => boolean; }\n"
      "export interface PanResponderCallbacks { "
      "onStartShouldSetPanResponderCapture?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => boolean; onStartShouldSetPanResponder?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => boolean; "
      "onMoveShouldSetPanResponderCapture?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => boolean; onMoveShouldSetPanResponder?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => boolean; "
      "onPanResponderStart?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => any; onPanResponderMove?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => any; "
      "onPanResponderGrant?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => any; onPanResponderEnd?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => any; "
      "onPanResponderRelease?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => any; onPanResponderReject?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => any; "
      "onPanResponderTerminate?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => any; onPanResponderTerminationRequest?: (event: "
      "GestureResponderEvent, gesture: PanResponderGestureState) => boolean; "
      "onShouldBlockNativeResponder?: (event: GestureResponderEvent, gesture: "
      "PanResponderGestureState) => boolean; }\n"
      "export type MeasureOnSuccessCallback = (x: number, y: number, width: number, "
      "height: number, pageX: number, pageY: number) => void;\n"
      "export type MeasureInWindowOnSuccessCallback = (x: number, y: number, width: "
      "number, height: number) => void;\n"
      "export interface NativeMethods { focus(): void; blur(): void; "
      "measure(callback: MeasureOnSuccessCallback): void; "
      "measureInWindow(callback: MeasureInWindowOnSuccessCallback): void; "
      "measureLayout(relativeTo: HostInstance, onSuccess: "
      "MeasureInWindowOnSuccessCallback, onFail?: () => void): void; "
      "setNativeProps(props: Record<string, unknown>): void; }\n"
      "interface DOMRectReadOnly { x: number; y: number; width: number; "
      "height: number; top: number; left: number; bottom: number; right: "
      "number; }\n"
      "export interface HostInstance extends NativeMethods { parentNode: any; "
      "parentElement: HostInstance | null; ownerDocument: any; nextSibling: "
      "any; previousSibling: any; nextElementSibling: HostInstance | null; "
      "previousElementSibling: HostInstance | null; childNodes: any[]; "
      "children: HostInstance[]; childElementCount: number; firstChild: any; "
      "lastChild: any; firstElementChild: HostInstance | null; "
      "lastElementChild: HostInstance | null; id: string; nodeName: string; "
      "tagName: string; nodeType: number; nodeValue: string | null; "
      "textContent: string; isConnected: boolean; offsetWidth: number; "
      "offsetHeight: number; offsetLeft: number; offsetTop: number; "
      "offsetParent: HostInstance | null; clientLeft: number; clientTop: "
      "number; clientWidth: number; clientHeight: number; scrollLeft: number; "
      "scrollTop: number; scrollWidth: number; scrollHeight: number; "
      "getBoundingClientRect(): DOMRectReadOnly; compareDocumentPosition(other: "
      "any): number; contains(other: any): boolean; getRootNode(): any; "
      "hasChildNodes(): boolean; hasPointerCapture(pointerId: number): boolean; "
      "setPointerCapture(pointerId: number): void; releasePointerCapture(pointerId: "
      "number): void; }\n"
      "export type ViewInstance = HostInstance;\n"
      "export type TextInstance = HostInstance;\n"
      "export type ImageInstance = HostInstance;\n"
      "export type PressableInstance = HostInstance;\n"
      "export type TouchableOpacityInstance = HostInstance;\n"
      "export type TouchableHighlightInstance = HostInstance;\n"
      "export type SafeAreaViewInstance = HostInstance;\n"
      "export type HostComponent<P = any> = (props: P) => any;\n"
      "export interface ViewManagerConfig { uiViewClassName: string; Commands: "
      "Record<string, number | string>; validAttributes?: Record<string, unknown>; }\n"
      "export interface UIManagerStatic { measure(tag: number, callback: "
      "MeasureOnSuccessCallback): void; measureInWindow(tag: number, callback: "
      "MeasureInWindowOnSuccessCallback): void; measureLayout(tag: number, "
      "relativeTo: number, onFail: (error: any) => void, onSuccess: "
      "MeasureInWindowOnSuccessCallback): void; getViewManagerConfig(name: string): "
      "ViewManagerConfig | null; hasViewManagerConfig(name: string): boolean; "
      "dispatchViewManagerCommand(target: any, command: string | number, args?: "
      "ReadonlyArray<any>): void; measureLayoutRelativeToParent(tag: number, onFail: "
      "() => void, onSuccess: MeasureInWindowOnSuccessCallback): void; "
      "viewIsDescendantOf(tag: number, ancestor: number, callback: (result: "
      "boolean[]) => void): void; findSubviewIn(tag: number, point: "
      "ReadonlyArray<number>, callback: (tag: number, left: number, top: number, "
      "width: number, height: number) => void): void; "
      "sendAccessibilityEvent(tag: number, type: number): void; "
      "setLayoutAnimationEnabledExperimental(enabled: boolean): void; }\n"
      "type Insets = number | { top?: number; left?: number; bottom?: number; "
      "right?: number };\n"
      "interface ViewBase extends GestureResponderHandlers { [name: string]: any; "
      "key?: string | number | null; children?: any; id?: string; nativeID?: string; "
      "testID?: string; className?: string; onLayout?: (event: "
      "LayoutChangeEvent) => any; hitSlop?: "
      "Insets | null; pointerEvents?: \"auto\" | \"none\" | \"box-none\" | "
      "\"box-only\"; collapsable?: boolean; removeClippedSubviews?: boolean; "
      "nextFocusLeft?: number | null; nextFocusRight?: number | null; nextFocusUp?: "
      "number | null; "
      "nextFocusDown?: number | null; nextFocusForward?: number | null; "
      "focusable?: boolean; tabIndex?: number; onFocus?: ((event: any) => void) | "
      "null; onBlur?: ((event: any) => void) | null; onFocusCapture?: ((event: any) => "
      "void) | null; "
      "onBlurCapture?: ((event: any) => void) | null; onClick?: ((event: any) => void) "
      "| null; "
      "onPointerDownCapture?: (event: PointerEvent) => void; "
      "onPointerDown?: (event: PointerEvent) => void; "
      "onPointerUpCapture?: (event: PointerEvent) => void; "
      "onPointerUp?: (event: PointerEvent) => void; "
      "onPointerCancelCapture?: (event: PointerEvent) => void; "
      "onPointerCancel?: (event: PointerEvent) => void; "
      "onPointerEnterCapture?: (event: PointerEvent) => void; "
      "onPointerEnter?: (event: PointerEvent) => void; "
      "onPointerOverCapture?: (event: PointerEvent) => void; "
      "onPointerOver?: (event: PointerEvent) => void; "
      "onPointerMoveCapture?: (event: PointerEvent) => void; "
      "onPointerMove?: (event: PointerEvent) => void; "
      "onPointerOutCapture?: (event: PointerEvent) => void; "
      "onPointerOut?: (event: PointerEvent) => void; "
      "onPointerLeaveCapture?: (event: PointerEvent) => void; "
      "onPointerLeave?: (event: PointerEvent) => void; "
      "onClickCapture?: ((event: any) => void) | null; onTouchStart?: (event: "
      "GestureResponderEvent) => void; onTouchMove?: (event: GestureResponderEvent) "
      "=> void; onTouchEnd?: (event: GestureResponderEvent) => void; onTouchCancel?: "
      "(event: GestureResponderEvent) => void; accessible?: boolean; "
      "accessibilityLabel?: string; accessibilityHint?: string; accessibilityRole?: "
      "string; role?: string; accessibilityState?: { disabled?: boolean; selected?: "
      "boolean; checked?: boolean | \"mixed\"; busy?: boolean; expanded?: boolean }; "
      "accessibilityValue?: { min?: number; max?: number; now?: number; text?: "
      "string }; accessibilityActions?: ReadonlyArray<{ name: string; label?: string "
      "}>; onAccessibilityAction?: (event: any) => any; accessibilityLiveRegion?: "
      "\"none\" | \"polite\" | \"assertive\"; accessibilityViewIsModal?: boolean; "
      "screenReaderFocusable?: boolean; accessibilityElementsHidden?: boolean; "
      "importantForAccessibility?: \"auto\" | "
      "\"yes\" | \"no\" | \"no-hide-descendants\"; }\n"
      "export interface ViewProps extends ViewBase { style?: StyleProp<ViewStyle>; "
      "ref?: { current: any } | ((instance: any) => any) | null; }\n"
      "export type LayoutAnimationType = \"linear\" | \"easeIn\" | \"easeOut\" | "
      "\"easeInEaseOut\" | \"keyboard\" | \"spring\";\n"
      "export type LayoutAnimationProperty = \"opacity\" | \"scaleX\" | \"scaleY\" | "
      "\"scaleXY\";\n"
      "export interface LayoutAnimationAnim { type?: LayoutAnimationType; property?: "
      "LayoutAnimationProperty; duration?: number; delay?: number; springDamping?: "
      "number; initialVelocity?: number; }\n"
      "export interface LayoutAnimationConfig { duration: number; create?: "
      "LayoutAnimationAnim; update?: LayoutAnimationAnim; delete?: "
      "LayoutAnimationAnim; }\n"
      "export interface LayoutAnimationStatic { Types: { linear: \"linear\"; easeIn: "
      "\"easeIn\"; easeOut: \"easeOut\"; easeInEaseOut: \"easeInEaseOut\"; keyboard: "
      "\"keyboard\"; spring: \"spring\" }; Properties: { opacity: \"opacity\"; "
      "scaleX: \"scaleX\"; scaleY: \"scaleY\"; scaleXY: \"scaleXY\" }; Presets: { "
      "linear: LayoutAnimationConfig; spring: LayoutAnimationConfig; easeInEaseOut: "
      "LayoutAnimationConfig }; configureNext(config: LayoutAnimationConfig, "
      "onAnimationDidEnd?: () => void, onAnimationDidFail?: () => void): void; "
      "create(duration: number, type?: LayoutAnimationType, property?: "
      "LayoutAnimationProperty): LayoutAnimationConfig; linear(onEnd?: () => void): "
      "void; easeInEaseOut(onEnd?: () => void): void; spring(onEnd?: () => void): "
      "void; setEnabled(value: boolean): void; checkConfig(...args: any[]): void; }\n"
      "export interface DrawerLayoutAndroid { openDrawer(): void; closeDrawer(): "
      "void; }\n"
      "export interface DrawerLayoutAndroidProps extends ViewProps { drawerWidth?: "
      "number; drawerPosition?: \"left\" | \"right\"; drawerBackgroundColor?: "
      "ColorValue; drawerLockMode?: \"unlocked\" | \"locked-open\" | "
      "\"locked-closed\"; keyboardDismissMode?: \"none\" | \"on-drag\"; "
      "statusBarBackgroundColor?: ColorValue; renderNavigationView: () => any; "
      "onDrawerSlide?: (event: { nativeEvent: { offset: number } }) => any; "
      "onDrawerOpen?: () => any; onDrawerClose?: () => any; onDrawerStateChanged?: "
      "(state: \"Idle\" | \"Dragging\" | \"Settling\") => any; }\n"
      "interface PressProps extends ViewBase { style?: any; ref?: any; disabled?: "
      "boolean | null; cancelable?: boolean; delayLongPress?: number | null; "
      "delayHoverIn?: number | null; delayHoverOut?: number | null; onPress?: "
      "((event: GestureResponderEvent) => any) | null; onLongPress?: ((event: "
      "GestureResponderEvent) => any) | null; onPressIn?: ((event: "
      "GestureResponderEvent) => any) | null; onPressOut?: ((event: "
      "GestureResponderEvent) => any) | null; onPressMove?: ((event: "
      "GestureResponderEvent) => any) | null; onHoverIn?: ((event: any) => any) | "
      "null; onHoverOut?: ((event: any) => any) | null; pressRetentionOffset?: "
      "Insets | null; android_disableSound?: boolean | null; android_ripple?: { "
      "color?: ColorValue; borderless?: boolean; radius?: number; alpha?: number; "
      "foreground?: boolean } | null; unstable_pressDelay?: number | null; }\n"
      "export interface PressableStateCallbackType { readonly pressed: boolean; "
      "}\n"
      "export interface PressableProps extends PressProps { style?: "
      "StyleProp<ViewStyle> | ((state: PressableStateCallbackType) => "
      "StyleProp<ViewStyle>); children?: any; }\n"
      "export interface PressabilityConfig extends PressProps { "
      "blockNativeResponder?: boolean | null; delayPressIn?: number | null; "
      "delayPressOut?: number | null; }\n"
      "export interface TouchableProps extends PressProps { activeOpacity?: number; "
      "underlayColor?: ColorValue | null; delayPressIn?: number | null; "
      "delayPressOut?: number | null; onShowUnderlay?: (() => any) | null; "
      "onHideUnderlay?: (() => any) | null; }\n"
      "export interface ButtonProps extends PressProps { title: string; color?: "
      "ColorValue; touchSoundDisabled?: boolean; }\n"
      "interface TextProps extends PressProps { numberOfLines?: number; "
      "ellipsizeMode?: \"clip\" | \"head\" | \"middle\" | \"tail\"; "
      "allowFontScaling?: boolean; maxFontSizeMultiplier?: number | null; "
      "adjustsFontSizeToFit?: boolean; minimumFontScale?: number; selectable?: "
      "boolean; selectionColor?: ColorValue; textBreakStrategy?: \"simple\" | "
      "\"highQuality\" | \"balanced\"; onTextLayout?: (event: any) => any; }\n"
      "export interface TextInputProps extends ViewBase { style?: "
      "StyleProp<TextStyle>; ref?: any; value?: string; defaultValue?: string; "
      "placeholder?: string; placeholderTextColor?: ColorValue; editable?: boolean; "
      "readOnly?: boolean; secureTextEntry?: boolean; multiline?: boolean; "
      "numberOfLines?: number; rows?: number; maxLength?: number; autoFocus?: "
      "boolean; autoCapitalize?: \"none\" | \"sentences\" | \"words\" | "
      "\"characters\"; autoComplete?: string; autoCorrect?: boolean; keyboardType?: "
      "string; inputMode?: string; enterKeyHint?: string; returnKeyType?: string; "
      "returnKeyLabel?: string; blurOnSubmit?: boolean; submitBehavior?: \"submit\" "
      "| \"blurAndSubmit\" | \"newline\"; selectTextOnFocus?: boolean; caretHidden?: "
      "boolean; allowFontScaling?: boolean; textAlign?: \"start\" | \"center\" | "
      "\"end\" | \"left\" | \"right\"; textAlignVertical?: \"auto\" | \"top\" | "
      "\"bottom\" | \"center\"; scrollEnabled?: boolean; showSoftInputOnFocus?: "
      "boolean; selection?: { start: number; end?: number }; selectionColor?: "
      "ColorValue; cursorColor?: ColorValue | null; underlineColorAndroid?: "
      "ColorValue | null; onChange?: (event: { nativeEvent: { text: string } }) => "
      "any; onChangeText?: (value: string) => any; onSubmitEditing?: (event: { "
      "nativeEvent: { text: string } }) => any; onEndEditing?: (event: any) => any; "
      "onKeyPress?: (event: any) => any; onSelectionChange?: (event: any) => any; "
      "onContentSizeChange?: (event: any) => any; }\n"
      "export interface ModalProps extends ViewProps { visible?: boolean; "
      "transparent?: boolean; animationType?: \"none\" | \"slide\" | \"fade\"; "
      "backdropColor?: ColorValue; hardwareAccelerated?: boolean; "
      "statusBarTranslucent?: boolean; navigationBarTranslucent?: boolean; "
      "presentationStyle?: \"fullScreen\" | \"pageSheet\" | \"formSheet\" | "
      "\"overFullScreen\"; onShow?: (event: any) => any; onRequestClose?: (event: "
      "any) => any; onDismiss?: () => any; }\n"
      "export interface KeyboardAvoidingViewProps extends ViewProps { enabled?: "
      "boolean; behavior?: \"height\" | \"position\" | \"padding\"; "
      "keyboardVerticalOffset?: number; contentContainerStyle?: "
      "StyleProp<ViewStyle>; }\n"
      "export interface ActivityIndicatorProps extends ViewProps { animating?: "
      "boolean; size?: \"small\" | \"large\" | number; color?: ColorValue; "
      "hidesWhenStopped?: boolean; }\n"
      "export interface ProgressBarAndroidProps extends ViewProps { animating?: "
      "boolean; color?: ColorValue; indeterminate?: boolean; progress?: number; "
      "styleAttr?: \"Normal\" | \"Small\" | \"Large\" | \"Inverse\" | "
      "\"SmallInverse\" | \"LargeInverse\" | \"Horizontal\"; }\n"
      "export interface RippleBackground { type: \"RippleAndroid\" | "
      "\"ThemeAttrAndroid\"; borderless?: boolean; color?: any; rippleRadius?: "
      "number | null; attribute?: string; }\n"
      "export interface TouchableNativeFeedbackProps extends TouchableProps { "
      "background?: RippleBackground; useForeground?: boolean; }\n"
      "export interface RefreshControlProps extends ViewProps { refreshing: boolean; "
      "onRefresh?: () => any; colors?: ReadonlyArray<ColorValue>; enabled?: boolean; "
      "tintColor?: ColorValue; progressBackgroundColor?: ColorValue; "
      "progressViewOffset?: number; size?: \"default\" | \"large\"; title?: string; "
      "titleColor?: ColorValue; }\n"
      "export interface NativeSyntheticEvent<T = any> { nativeEvent: T; type:string; "
      "target: HostInstance; currentTarget: HostInstance; "
      "bubbles:boolean; cancelable:boolean; defaultPrevented:boolean; "
      "eventPhase:number; isTrusted:boolean; dispatchConfig:any; timeStamp:number; "
      "persist():void; preventDefault():void; stopPropagation():void; "
      "isDefaultPrevented():boolean; isPropagationStopped():boolean; }\n"
      "export interface NativeScrollEvent { contentOffset: { x: number; y: number }; "
      "contentSize: { width: number; height: number }; layoutMeasurement: { width: "
      "number; height: number }; }\n"
      "type ScrollHandler = (event: NativeSyntheticEvent<NativeScrollEvent>) => any;\n"
      "export interface ScrollViewProps extends ViewProps { refreshControl?: any; "
      "innerViewRef?: { current: ViewInstance | null } | ((instance: ViewInstance | "
      "null) => void) | null; "
      "horizontal?: boolean | null; contentContainerStyle?: StyleProp<ViewStyle>; "
      "contentOffset?: { x: number; y: number }; onScroll?: ScrollHandler; "
      "onScrollBeginDrag?: ScrollHandler; onScrollEndDrag?: ScrollHandler; "
      "onMomentumScrollBegin?: ScrollHandler; onMomentumScrollEnd?: ScrollHandler; "
      "onContentSizeChange?: (width: number, height: number) => any; scrollEnabled?: "
      "boolean; scrollEventThrottle?: number; pagingEnabled?: boolean; "
      "decelerationRate?: \"fast\" | \"normal\" | number; "
      "showsHorizontalScrollIndicator?: boolean; showsVerticalScrollIndicator?: "
      "boolean; keyboardDismissMode?: \"none\" | \"on-drag\" | \"interactive\"; "
      "onKeyboardWillShow?: (event: KeyboardEvent) => void; onKeyboardWillHide?: "
      "(event: KeyboardEvent) => void; "
      "onKeyboardDidShow?: (event: KeyboardEvent) => void; onKeyboardDidHide?: (event: "
      "KeyboardEvent) => void; "
      "keyboardShouldPersistTaps?: \"always\" | \"never\" | \"handled\" | boolean; "
      "nestedScrollEnabled?: boolean; overScrollMode?: \"auto\" | \"always\" | "
      "\"never\"; persistentScrollbar?: boolean; snapToAlignment?: \"start\" | "
      "\"center\" | \"end\"; snapToInterval?: number; snapToOffsets?: "
      "ReadonlyArray<number>; snapToStart?: boolean; snapToEnd?: boolean; "
      "stickyHeaderIndices?: ReadonlyArray<number>; }\n"
      "export interface ItemLayout { length: number; offset: number; index: number; }\n"
      "export interface SwitchProps extends ViewProps { value?: boolean; disabled?: "
      "boolean; thumbColor?: ColorValue; trackColor?: { false?: ColorValue | null; "
      "true?: ColorValue | null }; ios_backgroundColor?: ColorValue; onValueChange?: "
      "((value: boolean) => any) | null; onChange?: ((event: { nativeEvent: { value: "
      "boolean } }) => any) | null; }\n"
      "export interface ImageURISource { readonly uri?: string; readonly bundle?: "
      "string; readonly method?: string; readonly headers?: { [key: string]: string "
      "}; readonly body?: string; readonly cache?: \"default\" | \"reload\" | "
      "\"force-cache\" | \"only-if-cached\"; readonly width?: number; readonly "
      "height?: number; readonly scale?: number; }\n"
      "export type ImageRequireSource = number;\n"
      "export type ImageSourcePropType = ImageRequireSource | ImageURISource | "
      "ReadonlyArray<ImageURISource>;\n"
      "export interface ImageProps extends ViewBase { source?: ImageSourcePropType; "
      "srcSet?: string; crossOrigin?: string; referrerPolicy?: string; "
      "src?: string; style?: StyleProp<ImageStyle>; ref?: any; width?: number; "
      "height?: number; alt?: string; blurRadius?: number; defaultSource?: any; "
      "fadeDuration?: number; resizeMode?: \"cover\" | \"contain\" | \"stretch\" | "
      "\"repeat\" | \"center\" | \"none\"; tintColor?: ColorValue; onLoad?: (event: "
      "any) => any; onLoadStart?: () => any; onLoadEnd?: () => any; onError?: "
      "(event: any) => any; onProgress?: (event: any) => any; }\n"
      "export interface ImageBackgroundProps extends ImageProps { imageStyle?: "
      "StyleProp<ImageStyle>; imageRef?: any; }\n"
      "export interface DeviceEventEmitterStatic { addListener(type: string, "
      "listener: (...args: any[]) => any, context?: any): { remove: () => void }; "
      "emit(type: string, ...args: any[]): void; listenerCount(type: string): "
      "number; removeAllListeners(type?: string | null): void; }\n"
      "export interface FlatListHandle { scrollToIndex(options: { index: number; "
      "viewOffset?: number; viewPosition?: number; animated?: boolean | null }): "
      "void; scrollToOffset(options: { offset: number; animated?: boolean | null }): "
      "void; scrollToEnd(options?: { animated?: boolean | null } | null): void; "
      "scrollToItem(options: { item: any; animated?: boolean | null; viewOffset?: "
      "number; viewPosition?: number }): void; }\n"
      "export interface FlatList<ItemT = any> { scrollToEnd(params?: { animated?: "
      "boolean | null } | null): void; scrollToIndex(params: { animated?: boolean | "
      "null; index: number; viewOffset?: number; viewPosition?: number }): void; "
      "scrollToItem(params: { animated?: boolean | null; item: ItemT; viewOffset?: "
      "number; viewPosition?: number }): void; scrollToOffset(params: { animated?: "
      "boolean | null; offset: number }): void; getNativeScrollRef(): any; "
      "getScrollResponder(): ScrollResponderType | null; getScrollableNode(): any; "
      "flashScrollIndicators(): void; scrollResponderZoomTo(rect: any, animated?: "
      "boolean): void; scrollResponderScrollNativeHandleToKeyboard(field: any, "
      "additionalOffset?: number, preventNegativeScrollOffset?: boolean): void; "
      "recordInteraction(): void; "
      "setNativeProps(props: any): void; }\n"
      "export interface ViewToken<T = any> { item: T; key: string; index: number | "
      "null; isViewable: boolean; section?: any; }\n"
      "interface ListBase<T = any> extends ScrollViewProps { ref?: any; extraData?: "
      "any; onEndReached?: ((info: { distanceFromEnd: number }) => any) | null; "
      "onEndReachedThreshold?: number | null; onScrollToIndexFailed?: (info: { "
      "index: number; highestMeasuredFrameIndex: number; averageItemLength: number "
      "}) => any; onViewableItemsChanged?: ((info: { viewableItems: ViewToken<T>[]; "
      "changed: ViewToken<T>[] }) => any) | null; viewabilityConfig?: any; "
      "onRefresh?: (() => any) | null; refreshing?: boolean | null; inverted?: "
      "boolean | null; keyExtractor?: ((item: T, index: number) => string) | null; "
      "ItemSeparatorComponent?: any; ListEmptyComponent?: any; ListHeaderComponent?: "
      "any; ListFooterComponent?: any; ListHeaderComponentStyle?: "
      "StyleProp<ViewStyle>; ListFooterComponentStyle?: StyleProp<ViewStyle>; "
      "initialNumToRender?: number; initialScrollIndex?: number | null; "
      "maxToRenderPerBatch?: number; updateCellsBatchingPeriod?: number; "
      "windowSize?: number; }\n"
      "export interface ListProps<T = any> extends ListBase<T> { renderItem?: "
      "((info: { item: T; index: number; separators: any }) => any) | null; }\n"
      "export interface FlatListProps<T = any> extends ListProps<T> { data: "
      "ReadonlyArray<T> | null | undefined; ListItemComponent?: any; getItemLayout?: "
      "(data: any, index: number) => ItemLayout; numColumns?: number; "
      "columnWrapperStyle?: "
      "StyleProp<ViewStyle>; }\n"
      "export interface VirtualizedListProps<T = any> extends ListProps<T> { data?: "
      "any; getItemLayout?: (data: any, index: number) => ItemLayout; getItem: "
      "(data: any, index: number) => T; getItemCount: (data: any) => number; }\n"
      "export interface Section<T = any> { key?: string; title?: string; data: "
      "ReadonlyArray<T>; keyExtractor?: ((item: T, index: number) => string) | null; "
      "renderItem?: ((info: { item: T; index: number; section: any; separators: any "
      "}) => any) | null; ItemSeparatorComponent?: any; }\n"
      "export interface SectionListProps<T = any> extends ListBase<T> { sections: "
      "ReadonlyArray<any>; renderSectionHeader?: ((info: { section: any }) => any) | "
      "null; renderSectionFooter?: ((info: { section: any }) => any) | null; "
      "renderItem?: ((info: { item: T; index: number; section: any; separators: any "
      "}) => any) | null; getItemLayout?: (data: any, index: number) => ItemLayout; "
      "SectionSeparatorComponent?: any; stickySectionHeadersEnabled?: boolean; }\n"
      "interface VirtualizedSectionListProps extends SectionListProps { getItem: "
      "(data: any, index: number) => any; getItemCount: (data: any) => number; }\n"
      "export interface StyleSheetStatic { readonly hairlineWidth: number; "
      "create<T>(styles: T): T; flatten(styles: any): any; compose(a: any, b: any): "
      "any; setStyleAttributePreprocessor(property: string, process: (value: any) => "
      "any): void; absoluteFill: ViewStyle; absoluteFillObject: ViewStyle; }\n"
      "export interface PlatformStatic { OS: string; Version: number | string; "
      "isTesting: boolean; isDisableAnimations: boolean; isTV: boolean; select<T = "
      "any>(values: { [platform: string]: any }): T; constants: { Version: number | "
      "string; isTesting: boolean; isDisableAnimations?: boolean; "
      "reactNativeVersion: { major: number; minor: number; patch: number; "
      "prerelease: string | null } }; }\n"
      "export interface ScaledSize { width: number; height: number; scale: number; "
      "fontScale: number; }\n"
      "export interface NativeModuleRegistry { get<T>(name: string): T | null; "
      "getEnforcing<T>(name: string): T; }\n"
      "export type ComponentProvider = () => any;\n"
      "export interface AppParameters { rootTag: any; initialProps?: any; fabric?: "
      "boolean; }\n"
      "export type Runnable = (parameters: AppParameters, displayMode: number) => "
      "any;\n"
      "export type TaskProvider = () => (data: any) => Promise<any>;\n"
      "export type Runnables = Record<string, Runnable>;\n"
      "export interface Registry { sections: ReadonlyArray<string>; runnables: "
      "Runnables; }\n"
      "export interface AppConfig { appKey: string; component?: ComponentProvider; "
      "run?: Runnable; section?: boolean; }\n"
      "export interface AppRegistryStatic { registerComponent(key: string, provider: "
      "ComponentProvider, section?: boolean): string; registerSection(key: string, "
      "provider: ComponentProvider): any; registerRunnable(key: string, run: "
      "Runnable): string; registerConfig(items: AppConfig[]): void; getAppKeys(): "
      "string[]; getRunnable(key: string): Runnable | null | undefined; "
      "getSectionKeys(): string[]; getSections(): Runnables; getRegistry(): "
      "Registry; runApplication(key: string, parameters: AppParameters, "
      "displayMode?: number): void; setSurfaceProps(key: string, parameters: "
      "AppParameters, displayMode?: number): void; registerHeadlessTask(key: string, "
      "provider: TaskProvider): void; registerCancellableHeadlessTask(key: string, "
      "provider: TaskProvider, cancel: () => () => void): void; "
      "startHeadlessTask(id: number, key: string, data: any): void; "
      "cancelHeadlessTask(id: number, key: string): void; "
      "unmountApplicationComponentAtRootTag(tag: any): void; "
      "setWrapperComponentProvider(provider: WrapperComponentProvider): void; "
      "setRootViewStyleProvider(provider: RootViewStyleProvider): void; "
      "setComponentProviderInstrumentationHook(hook: "
      "ComponentProviderInstrumentationHook): void; }\n"
      "export interface EasingStatic { step0: EasingFunction; step1: EasingFunction; "
      "linear: EasingFunction; ease: EasingFunction; quad: EasingFunction; cubic: "
      "EasingFunction; sin: EasingFunction; circle: EasingFunction; exp: "
      "EasingFunction; bounce: EasingFunction; poly: (power: number) => "
      "EasingFunction; back: (amount?: number) => EasingFunction; elastic: "
      "(bounciness?: number) => EasingFunction; bezier: (x1: number, y1: number, x2: "
      "number, y2: number) => EasingFunction; in: (fn: EasingFunction) => "
      "EasingFunction; out: (fn: EasingFunction) => EasingFunction; inOut: (fn: "
      "EasingFunction) => EasingFunction; }\n"
      "export declare const RootTagContext: { Provider: (props: { value: any; "
      "children?: any }) => any; Consumer: (props: { children: (value: any) => any "
      "}) => any };\n"
      "export declare const ReactNativeVersion: { major: number; minor: number; "
      "patch: number; prerelease: string | null; getVersionString: () => string };\n"
      "export declare const UTFSequence: Record<string, string>;\n"
      "export declare const VirtualViewMode: { Visible: 0; Prerender: 1; Hidden: 2 };\n"
      "export declare const SectionList: (props: SectionListProps) => any;\n"
      "export declare const VirtualizedSectionList: (props: "
      "VirtualizedSectionListProps) => any;\n"
      "export declare const AppRegistry: AppRegistryStatic;\n"
      "export declare const renderApplication: (rootTag: any) => any;\n"
      "export declare const zx_view_AppRegistry: () => Element;\n"
      "export declare const LayoutAnimation: LayoutAnimationStatic;\n"
      "export interface PanResponderInstance { getInteractionHandle(): number | "
      "undefined; panHandlers: GestureResponderHandlers; }\n"
      "export declare const PanResponder: { create(config: PanResponderCallbacks): "
      "PanResponderInstance };\n"
      "export declare const usePressability: (config: PressabilityConfig | null) => "
      "any;\n"
      "export declare const findNodeHandle: (component: any) => number | null;\n"
      "export declare const requireNativeComponent: (name: string) => (props: any) "
      "=> any;\n"
      "export declare const codegenNativeComponent: (name: string, options?: { "
      "paperComponentName?: string; interfaceOnly?: boolean; excludedPlatforms?: "
      "string[] }) => (props: any) => any;\n"
      "export declare const codegenNativeCommands: (options: { supportedCommands: "
      "ReadonlyArray<string> }) => any;\n"
      "export declare const NativeComponentRegistry: { get(name: string, provider: "
      "() => any): (props: any) => any; unstable_hasStaticViewConfig(name: string): "
      "boolean };\n"
      "export declare const UIManager: UIManagerStatic;\n"
      "export declare const registerCallableModule: (name: string, factory: any) => "
      "void;\n"
      "export declare const View: (props: ViewProps) => any;\n"
      "export declare const Text: (props: TextProps) => any;\n"
      "export declare const TouchableOpacity: (props: TouchableProps) => any;\n"
      "export declare const TouchableHighlight: (props: TouchableProps) => any;\n"
      "export declare const TouchableWithoutFeedback: (props: PressableProps) => any;\n"
      "export declare const Pressable: (props: PressableProps) => any;\n"
      "export declare const Button: (props: ButtonProps) => any;\n"
      "export declare const TextInput: ((props: TextInputProps) => any) & { State: { "
      "currentlyFocusedInput(): TextInputInstance | null; currentlyFocusedField(): "
      "number | null; focusTextInput(input: TextInputInstance | null): void; "
      "blurTextInput(input: TextInputInstance | null): void } };\n"
      "export declare const Switch: (props: SwitchProps) => any;\n"
      "export declare const AssetRegistry: { registerAsset: (asset: any) => number; "
      "getAssetByID: (id: number) => any };\n"
      "export declare const RefreshControl: (props: RefreshControlProps) => any;\n"
      "export declare const ScrollView: (props: ScrollViewProps) => any;\n"
      "export declare const FlatList: <ItemT = any>(props: FlatListProps<ItemT>) => "
      "any;\n"
      "export declare const VirtualizedList: (props: VirtualizedListProps) => any;\n"
      "export declare const ImageBackground: (props: ImageBackgroundProps) => any;\n"
      "export declare const Easing: EasingStatic;\n"
      "export declare const EventEmitter: { new (): DeviceEventEmitterStatic };\n"
      "export declare const NativeEventEmitter: { new (module?: any): "
      "DeviceEventEmitterStatic };\n"
      "export declare const DeviceEventEmitter: DeviceEventEmitterStatic;\n"
      "export declare const NativeAppEventEmitter: DeviceEventEmitterStatic;\n"
      "export declare const StyleSheet: StyleSheetStatic;\n"
      "export declare const Platform: PlatformStatic;\n"
      "export declare const ErrorUtils: { setGlobalHandler(handler: (error: any, "
      "isFatal: boolean) => void): void; getGlobalHandler(): (error: any, isFatal: "
      "boolean) => void; reportError(error: any): void; reportFatalError(error: any): "
      "void; applyWithGuard(run: (...args: any[]) => any, context?: any, args?: any[] "
      "| null, unusedOnError?: null, unusedName?: string | null): any; "
      "applyWithGuardIfNeeded(run: (...args: any[]) => any, context?: any, args?: "
      "any[] | null): any; inGuard(): boolean; guard(run: (...args: any[]) => any, "
      "name?: string | null, context?: any): ((...args: any[]) => any) | null; };\n"
      "export type ErrorUtils = typeof ErrorUtils;\n"
      "export declare const LogBox: { install(): void; uninstall(): void; "
      "isInstalled(): boolean; ignoreLogs(patterns: ReadonlyArray<any>): void; "
      "ignoreAllLogs(value?: boolean): void; clearAllLogs(): void; addLog(log: any): "
      "void; addConsoleLog(level: \"warn\" | \"error\", ...args: any[]): void; "
      "addException(error: any): void; };\n"
      "export declare const Settings: { get(key: string): any; set(values: object): "
      "void; watchKeys(keys: string | string[], callback: () => void): number; "
      "clearWatch(id: number): void };\n"
      "export declare const ActionSheetIOS: { showActionSheetWithOptions(options: "
      "ActionSheetIOSOptions, callback: (index: number) => void): void; "
      "showShareActionSheetWithOptions(options: { message?: string; url?: string; "
      "subject?: string; anchor?: number; tintColor?: string; "
      "excludedActivityTypes?: string[] }, failureCallback: (error: any) => void, "
      "successCallback: (success: boolean, method?: string | null) => void): void; "
      "dismissActionSheet(): void; };\n"
      "export declare const PushNotificationIOS: PushNotificationIOSStatic;\n"
      "interface InputAccessoryViewProps extends ViewProps { backgroundColor?: "
      "ColorValue; }\n"
      "export declare const InputAccessoryView: (props: InputAccessoryViewProps) => "
      "any;\n"
      "export declare const DynamicColorIOS: (colors: DynamicColorIOSTuple) => { "
      "dynamic: DynamicColorIOSTuple };\n"
      "export declare const DevSettings: { reload(reason?: string): void; "
      "onFastRefresh(): void; "
      "addMenuItem(title: string, handler: () => any): void };\n"
      "export declare const DevMenu: { show(): void };\n"
      "export declare const Systrace: { isEnabled(): boolean; setEnabled(value: "
      "boolean): void; trace<T>(name: string | (() => string), fn: () => T, args?: "
      "any): T; beginEvent(name: string | (() => string), args?: any): void; "
      "endEvent(args?: any): void; beginAsyncEvent(name: string | (() => string), "
      "args?: any): number; endAsyncEvent(name: string | (() => string), cookie: "
      "number, args?: any): void; counterEvent(name: string | (() => string), value: "
      "number): void; };\n"
      "export declare const DrawerLayoutAndroid: (props: DrawerLayoutAndroidProps) "
      "=> any;\n"
      "export declare const Modal: (props: ModalProps) => any;\n"
      "export declare const SafeAreaView: (props: ViewProps) => any;\n"
      "export declare const KeyboardAvoidingView: (props: KeyboardAvoidingViewProps) "
      "=> any;\n"
      "export declare const ActivityIndicator: (props: ActivityIndicatorProps) => "
      "any;\n"
      "export declare const ProgressBarAndroid: (props: ProgressBarAndroidProps) => "
      "any;\n"
      "export declare const Networking: { addListener(event: string, listener: "
      "(args: any) => void, context?: any): NativeEventSubscription; "
      "sendRequest(method: string, trackingName: string | undefined, url: string, "
      "headers: any, data: any, responseType: \"text\" | \"base64\" | \"blob\", "
      "incrementalUpdates: boolean, timeout: number, callback: (requestId: number) "
      "=> void, withCredentials: boolean): void; abortRequest(requestId: number): "
      "void; clearCookies(callback: (cleared: boolean) => void): void; };\n"
      "export declare const PermissionsAndroid: { PERMISSIONS: Record<string, "
      "Permission>; RESULTS: { GRANTED: \"granted\"; DENIED: \"denied\"; "
      "NEVER_ASK_AGAIN: \"never_ask_again\" }; check(permission: Permission): "
      "Promise<boolean>; checkPermission(permission: Permission): Promise<boolean>; "
      "requestPermission(permission: Permission, rationale?: Rationale): "
      "Promise<boolean>; request(permission: Permission, rationale?: Rationale): "
      "Promise<PermissionStatus>; requestMultiple(permissions: Permission[]): "
      "Promise<Record<Permission, PermissionStatus>>; };\n"
      "export declare const Alert: { alert(title: string | null | undefined, "
      "message?: string | null, buttons?: AlertButton[], options?: AlertOptions): "
      "void; prompt(title: string | null | undefined, message?: string | null, "
      "callbackOrButtons?: AlertButton[] | ((text: string) => void) | null, type?: "
      "string | null, defaultValue?: string, keyboardType?: string, options?: "
      "AlertOptions): void; };\n"
      "export declare const ToastAndroid: { SHORT: number; LONG: number; TOP: "
      "number; BOTTOM: number; CENTER: number; show(message: string, duration: "
      "number): void; showWithGravity(message: string, duration: number, gravity: "
      "number): void; showWithGravityAndOffset(message: string, duration: number, "
      "gravity: number, xOffset: number, yOffset: number): void; };\n"
      "export declare const Vibration: { vibrate(pattern?: number | number[], "
      "repeat?: boolean): void; cancel(): void };\n"
      "export declare const Clipboard: { getString(): Promise<string>; "
      "setString(content: string): void };\n"
      "export declare const Linking: { getInitialURL(): Promise<string | null>; "
      "canOpenURL(url: string): Promise<boolean>; openURL(url: string): "
      "Promise<any>; openSettings(): Promise<void>; sendIntent(action: string, "
      "extras?: { key: string; value: string | number | boolean }[]): Promise<void>; "
      "addEventListener(type: \"url\", listener: (event: { url: string }) => any): "
      "NativeEventSubscription; addListener(type: \"url\", listener: (event: { url: "
      "string }) => any, context?: any): NativeEventSubscription; emit(type: "
      "\"url\", ...args: any[]): void; listenerCount(type: \"url\"): number; "
      "removeAllListeners(type?: \"url\" | null): void; };\n"
      "export declare const Share: { sharedAction: \"sharedAction\"; "
      "dismissedAction: \"dismissedAction\"; share(content: { title?: string; "
      "message?: string; url?: string }, options?: { dialogTitle?: string; subject?: "
      "string; tintColor?: string; excludedActivityTypes?: string[]; anchor?: number "
      "}): Promise<{ action: string; activityType?: string | null }>; };\n"
      "export declare const Keyboard: { dismiss(): void; isVisible(): boolean; "
      "metrics(): KeyboardMetrics | null | undefined; addListener(name: string, "
      "listener: (event: KeyboardEvent) => any, context?: any): "
      "NativeEventSubscription; removeAllListeners(name?: string | null): void; "
      "scheduleLayoutAnimation(event: KeyboardEvent): void; };\n"
      "export declare const Appearance: { setColorScheme(scheme: \"light\" | "
      "\"dark\" | \"auto\" | \"unspecified\" | null | undefined): void; "
      "getColorScheme(): ColorSchemeName | null; addChangeListener(listener: (event: { "
      "colorScheme: ColorSchemeName }) => any): NativeEventSubscription; };\n"
      "export declare const useColorScheme: () => ColorSchemeName | null;\n"
      "export declare const AccessibilityInfo: { isScreenReaderEnabled(): "
      "Promise<boolean>; isAccessibilityServiceEnabled(): Promise<boolean>; "
      "isReduceMotionEnabled(): Promise<boolean>; isGrayscaleEnabled(): "
      "Promise<boolean>; isInvertColorsEnabled(): Promise<boolean>; "
      "isHighTextContrastEnabled(): Promise<boolean>; isBoldTextEnabled(): "
      "Promise<boolean>; isReduceTransparencyEnabled(): Promise<boolean>; "
      "isDarkerSystemColorsEnabled(): Promise<boolean>; "
      "prefersCrossFadeTransitions(): Promise<boolean>; "
      "getRecommendedTimeoutMillis(originalTimeout: number): Promise<number>; "
      "announceForAccessibility(message: string): void; "
      "announceForAccessibilityWithOptions(message: string, options: { queue?: "
      "boolean; priority?: \"low\" | \"default\" | \"high\" }): void; "
      "setAccessibilityFocus(tag: number): void; sendAccessibilityEvent(handle: any, "
      "type: string): void; addEventListener(name: string, listener: (value: any) => "
      "any): NativeEventSubscription; };\n"
      "export declare const AppState: { readonly currentState: AppStateStatus; "
      "isAvailable: boolean; addEventListener(name: \"change\" | \"memoryWarning\" | "
      "\"blur\" | \"focus\", handler: (state: any) => any): NativeEventSubscription "
      "};\n"
      "export declare const I18nManager: { readonly isRTL: boolean; readonly "
      "doLeftAndRightSwapInRTL: boolean; allowRTL(enabled: boolean): void; "
      "forceRTL(enabled: boolean): void; swapLeftAndRightInRTL(enabled: boolean): "
      "void; getConstants(): { isRTL: boolean; doLeftAndRightSwapInRTL: boolean; "
      "localeIdentifier?: string | null }; };\n"
      "export declare const processColor: (color: any) => any;\n"
      "export declare const PlatformColor: (...names: (string | { fallback: string "
      "})[]) => string;\n"
      "export declare const Dimensions: { get(name: \"window\" | \"screen\"): "
      "ScaledSize; set(dims: any): void; addEventListener(event: \"change\", "
      "listener: (dims: { window: ScaledSize; screen: ScaledSize }) => any): "
      "NativeEventSubscription; };\n"
      "export declare const useWindowDimensions: () => ScaledSize;\n"
      "export declare const PixelRatio: { get(): number; getFontScale(): number; "
      "getPixelSizeForLayoutSize(size: number): number; roundToNearestPixel(size: "
      "number): number; startDetecting(): void };\n"
      "export declare const DeviceInfo: { getConstants(): { Dimensions: { window: "
      "ScaledSize; screen: ScaledSize } } };\n"
      "export declare const NativeModules: Record<string, any>;\n"
      "export declare const TurboModuleRegistry: NativeModuleRegistry;\n");
  zxv_declared_public();
  zxv_load("./native.css");
  make_root = zxv_import("./react.c", "react_native_root");
  wrap_component = zxv_import("./react.c", "react_component");
  state_hook = zxv_import("./react.c", "react_state");
  clone_element = zxv_import("./react.c", "react_clone");
  zx_value make_context = zxv_import("./react.c", "react_context");
  root_context = zxv_call1(make_context, zxv_number(0));
  zxv_export("RootTagContext", root_context);
  zxv_export("ReactNativeVersion", rn_version());
  zxv_export("UTFSequence", utf_sequences());
  zxv_export("VirtualViewMode", view_modes());
  section_row_view = zxv_call1(wrap_component, zxv_callback(section_row));
  zx_value sections = pure_list(section_list);
  zxv_export("SectionList", sections);
  zxv_export("VirtualizedSectionList", pure_list(virtual_sections));
  zxv_export("AppRegistry", app_registry());
  zxv_export("renderApplication", zxv_callback(app_view));
  zxv_export("zx_view_AppRegistry", zxv_callback(app_window));
  gesture_ref = zxv_import("./react.c", "react_ref");
  anim_ref = gesture_ref;
  ahead_host = zxv_undefined();
  list_ref_hook = gesture_ref;
  zxv_export("LayoutAnimation", layout_animation());
  zxv_export("useAnimatedValue", zxv_bind(anim_hook, zxv_callback(anim_value)));
  zxv_export("useAnimatedValueXY", zxv_bind(anim_hook, zxv_callback(anim_xy)));
  zxv_export("useAnimatedColor", zxv_bind(anim_hook, zxv_callback(anim_color)));
  next_pan = zxv_number(0);
  zxv_export("PanResponder", zxv_record("create", zxv_callback(pan_create)));
  zxv_export("usePressability", zxv_callback(use_pressability));
  managers = zxv_object();
  mounted_views = zxv_object();
  install_handles();
  last_handle = zxv_number(0);
  manager_layout = zxv_import("./react.c", "react_layout");
  zxv_export("findNodeHandle", zxv_callback(node_handle));
  zxv_export("requireNativeComponent", zxv_callback(require_component));
  zxv_export("codegenNativeComponent", zxv_callback(codegen_view));
  zxv_export("codegenNativeCommands", zxv_callback(codegen_commands));
  zxv_export("NativeComponentRegistry",
             zxv_record("get", zxv_callback(component_get),
                        "unstable_hasStaticViewConfig", zxv_callback(has_view),
                        "getWithFallback_DEPRECATED", zxv_callback(component_or_none),
                        "setRuntimeConfigProvider", zxv_callback(component_choose)));
  zxv_export("UIManager", manager_api());
  zxv_export("registerCallableModule", zxv_callback(register_callable));
  zx_value view_component = register_view("RCTView", zxv_callback(view)),
           text_component = register_view("RCTText", zxv_callback(text));
  plain_view = view_component;
  plain_text = text_component;
#include "native_virtual_exports.h"
  zxv_export("View", view_component);
  zxv_export("Text", text_component);
  zxv_export("TouchableOpacity",
             touch_view(zxv_call1(wrap_component, zxv_callback(touch_opacity))));
  zxv_export("TouchableHighlight",
             touch_view(zxv_call1(wrap_component, zxv_callback(touch_highlight))));
  captured_button = zxv_call1(wrap_component, zxv_callback(pressable_capture));
  captured_text = taken_over(zxv_callback(text_capture));
  captured_child = zxv_call1(wrap_component, zxv_callback(child_capture));
  zxv_export("TouchableWithoutFeedback", with_layout(zxv_callback(touch_child)));
  feedback_button = zxv_call1(wrap_component, zxv_callback(pressable_feedback));
  zxv_export("Pressable", touch_view(zxv_callback(touch_pressable)));
  zxv_export("Button", zxv_callback(titled_button));
  zx_value input_component =
      register_view("AndroidTextInput", zxv_callback(text_input));
  u_set(input_component, "State", field_state());
  zxv_export("TextInput", input_component);
  zxv_export("Switch", register_view("AndroidSwitch", zxv_callback(switch_view)));
  zxv_export("AssetRegistry", asset_registry());
  zx_value image_component = image_static();
  zxv_export("Image", image_component);
  sticky_scroll = taken_over(zxv_callback(sticky_view));
  refreshing_scroll = taken_over(zxv_callback(refresh_view));
  refresh_disc_view = zxv_call1(wrap_component, zxv_callback(refresh_disc));
  zxv_export("RefreshControl", zxv_callback(refresh_control));
  ripples = zxv_object();
  ripple_layer_view = zxv_call1(wrap_component, zxv_callback(ripple_layer));
  ripple_button = touch_native();
  zxv_export("TouchableNativeFeedback", ripple_button);
  scroll_place = zxv_import("ziran/scroll", "scrollTo");
  scroll_glide = zxv_import("ziran/scroll", "glideTo");
  list_imperative = zxv_import("./react.c", "react_imperative");
  list_cell = pure_component(zxv_callback(render_cell));
  outer_list = zxv_import("./react.c", "react_read_context");
  list_context = zxv_call1(make_context, zxv_null());
  keyboard_scroll = taken_over(zxv_callback(scroll_with_keyboard));
  zx_value scroll_component =
      register_view("RCTScrollView", zxv_callback(scroll_control));
  u_set(scroll_component, "Context", place_context);
  zxv_export("ScrollView", scroll_component);
  observers = zxv_array();
  watch_system = zxv_import("./react.c", "react_watch");
  read_window = zxv_import("./window-state.c", "windowState");
  listen_window = zxv_import("./window-state.c", "onWindowState");
  install_event_methods();
  element_getter(native_event_prototype, "target", event_view);
  element_getter(native_event_prototype, "currentTarget", event_view);
  install_touch_history();
  react_updates = zxv_import("./react.c", "react_update_count");
  react_paint = zxv_import("./react.c", "react_paint");
  anim_hosts =
      zxv_list(view_component, text_component, image_component, scroll_component);
  zx_value animated_api = motion_api(), flat = pure_list(flat_list);
  u_set(animated_api, "FlatList", anim_component(flat));
  u_set(animated_api, "SectionList", anim_component(sections));
  zxv_export("Animated", animated_api);
  zxv_export("FlatList", flat);
  zxv_export("VirtualizedList", pure_list(virtualized_list));
  zxv_export("ImageBackground", with_layout(zxv_callback(image_background)));
  zxv_export("Easing", easing());
  zx_value events = device_events();
  zxv_export("EventEmitter", zxv_callback(new_emitter));
  zxv_export("NativeEventEmitter", zxv_bind(new_native_emitter, events));
  zxv_export("DeviceEventEmitter", events);
  zxv_export("NativeAppEventEmitter", events);
  zxv_export("StyleSheet", stylesheet());
  zx_value platform_api = platform();
  ios_host = zxv_boolean(u_is(u_get(platform_api, "OS"), "ios"));
  android_host = zxv_boolean(u_is(u_get(platform_api, "OS"), "android"));
  system_effect = zxv_import("./react.c", "react_effect");
  zxv_export("Platform", platform_api);
  zxv_export("LogBox", log_box());
  zxv_export("ErrorUtils", error_utils());
  apple_events = events;
  system_events = events;
  zxv_export("Settings", preference_api());
  zxv_export("ActionSheetIOS", sheet_api());
  zxv_export("PushNotificationIOS", notification_api());
  zxv_export("InputAccessoryView", zxv_callback(input_accessory));
  zxv_export("DynamicColorIOS", zxv_callback(dynamic_color));
  developer_items = zxv_object();
  zxv_export("DevSettings",
             zxv_record("reload", optional_args(zxv_callback(reload_program)),
                        "addMenuItem", zxv_callback(add_menu_item), "onFastRefresh",
                        zxv_callback(refreshed_program)));
  zxv_export("DevMenu", zxv_record("show", zxv_callback(show_menu)));
  zxv_export("StatusBar", status_bar());
  zxv_export("Systrace", systrace());
  back_listeners = zxv_array();
  back_callback = zxv_callback(back_key);
  zxv_method2(events, "addListener", zxv_string("hardwareBackPress"),
              optional_args(zxv_callback(back_event)));
  zxv_export("BackHandler", zxv_record("addEventListener", zxv_callback(add_back),
                                       "exitApp", zxv_callback(exit_app)));
  drawer_base =
      u_get(handle_view("AndroidDrawerLayout", zxv_callback(view)), "component");
  drawer_imperative = zxv_import("./react.c", "react_imperative");
  zxv_export("DrawerLayoutAndroid",
             with_layout(zxv_call1(wrap_component, zxv_callback(drawer_view))));
  zx_value dialog = register_view("RCTModalHostView", zxv_callback(modal_box));
  u_push(anim_hosts, dialog);
  animated_dialog = anim_component(dialog);
  zxv_export("Modal", zxv_call1(wrap_component, zxv_callback(modal)));
  zxv_export("SafeAreaView", register_view("RCTSafeAreaView", zxv_callback(safe_area)));
  avoiding_box = with_layout(zxv_callback(view));
  zxv_export("KeyboardAvoidingView",
             zxv_call1(wrap_component, zxv_callback(avoiding_view)));
  zx_value indicator = zxv_call1(wrap_component, zxv_callback(progress_indicator));
  zxv_export(
      "ActivityIndicator",
      register_view("RCTActivityIndicatorView",
                    zxv_call1(wrap_component, zxv_callback(activity_indicator))));
  zxv_export("ProgressBarAndroid", register_view("AndroidProgressBar", indicator));
  zxv_export("Networking", networking(events));
#include "native_system_exports.h"
  install_modules();
  if (zxv_truth(android_host)) {
    install_android(events, toast, clipboard, appearance);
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
