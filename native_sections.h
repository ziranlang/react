/* A flat index spans the section header, its backing store and the footer.
 * Resolve only rows requested by the existing scrolling window. */
static zx_value section_item(zx_value state, zx_value args) {
  zx_value sections = u_at(args, 0), getter = u_get(state, "getter");
  zx_value offsets = u_get(state, "offsets");
  size_t position = u_int(args, 1), left = 0, right = u_length(sections);
  while (left + 1 < right) {
    size_t mid = left + (right - left) / 2;
    if (u_at_number(offsets, mid) <= position) {
      left = mid;
    } else {
      right = mid;
    }
  }
  zx_value section = u_at(sections, left), data = u_get(section, "data");
  double index = position - u_at_number(offsets, left) - 1;
  zx_value key = u_get(section, "key");
  if (u_is_undefined(key)) {
    key = zxv_number(left);
  }
  zx_value suffix, item = zxv_undefined();
  if (index < 0) {
    suffix = zxv_string("header");
  } else if (position + 1 == u_at_number(offsets, left + 1)) {
    suffix = zxv_string("footer");
  } else {
    zx_value number = zxv_number(index);
    item = u_is_function(getter) ? zxv_call2(getter, data, number) : u_at(data, index);
    zx_value extractor = u_get(section, "keyExtractor");
    if (!u_is_function(extractor)) {
      extractor = u_get(u_get(state, "props"), "keyExtractor");
    }
    suffix =
        u_is_function(extractor) ? zxv_call2(extractor, item, number) : zxv_undefined();
    if (u_is_undefined(suffix) && u_is_object(item)) {
      suffix = u_get(item, "key");
    }
    if (u_is_undefined(suffix) && u_is_object(item)) {
      suffix = u_get(item, "id");
    }
    if (u_is_undefined(suffix)) {
      suffix = number;
    }
  }
  return zxv_record(
      "key", zxv_concat(u_suffix(zxv_to_string(key), ":"), zxv_to_string(suffix)),
      "section", section, "sectionIndex", zxv_number(left), "index", zxv_number(index),
      "item", item, "footer",
      zxv_boolean(position + 1 == u_at_number(offsets, left + 1)));
}

/* The part of a separator's properties that says where it stands. */
static zx_value separator_place(zx_value row, int leading) {
  return zxv_record("leadingItem", u_get(row, leading ? "leadingItem" : "item"),
                    "leadingSection", u_get(row, "leadingSection"), "section",
                    u_get(row, "section"), "trailingItem",
                    u_get(row, leading ? "item" : "trailingItem"), "trailingSection",
                    u_get(row, "trailingSection"));
}

static zx_value section_neighbor(zx_value row) {
  return zxv_get(u_get(row, "setters"), u_get(row, "previousKey"));
}

static zx_value section_lit(zx_value row, int lit) {
  zx_value change = zxv_record("highlighted", zxv_boolean(lit)),
           before = section_neighbor(row);
  zxv_call1(u_get(row, "setLeading"), change);
  zxv_call1(u_get(row, "setTrailing"), change);
  if (u_is_function(before)) {
    zxv_call1(before, change);
  }
  return zxv_undefined();
}

static zx_value section_highlight(zx_value row, zx_value args) {
  (void)args;
  return section_lit(row, 1);
}

static zx_value section_unhighlight(zx_value row, zx_value args) {
  (void)args;
  return section_lit(row, 0);
}

/* Without a separator of its own before it, a row changes the one of the row before. */
static zx_value section_update(zx_value row, zx_value args) {
  zx_value more = u_at(args, 1), before = section_neighbor(row);
  if (!u_is(u_at(args, 0), "leading")) {
    return u_is(u_at(args, 0), "trailing") && zxv_truth(u_get(row, "separator"))
               ? zxv_call1(u_get(row, "setTrailing"), more)
               : zxv_undefined();
  }
  if (zxv_truth(u_get(row, "leading"))) {
    return zxv_call1(u_get(row, "setLeading"), more);
  }
  if (u_is_function(before)) {
    zx_value look = separator_place(row, 1);
    merge(look, more);
    zxv_call1(before, look);
  }
  return zxv_undefined();
}

static zx_value section_row_gone(zx_value row, zx_value args) {
  (void)args;
  zxv_delete_property(u_get(row, "setters"), u_get(row, "cellKey"));
  return zxv_undefined();
}

static zx_value section_row_mounted(zx_value row, zx_value args) {
  (void)args;
  zxv_set(u_get(row, "setters"), u_get(row, "cellKey"), u_get(row, "setTrailing"));
  return zxv_bind(section_row_gone, row);
}

static zx_value section_separator(zx_value component, zx_value place, zx_value state) {
  zx_value look = zxv_record("highlighted", zxv_boolean(0));
  merge(look, place);
  merge(look, state);
  return chrome(component, look);
}

