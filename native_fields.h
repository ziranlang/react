/* Properties of a TextInput that the element below it knows by another name. */

/* A form filler knows a field by the name of the web, not by that of Android. */
static zx_value completion(zx_value name) {
  static const char *const names[][2] = {{"password", "current-password"},
                                         {"password-new", "new-password"},
                                         {"sms-otp", "one-time-code"},
                                         {"name-given", "given-name"},
                                         {"name-middle", "additional-name"},
                                         {"name-family", "family-name"},
                                         {"name-prefix", "honorific-prefix"},
                                         {"name-suffix", "honorific-suffix"},
                                         {"birthdate-full", "bday"},
                                         {"birthdate-day", "bday-day"},
                                         {"birthdate-month", "bday-month"},
                                         {"birthdate-year", "bday-year"},
                                         {"gender", "sex"},
                                         {"postal-address-region", "address-line1"},
                                         {"postal-address-locality", "address-line2"},
                                         {"postal-address-country", "country"}};
  for (size_t i = 0; i < u_count(names); i++) {
    if (u_is(name, names[i][0])) {
      return zxv_string(names[i][1]);
    }
  }
  return name;
}

/* React Native's keyboard types and the input modes of the web. A mode wins. */
static zx_value input_mode(zx_value props) {
  static const char *const modes[][2] = {
      {"number-pad", "numeric"}, {"decimal-pad", "decimal"}, {"numeric", "decimal"},
      {"phone-pad", "tel"},      {"email-address", "email"}, {"url", "url"},
      {"web-search", "search"}};
  zx_value mode = u_read(props, "inputMode"), keyboard = u_read(props, "keyboardType");
  if (zxv_is_string(mode)) {
    /* A search has the usual keyboard. Only its return key differs, by enterKeyHint. */
    return u_is(mode, "search") ? zxv_string("text") : mode;
  }
  if (zxv_equal(u_read(props, "showSoftInputOnFocus"), zxv_boolean(0))) {
    return zxv_string("none");
  }
  for (size_t i = 0; i < u_count(modes); i++) {
    if (u_is(keyboard, modes[i][0])) {
      return zxv_string(modes[i][1]);
    }
  }
  return zxv_undefined();
}

/* What a field was asked last. The numbers grow over all fields of the program. */
static int selections;

static void ask_selection(zx_value state, double start, double end) {
  u_number(state, "asked", ++selections);
  u_number(state, "start", start);
  u_number(state, "end", end);
}

static zx_value redraw_field(zx_value state) {
  double turn = u_num(state, "turn") + 1;
  u_number(state, "turn", turn);
  return zxv_call1(u_get(state, "redraw"), zxv_number(turn));
}

static zx_value selection_changed(zx_value state, zx_value args) {
  double anchor = u_num(u_at(args, 0), "anchor"), caret = u_num(u_at(args, 0), "caret");
  zx_value props = u_get(state, "props"), handler = u_get(props, "onSelectionChange"),
           selection = zxv_record("start", zxv_number(fmin(anchor, caret)), "end",
                                  zxv_number(fmax(anchor, caret)));
  if (u_is_function(handler)) {
    zxv_call1(handler, field_event(state, "onSelectionChange",
                                   zxv_record("selection", selection), EVENT_DIRECT));
  }
  merge(state, selection);
  if (u_is_object(u_read(props, "selection"))) {
    redraw_field(state);
  }
  return zxv_undefined();
}

/* The selection property holds against the reader's own selection, as in React Native.
 */
static void field_selection(zx_value out, zx_value props, zx_value state) {
  zx_value asked = u_read(props, "selection");
  if (u_is_object(asked)) {
    double start = u_num(asked, "start");
    zx_value last = u_get(asked, "end");
    double end = zxv_is_number(last) ? u_value_number(last) : start;
    if (!zxv_equal(u_get(state, "start"), zxv_number(start)) ||
        !zxv_equal(u_get(state, "end"), zxv_number(end))) {
      ask_selection(state, start, end);
    }
  }
  int all = zxv_truth(u_read(props, "selectTextOnFocus"));
  if (!all && u_is_undefined(u_get(state, "asked"))) {
    return;
  }
  zx_value text = u_number_suffix(zxv_string(""), u_num(state, "asked"), " ");
  text = u_number_suffix(text, u_num(state, "start"), " ");
  text = u_number_suffix(text, u_num(state, "end"), all ? " 1" : " 0");
  u_set(out, "textSelection", text);
}

