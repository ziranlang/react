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
      "section", section, "index", zxv_number(index), "item", item, "footer",
      zxv_boolean(position + 1 == u_at_number(offsets, left + 1)));
}

static zx_value section_render(zx_value props, zx_value args) {
  zx_value row = u_get(u_at(args, 0), "item"), section = u_get(row, "section");
  if (u_num(row, "index") < 0 || zxv_truth(u_get(row, "footer"))) {
    zx_value fn = u_get(props, u_num(row, "index") < 0 ? "renderSectionHeader"
                                                       : "renderSectionFooter");
    return u_is_function(fn) ? zxv_call1(fn, zxv_record("section", section))
                             : zxv_null();
  }
  zx_value fn = u_get(section, "renderItem");
  if (!u_is_function(fn)) {
    fn = u_get(props, "renderItem");
  }
  return zxv_call1(fn, zxv_record("item", u_get(row, "item"), "section", section,
                                  "index", u_get(row, "index")));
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
  zx_value state = zxv_record("props", props, "offsets", offsets, "getter", getter);
  zx_value list = zxv_object();
  merge(list, props);
  u_set(list, "keyExtractor", zxv_undefined());
  u_set(list, "renderItem", zxv_bind(section_render, props));
  u_set(list, "sectionOffsets", offsets);
  zx_value sticky = u_read(props, "stickySectionHeadersEnabled");
  if (is_nothing(sticky) && !opaque) {
    sticky = zxv_boolean(u_is(u_get(system_info(), "os"), "ios"));
  }
  u_set(list, "stickySections", sticky);
  u_set(list, "stickyHeaderIndices", zxv_undefined());
  u_set(list, "ItemSeparatorComponent", zxv_undefined());
  getter = zxv_bind(section_item, state);
  u_set(made, "current",
        zxv_record("props", props, "list", list, "getter", getter, "total",
                   zxv_number(total)));
  return render_list(list, sections, getter, total);
}

static zx_value section_list(zx_value props) {
  return sections_view(props, 0);
}

static zx_value virtual_sections(zx_value props) {
  return sections_view(props, 1);
}