/* After React Native's ItemWithSeparator: an item between its separators. */
static zx_value section_row(zx_value props) {
  zx_value before = zxv_call1(state_hook, zxv_object()),
           after = zxv_call1(state_hook, zxv_object()), row = zxv_object();
  merge(row, props);
  u_set(row, "setLeading", zxv_bind(separator_set, u_at(before, 1)));
  u_set(row, "setTrailing", zxv_bind(separator_set, u_at(after, 1)));
  zxv_call2(system_effect, zxv_bind(section_row_mounted, row),
            zxv_list(u_get(row, "cellKey")));
  zx_value element =
      zxv_call1(u_get(row, "render"),
                zxv_record("item", u_get(row, "item"), "index", u_get(row, "index"),
                           "section", u_get(row, "section"), "separators",
                           zxv_record("highlight", zxv_bind(section_highlight, row),
                                      "unhighlight", zxv_bind(section_unhighlight, row),
                                      "updateProps", zxv_bind(section_update, row))));
  zx_value leading = section_separator(u_get(row, "leading"), separator_place(row, 1),
                                       u_at(before, 0)),
           separator = section_separator(u_get(row, "separator"),
                                         separator_place(row, 0), u_at(after, 0));
  return zxv_truth(u_get(row, "inverted")) ? zxv_list(separator, element, leading)
                                           : zxv_list(leading, element, separator);
}

static zx_value section_row_view;

static zx_value section_datum(zx_value state, zx_value data, double index) {
  zx_value getter = u_get(state, "getter");
  return u_is_function(getter) ? zxv_call2(getter, data, zxv_number(index))
         : index < 0           ? zxv_undefined()
                               : u_at(data, index);
}

static zx_value section_render(zx_value state, zx_value args) {
  zx_value props = u_get(state, "props"), row = u_get(u_at(args, 0), "item"),
           section = u_get(row, "section"), number = u_get(row, "index");
  double index = u_value_number(number);
  if (index < 0 || zxv_truth(u_get(row, "footer"))) {
    zx_value fn =
        u_get(props, index < 0 ? "renderSectionHeader" : "renderSectionFooter");
    return u_is_function(fn) ? zxv_call1(fn, zxv_record("section", section))
                             : zxv_null();
  }
  zx_value fn = u_get(section, "renderItem");
  if (!u_is_function(fn)) {
    fn = u_get(props, "renderItem");
  }
  zx_value between = u_get(section, "ItemSeparatorComponent"),
           around = u_get(props, "SectionSeparatorComponent");
  if (!zxv_truth(between)) {
    between = u_get(props, "ItemSeparatorComponent");
  }
  if (!zxv_truth(between) && !zxv_truth(around)) {
    return zxv_call1(fn, zxv_record("item", u_get(row, "item"), "section", section,
                                    "index", number, "separators",
                                    u_get(u_at(args, 0), "separators")));
  }
  zx_value data = u_get(section, "data"), sections = u_read(props, "sections"),
           offsets = u_get(state, "offsets");
  double place = u_num(row, "sectionIndex"),
         position = u_at_number(offsets, place) + 1 + index;
  int last = position + 2 == u_at_number(offsets, place + 1);
  zx_value previous = section_item(state, zxv_list(sections, zxv_number(position - 1)));
  zx_value cell = zxv_record(
      "render", fn, "item", u_get(row, "item"), "index", number, "section", section,
      "cellKey", u_get(row, "key"), "previousKey", u_get(previous, "key"), "setters",
      u_get(state, "setters"), "inverted", u_read(props, "inverted"));
  u_set(cell, "leading", index == 0 ? around : zxv_undefined());
  u_set(cell, "separator",
        last && zxv_truth(around) ? around
        : last                    ? zxv_undefined()
                                  : between);
  u_set(cell, "leadingItem", section_datum(state, data, index - 1));
  u_set(cell, "trailingItem", section_datum(state, data, index + 1));
  u_set(cell, "leadingSection",
        place > 0 ? u_at(sections, (size_t)place - 1) : zxv_undefined());
  u_set(cell, "trailingSection", u_at(sections, (size_t)place + 1));
  return zxv_call1(section_row_view, cell);
}

/* The rows in sight as React Native tells them: a header and a footer stand for their
 * section. The handlers of viewabilityConfigCallbackPairs get the place in the whole
 * list and the key there; onViewableItemsChanged gets those within the section. */
static zx_value section_tokens(zx_value props, zx_value rows, int whole) {
  zx_value tokens = zxv_array();
  for (size_t i = 0; i < u_length(rows); i++) {
    zx_value token = zxv_object(), row = u_get(u_at(rows, i), "item"),
             section = u_get(row, "section"), index = u_get(row, "index");
    int edge = u_value_number(index) < 0 || zxv_truth(u_get(row, "footer"));
    zx_value item = edge ? section : u_get(row, "item");
    merge(token, u_at(rows, i));
    u_set(token, "item", item);
    if (whole) {
      u_set(token, "key", u_get(row, "key"));
    } else {
      zx_value own = u_is_function(u_get(section, "keyExtractor")) ? section : props;
      u_set(token, "key", item_id(own, item, edge ? 0 : u_value_number(index)));
      u_set(token, "index", edge ? zxv_null() : index);
      u_set(token, "section", section);
    }
    u_push(tokens, token);
  }
  return tokens;
}