/* The words of a text and of the texts in it. */
static zx_value child_words(zx_value child) {
  child = u_eval(child);
  if (zxv_is_string(child) || zxv_is_number(child)) {
    return zxv_to_string(child);
  }
  zx_value words = zxv_string(""), parts = u_is_object(child) && !zxv_is_array(child)
                                               ? content(u_get(child, "props"))
                                               : child;
  for (size_t i = 0; zxv_is_array(parts) && i < u_length(parts); i++) {
    words = zxv_concat(words, child_words(u_at(parts, i)));
  }
  return words;
}

/* A field can have its text as children. The reader changes it until they change. */
static zx_value field_children(zx_value props, zx_value state, zx_value first) {
  zx_value children = content(props);
  if (!u_length(children)) {
    return first;
  }
  if (!is_nothing(u_read(props, "value"))) {
    zxv_throw(zxv_error(zxv_string("Cannot specify both value and children.")));
  }
  zx_value words = child_words(children), last = u_get(state, "words");
  if (!u_is_undefined(last) && !zxv_equal(last, words)) {
    u_set(state, "cleared", zxv_concat(first, words));
    u_set(state, "clearedAt", u_read(props, "value"));
  }
  u_set(state, "words", words);
  return zxv_concat(first, words);
}

/* clear() empties the field once; what the reader types afterwards stays. */
static void field_text(zx_value out, zx_value props, zx_value state, zx_value first) {
  zx_value value = u_read(props, "value"), cleared = u_get(state, "cleared");
  if (!u_is_undefined(cleared) && !zxv_equal(value, u_get(state, "clearedAt"))) {
    cleared = zxv_undefined();
    u_set(state, "cleared", cleared);
  }
  if (!u_is_undefined(cleared)) {
    u_set(out, "value", cleared);
  } else if (!u_is_undefined(value)) {
    u_set(out, "value", value);
    u_set(state, "last", value);
  } else {
    u_set(out, "defaultValue", first);
  }
}

static zx_value field_input(zx_value state, zx_value args) {
  if (!u_is_undefined(u_get(state, "cleared"))) {
    int controlled = !u_is_undefined(u_read(u_get(state, "props"), "value"));
    u_set(state, "cleared", controlled ? zxv_undefined() : u_at(args, 0));
    redraw_field(state);
  }
  return input_event(state, args);
}

static zx_value ref_clear(zx_value unused, zx_value args) {
  (void)unused;
  zx_value state = u_get(u_at(args, 0), "_field");
  if (u_is_object(state)) {
    u_set(state, "cleared", zxv_string(""));
    u_set(state, "clearedAt", u_read(u_get(state, "props"), "value"));
    u_set(state, "last", zxv_string(""));
    redraw_field(state);
  }
  return zxv_undefined();
}

static zx_value ref_select(zx_value unused, zx_value args) {
  (void)unused;
  zx_value state = u_get(u_at(args, 0), "_field");
  if (u_is_object(state)) {
    ask_selection(state, u_value_number(u_at(args, 1)), u_value_number(u_at(args, 2)));
    redraw_field(state);
  }
  return zxv_undefined();
}

static zx_value ref_focused(zx_value unused, zx_value args) {
  (void)unused;
  return zxv_boolean(zxv_truth(u_get(u_get(u_at(args, 0), "_field"), "focused")));
}

/* A field answers to a contact like any touchable. */
static void field_presses(zx_value out, zx_value props) {
  zx_value own = zxv_object(),
           config = zxv_record("onPress", u_get(props, "onPress"), "onPressIn",
                               u_get(props, "onPressIn"), "onPressOut",
                               u_get(props, "onPressOut"));
  merge(own, props);
  merge(own, use_pressability(config));
  u_set(out, "onResponder", zxv_bind(view_responds, own));
}

