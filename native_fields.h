/* Properties of a TextInput that the element below it knows by another name. */

/* React Native's keyboard types and the input modes of the web. A mode wins. */
static zx_value input_mode(zx_value props) {
  static const char *const modes[][2] = {
      {"number-pad", "numeric"}, {"decimal-pad", "decimal"}, {"numeric", "decimal"},
      {"phone-pad", "tel"},      {"email-address", "email"}, {"url", "url"},
      {"web-search", "search"}};
  zx_value mode = u_read(props, "inputMode"), keyboard = u_read(props, "keyboardType");
  if (zxv_is_string(mode)) {
    return mode;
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

static zx_value selection_changed(zx_value handler, zx_value args) {
  double anchor = u_num(u_at(args, 0), "anchor"), caret = u_num(u_at(args, 0), "caret");
  zx_value selection = zxv_record("start", zxv_number(fmin(anchor, caret)), "end",
                                  zxv_number(fmax(anchor, caret)));
  zxv_call1(handler, zxv_record("nativeEvent", zxv_record("selection", selection)));
  return zxv_undefined();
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

static void field_props(zx_value out, zx_value props) {
  zx_value length = u_read(props, "maxLength"),
           complete = u_read(props, "autoComplete"), lines = u_read(props, "rows"),
           only = u_read(props, "readOnly"), select = u_get(props, "onSelectionChange"),
           style = zxv_object();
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
    u_set(out, "autoComplete",
          u_is(complete, "password")       ? zxv_string("current-password")
          : u_is(complete, "password-new") ? zxv_string("new-password")
          : u_is(complete, "sms-otp")      ? zxv_string("one-time-code")
                                           : complete);
  }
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
  if (u_is_function(select)) {
    u_set(out, "onSelectionChange", zxv_bind(selection_changed, select));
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
  if (zxv_truth(u_read(props, "caretHidden"))) {
    caret = zxv_string("transparent");
  }
  if (zxv_is_string(caret)) {
    u_set(style, "caretColor", caret);
  }
  if (zxv_is_string(u_read(props, "textAlign"))) {
    u_set(style, "textAlign", u_read(props, "textAlign"));
  }
  if (u_length(zxv_keys(style))) {
    add_style(out, style);
  }
}