static zx_value sections_seen(zx_value props, zx_value args) {
  zx_value info = u_at(args, 0);
  return zxv_call1(u_get(props, "onViewableItemsChanged"),
                   zxv_record("viewableItems",
                              section_tokens(props, u_get(info, "viewableItems"), 0),
                              "changed",
                              section_tokens(props, u_get(info, "changed"), 0)));
}

static zx_value section_pair_seen(zx_value pair, zx_value args) {
  zx_value info = u_at(args, 0);
  return zxv_call1(
      u_get(pair, "onViewableItemsChanged"),
      zxv_record("viewableItems", section_tokens(pair, u_get(info, "viewableItems"), 1),
                 "changed", section_tokens(pair, u_get(info, "changed"), 1),
                 "viewabilityConfig", u_get(info, "viewabilityConfig")));
}

static void section_watchers(zx_value list, zx_value props) {
  zx_value pairs = u_get(props, "viewabilityConfigCallbackPairs");
  if (u_is_function(u_get(props, "onViewableItemsChanged"))) {
    u_set(list, "onViewableItemsChanged", zxv_bind(sections_seen, props));
  }
  if (zxv_is_array(pairs)) {
    zx_value rows = zxv_array();
    for (size_t i = 0; i < u_length(pairs); i++) {
      zx_value pair = u_at(pairs, i);
      u_push(rows,
             zxv_record("viewabilityConfig", u_get(pair, "viewabilityConfig"),
                        "onViewableItemsChanged", zxv_bind(section_pair_seen, pair)));
    }
    u_set(list, "viewabilityConfigCallbackPairs", rows);
  }
}

static zx_value sections_view(zx_value props, int opaque) {
  /* While the props stand, so do the rows made from them. */
  zx_value made = zxv_call1(list_ref_hook, zxv_null()), known = u_get(made, "current");
  if (u_is_object(known) && zxv_equal(u_get(known, "props"), props)) {
    return render_list(u_get(known, "list"), u_read(props, "sections"),
                       u_get(known, "getter"), u_num(known, "total"));
  }
  zx_value sections = u_read(props, "sections"), offsets = zxv_array();
  zx_value getter = opaque ? u_get(props, "getItem") : zxv_undefined();
  zx_value length = opaque ? u_get(props, "getItemCount") : zxv_undefined();
  if (opaque && (!u_is_function(getter) || !u_is_function(length))) {
    zxv_throw(zxv_error(zxv_string("Expected section item accessors")));
  }
  double total = 0;
  u_push(offsets, zxv_number(0));
  for (size_t i = 0; i < u_length(sections); i++) {
    zx_value data = u_get(u_at(sections, i), "data");
    zx_value count = opaque ? zxv_call1(length, data) : zxv_number(u_length(data));
    double n = u_value_number(count);
    if (!zxv_is_number(count) || !u_is_finite(n) || n < 0 || floor(n) != n ||
        n + total + 2 > 2147483647) {
      zxv_throw(zxv_error(zxv_string("Invalid section item count")));
    }
    total += n + 2;
    u_push(offsets, zxv_number(total));
  }
  zx_value setters = u_is_object(known) ? u_get(known, "setters") : zxv_object();
  zx_value state = zxv_record("props", props, "offsets", offsets, "getter", getter,
                              "setters", setters);
  zx_value list = zxv_object();
  merge(list, props);
  u_set(list, "given", props);
  u_set(list, "keyExtractor", zxv_undefined());
  u_set(list, "renderItem", zxv_bind(section_render, state));
  u_set(list, "sectionOffsets", offsets);
  zx_value sticky = u_read(props, "stickySectionHeadersEnabled");
  if (is_nothing(sticky) && !opaque) {
    sticky = zxv_boolean(u_is(u_get(system_info(), "os"), "ios"));
  }
  u_set(list, "stickySections", sticky);
  u_set(list, "stickyHeaderIndices", zxv_undefined());
  u_set(list, "ItemSeparatorComponent", zxv_undefined());
  section_watchers(list, props);
  getter = zxv_bind(section_item, state);
  u_set(made, "current",
        zxv_record("props", props, "list", list, "getter", getter, "total",
                   zxv_number(total), "setters", setters));
  return render_list(list, sections, getter, total);
}

static zx_value section_list(zx_value props) {
  return sections_view(props, 0);
}

static zx_value virtual_sections(zx_value props) {
  return sections_view(props, 1);
}