/* Where the text of a field stands if the field is higher. A style can say it, too. */
static zx_value vertical_place(zx_value props) {
  static const char *const places[][2] = {
      {"top", "start"}, {"center", "center"}, {"middle", "center"}, {"bottom", "end"}};
  zx_value look = flatten(u_read(props, "style"));
  look = u_is_object(look) ? look : zxv_object();
  zx_value given[] = {u_read(look, "verticalAlign"), u_read(look, "textAlignVertical"),
                      u_read(props, "textAlignVertical")};
  for (size_t i = 0; i < u_count(given); i++) {
    for (size_t j = 0; j < u_count(places); j++) {
      if (u_is(given[i], places[j][0])) {
        return zxv_string(places[j][1]);
      }
    }
  }
  return zxv_undefined();
}

/* What only the text field of Android knows, as "name=value;". The text for the return
 * key comes last because it can have any character. */
static zx_value process_color(zx_value input);

static void field_options(zx_value out, zx_value props) {
  zx_value text = zxv_string(""), fill = u_read(props, "importantForAutofill"),
           color = u_read(props, "selectionHandleColor"),
           label = u_read(props, "returnKeyLabel");
  if (zxv_truth(u_read(props, "contextMenuHidden"))) {
    text = u_suffix(text, "menu=off;");
  }
  if (zxv_truth(u_read(props, "disableFullscreenUI"))) {
    text = u_suffix(text, "fullscreen=off;");
  }
  if (zxv_is_string(fill) && !u_is(fill, "auto")) {
    text = u_suffix(zxv_concat(u_suffix(text, "autofill="), fill), ";");
    if (u_is(fill, "no") || u_is(fill, "noExcludeDescendants")) {
      u_set(out, "autoComplete", zxv_string("off"));
    }
  }
  zx_value drops = u_read(props, "experimental_acceptDragAndDropTypes");
  if (zxv_is_array(drops)) {
    text = u_suffix(text, "drops=");
    for (size_t i = 0; i < u_length(drops); i++) {
      text = zxv_concat(i ? u_suffix(text, ",") : text, zxv_to_string(u_at(drops, i)));
    }
    text = u_suffix(text, ";");
  }
  if (!is_nothing(color)) {
    color = process_color(color);
    if (zxv_is_number(color)) {
      text = u_suffix(zxv_concat(u_suffix(text, "handle="), zxv_to_string(color)), ";");
    }
  }
  if (zxv_is_string(label) && zxv_length(label)) {
    text = zxv_concat(u_suffix(text, "label="), label);
  }
  if (zxv_length(text)) {
    u_set(out, "editorOptions", text);
  }
}

/* A padding of a field as its style has it, or USUAL. SIDE and its weaker names. */
static zx_value field_padding(zx_value style, const char *const names[4],
                              double usual) {
  for (size_t i = 0; i < 4; i++) {
    zx_value value = u_get(style, names[i]);
    if (zxv_is_number(value)) {
      return u_suffix(value, "px");
    }
    if (zxv_is_string(value)) {
      return value;
    }
  }
  return u_suffix(zxv_number(usual), "px");
}

static zx_value known_drawables;

/* A picture among the resources of an Android app, at the left of a field. Its text
 * begins after the picture and inlineImagePadding, which Android counts in pixels. */
