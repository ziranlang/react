/* The scroll view of a list as a view of its own, which its reference hands out. Most
 * lists never tell of it, so it exists from the first question on. */
static zx_value list_host(zx_value state) {
  zx_value host = u_get(state, "host"), id = u_get(state, "id");
  if (!u_is_object(host)) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    int nested = u_is_object(u_get(state, "outer"));
    host = with_prototype(zxv_record("_nativeTag", last_handle, "events", zxv_object(),
                                     "_name",
                                     zxv_string(nested ? "RCTView" : "RCTScrollView"),
                                     "applyAnimated", zxv_bind(list_restyled, state)),
                          nested ? element_prototype : scroll_prototype);
    u_set(state, "host", host);
  }
  u_set(host, "_horizontal", u_get(state, "horizontal"));
  u_set(host, "_id", id);
  u_set(host, "id", zxv_equal(id, u_get(state, "name")) ? zxv_string("") : id);
  if (!zxv_truth(u_get(state, "gone"))) {
    zxv_set(mounted_views, zxv_to_string(u_get(host, "_nativeTag")), host);
    zxv_set(mounted_ids, id, host);
  }
  return host;
}

static void list_host_gone(zx_value state) {
  zx_value host = u_get(state, "host");
  if (!u_is_object(host)) {
    return;
  }
  zxv_set(mounted_views, zxv_to_string(u_get(host, "_nativeTag")), zxv_undefined());
  if (zxv_equal(zxv_get(mounted_ids, u_get(host, "_id")), host)) {
    zxv_set(mounted_ids, u_get(host, "_id"), zxv_undefined());
  }
}

static zx_value list_native_ref(zx_value state, zx_value args) {
  (void)args;
  return list_host(state);
}

static zx_value list_responder(zx_value state, zx_value args) {
  (void)args;
  return scroll_responder(zxv_undefined(), zxv_list(list_host(state)));
}

static zx_value list_node(zx_value state, zx_value args) {
  (void)args;
  return node_handle(list_host(state));
}

static zx_value list_flash(zx_value state, zx_value args) {
  (void)args;
  return scroll_ref_flash(zxv_undefined(), zxv_list(list_host(state)));
}

static zx_value list_native_props(zx_value state, zx_value args) {
  return ref_native_props(zxv_undefined(), zxv_list(list_host(state), u_at(args, 0)));
}

/* The properties as the program gave them last. */
static zx_value list_props(zx_value state, zx_value args) {
  (void)args;
  zx_value props = u_get(state, "props"), given = u_get(props, "given");
  return u_is_object(given) ? given : props;
}

static void list_views(zx_value handle, zx_value state) {
  zxv_define_property(handle, zxv_string("props"),
                      zxv_record("get", zxv_bind(list_props, state)));
  if (!zxv_is_array(u_get(state, "offsets"))) {
    u_set(handle, "getNativeScrollRef", zxv_bind(list_native_ref, state));
  }
  u_set(handle, "getScrollResponder", zxv_bind(list_responder, state));
  u_set(handle, "getScrollableNode", zxv_bind(list_node, state));
  u_set(handle, "flashScrollIndicators", zxv_bind(list_flash, state));
  u_set(handle, "setNativeProps", zxv_bind(list_native_props, state));
}
