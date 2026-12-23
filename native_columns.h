/* FlatList by React Native's FlatList.js: with several columns the list below it
 * sees rows, each an array of up to numColumns items. */

static double column_count(zx_value props) {
  zx_value columns = u_read(props, "numColumns");
  return is_nothing(columns) ? 1 : u_value_number(columns);
}

static void check_flat_list(zx_value props, double columns) {
  require(!u_is_function(u_get(props, "getItem")) &&
              !u_is_function(u_get(props, "getItemCount")),
          "FlatList does not support custom data formats.");
  if (columns > 1) {
    require(!zxv_truth(u_read(props, "horizontal")),
            "numColumns does not support horizontal.");
  } else {
    require(!zxv_truth(u_get(props, "columnWrapperStyle")),
            "columnWrapperStyle not supported for single column lists");
  }
  require(!(zxv_truth(u_get(props, "onViewableItemsChanged")) &&
            zxv_truth(u_get(props, "viewabilityConfigCallbackPairs"))),
          "FlatList does not support setting both onViewableItemsChanged and "
          "viewabilityConfigCallbackPairs.");
}

/* A row stays the same array while the list has the same properties. Otherwise every
 * row would look new, and be built again, whenever the window of the list moves. */
static zx_value column_row(zx_value list, zx_value args) {
  zx_value items = u_at(args, 0), at = u_at(args, 1), rows = u_get(list, "rows"),
           row = zxv_get(rows, at);
  if (zxv_is_array(row)) {
    return row;
  }
  double columns = column_count(u_get(list, "props")), size = u_length(items),
         from = u_value_number(at) * columns;
  row = zxv_array();
  for (double i = from; i < from + columns && i < size; i++) {
    u_push(row, u_at(items, (size_t)i));
  }
  zxv_set(rows, at, row);
  return row;
}

static zx_value column_key(zx_value props, zx_value args) {
  zx_value row = u_at(args, 0), key = zxv_string("");
  double from = u_value_number(u_at(args, 1)) * column_count(props);
  for (size_t i = 0; i < u_length(row); i++) {
    key = i ? u_suffix(key, ":") : key;
    key = zxv_concat(key, zxv_to_string(item_id(props, u_at(row, i), from + i)));
  }
  return key;
}

static zx_value render_item(zx_value props, zx_value info) {
  zx_value component = u_get(props, "ListItemComponent"),
           render = u_get(props, "renderItem");
  if (zxv_truth(component)) {
    return u_element(component, info, zxv_array());
  }
  return u_is_function(render) ? zxv_call1(render, info) : zxv_null();
}

static zx_value column_render(zx_value props, zx_value args) {
  zx_value info = u_at(args, 0), row = u_get(info, "item"), cells = zxv_array();
  double from = u_num(info, "index") * column_count(props);
  for (size_t i = 0; i < u_length(row); i++) {
    zx_value cell = zxv_object();
    merge(cell, info);
    u_set(cell, "item", u_at(row, i));
    u_number(cell, "index", from + i);
    zx_value element = render_item(props, cell);
    if (!is_nothing(element)) {
      zx_value key = zxv_number(i);
      element =
          u_element(zxv_string("#fragment"), zxv_record("key", key), zxv_list(element));
      u_set(element, "key", key);
      u_push(cells, element);
    }
  }
  zx_value style = zxv_list(zxv_record("flexDirection", zxv_string("row")),
                            u_get(props, "columnWrapperStyle"));
  return view(zxv_record("style", style, "children", cells));
}

static zx_value column_tokens(zx_value props, zx_value rows) {
  zx_value tokens = zxv_array();
  double columns = column_count(props);
  for (size_t i = 0; i < u_length(rows); i++) {
    zx_value row = u_at(rows, i), items = u_get(row, "item");
    for (size_t at = 0; at < u_length(items); at++) {
      zx_value token = zxv_object(), item = u_at(items, at);
      double index = u_num(row, "index") * columns + at;
      merge(token, row);
      u_set(token, "item", item);
      u_set(token, "key", item_id(props, item, index));
      u_number(token, "index", index);
      u_push(tokens, token);
    }
  }
  return tokens;
}

static zx_value columns_visible(zx_value props, zx_value args) {
  zx_value info = u_at(args, 0);
  return zxv_call1(u_get(props, "onViewableItemsChanged"),
                   zxv_record("viewableItems",
                              column_tokens(props, u_get(info, "viewableItems")),
                              "changed", column_tokens(props, u_get(info, "changed")),
                              "viewabilityConfig", u_get(info, "viewabilityConfig")));
}

static zx_value flat_list(zx_value props) {
  zx_value items = u_read(props, "data"), before = zxv_call1(list_ref_hook, zxv_null());
  double columns = column_count(props), count = (double)u_length(items);
  check_flat_list(props, columns);
  zx_value previous = u_get(before, "current");
  require(u_is_null(previous) || column_count(previous) == columns,
          "Changing numColumns on the fly is not supported. Change the key prop on "
          "FlatList when changing the number of columns to force a fresh render of the "
          "component.");
  require(u_is_null(previous) ||
              is_nothing(u_get(previous, "onViewableItemsChanged")) ==
                  is_nothing(u_get(props, "onViewableItemsChanged")),
          "Changing onViewableItemsChanged nullability on the fly is not supported");
  u_set(before, "current", props);
  if (columns <= 1) {
    return render_list(props, items, zxv_undefined(), count);
  }
  if (zxv_equal(previous, props)) {
    zx_value list = u_get(before, "list");
    return render_list(list, items, u_get(before, "getter"), ceil(count / columns));
  }
  zx_value list = zxv_object(),
           getter =
               zxv_bind(column_row, zxv_record("props", props, "rows", zxv_object()));
  merge(list, props);
  zxv_delete_property(list, zxv_string("ListItemComponent"));
  u_set(list, "renderItem", zxv_bind(column_render, props));
  u_set(list, "keyExtractor", zxv_bind(column_key, props));
  if (u_is_function(u_get(props, "onViewableItemsChanged"))) {
    u_set(list, "onViewableItemsChanged", zxv_bind(columns_visible, props));
  }
  zx_value pairs = u_get(props, "viewabilityConfigCallbackPairs");
  if (zxv_is_array(pairs)) {
    zx_value rows = zxv_array();
    for (size_t i = 0; i < u_length(pairs); i++) {
      zx_value pair = u_at(pairs, i),
               target = zxv_record("onViewableItemsChanged",
                                   u_get(pair, "onViewableItemsChanged"), "numColumns",
                                   zxv_number(columns), "keyExtractor",
                                   u_get(props, "keyExtractor"));
      u_push(rows,
             zxv_record("viewabilityConfig", u_get(pair, "viewabilityConfig"),
                        "onViewableItemsChanged", zxv_bind(columns_visible, target)));
    }
    u_set(list, "viewabilityConfigCallbackPairs", rows);
  }
  u_set(before, "list", list);
  u_set(before, "getter", getter);
  return render_list(list, items, getter, ceil(count / columns));
}