static void inline_image(zx_value style, zx_value props) {
  static const char *const left[] = {"paddingLeft", "paddingStart", "paddingHorizontal",
                                     "padding"};
  static const char *const top[] = {"paddingTop", "paddingBlockStart",
                                    "paddingVertical", "padding"};
  static const char *const bottom[] = {"paddingBottom", "paddingBlockEnd",
                                       "paddingVertical", "padding"};
  zx_value name = u_read(props, "inlineImageLeft"),
           gap = u_read(props, "inlineImagePadding"), own = zxv_object();
  if (!zxv_is_string(name) || !u_length(name) || !zxv_truth(android_host)) {
    return;
  }
  if (!u_is_object(known_drawables)) {
    known_drawables = zxv_object();
  }
  zx_value image = zxv_get(known_drawables, name);
  if (u_is_undefined(image)) {
    image = host_sync(zxv_string("drawable"), zxv_list(name));
    zxv_set(known_drawables, name, is_nothing(image) ? zxv_null() : image);
  }
  if (is_nothing(image)) {
    return;
  }
  merge(own, u_read(props, "style"));
  zx_value from = field_padding(own, left, 4), width = u_get(image, "width"),
           room = zxv_number(u_value_number(width) +
                             (zxv_is_number(gap) ? u_value_number(gap) / scale() : 0)),
           middle =
               zxv_concat(u_suffix(from, " calc(50% + ("), field_padding(own, top, 10));
  middle = zxv_concat(u_suffix(middle, " - "), field_padding(own, bottom, 11));
  u_set(style, "paddingLeft",
        u_suffix(zxv_concat(u_suffix(zxv_concat(zxv_string("calc("), from), " + "),
                            zxv_to_string(room)),
                 "px)"));
  u_set(style, "backgroundImage",
        u_suffix(zxv_concat(zxv_string("url(\""), u_get(image, "uri")), "\")"));
  u_set(style, "backgroundRepeat", zxv_string("no-repeat"));
  u_set(style, "backgroundPosition", u_suffix(middle, ") / 2)"));
  u_set(style, "backgroundSize",
        u_suffix(
            zxv_concat(u_suffix(width, "px "), zxv_to_string(u_get(image, "height"))),
            "px"));
}

static void field_props(zx_value out, zx_value props) {
  zx_value length = u_read(props, "maxLength"),
           complete = u_read(props, "autoComplete"), lines = u_read(props, "rows"),
           only = u_read(props, "readOnly"), style = zxv_object();
  /* React Native lets readOnly replace editable. */
  if (zxv_truth(u_is_undefined(only) || u_is_null(only)
                    ? zxv_boolean(zxv_equal(u_read(props, "editable"), zxv_boolean(0)))
                    : only)) {
    u_set(out, "disabled", zxv_boolean(1));
  }
  if (zxv_is_number(length)) {
    u_set(out, "maxLength", length);
  }
  if (zxv_truth(u_read(props, "autoFocus"))) {
    u_set(out, "autoFocus", zxv_boolean(1));
  }
  if (zxv_is_string(complete)) {
    u_set(out, "autoComplete", completion(complete));
  }
  field_options(out, props);
  u_set(out, "inputMode", input_mode(props));
  zx_value capitals = u_read(props, "autoCapitalize"),
           correct = u_read(props, "autoCorrect"), key = u_read(props, "enterKeyHint");
  u_set(out, "autoCapitalize",
        zxv_truth(capitals) ? capitals : zxv_string("sentences"));
  if (zxv_equal(correct, zxv_boolean(1)) || zxv_equal(correct, zxv_boolean(0))) {
    u_set(out, "autoCorrect", zxv_string(zxv_truth(correct) ? "on" : "off"));
  }
  if (!zxv_is_string(key)) {
    key = u_read(props, "returnKeyType");
    key = u_is(key, "default") || !zxv_is_string(key) ? zxv_string("done") : key;
  }
  if (!is_multiline(props) || return_key(props, 1) != RETURN_NEWLINE) {
    u_set(out, "enterKeyHint", u_is(key, "none") ? zxv_string("enter") : key);
  }
  if (!zxv_is_number(lines)) {
    lines = u_read(props, "numberOfLines");
  }
  if (is_multiline(props)) {
    u_set(out, "rows", zxv_is_number(lines) ? lines : zxv_number(1));
  }
  zx_value place = vertical_place(props);
  if (zxv_is_string(place)) {
    u_set(style, "alignContent", place);
  }
  /* The cursor has the color of a selection unless it has its own. */
  zx_value caret = color_css(u_read(props, "cursorColor"));
  if (!zxv_is_string(caret)) {
    caret = color_css(u_read(props, "selectionColor"));
  }
  selected_color(out, props);
  if (zxv_truth(u_read(props, "caretHidden"))) {
    caret = zxv_string("transparent");
  }
  if (zxv_is_string(caret)) {
    u_set(style, "caretColor", caret);
  }
  if (zxv_is_string(u_read(props, "textAlign"))) {
    u_set(style, "textAlign", u_read(props, "textAlign"));
    begin_text(style);
  }
  inline_image(style, props);
  if (u_length(zxv_keys(style))) {
    add_style(out, style);
  }
}
