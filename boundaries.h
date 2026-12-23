/* Activity keeps host elements and hook state mounted while hiding its top-level
 * children. Text has no style surface and is suppressed until it is visible. */
static zx_value hide_content(zx_value child) {
  if (zxv_is_array(child)) {
    zx_value result = zxv_array();
    for (size_t i = 0; i < u_length(child); i++) {
      u_push(result, hide_content(u_at(child, i)));
    }
    return result;
  }
  if (!valid_element(child)) {
    return zxv_null();
  }
  zx_value overrides = zxv_object(), style = u_read(u_get(child, "props"), "style");
  u_set(overrides, "style",
        zxv_is_string(style) ? u_suffix(style, ";display:none!important")
                             : zxv_string("display:none!important"));
  return react_clone(child, overrides, u_get(child, "children"));
}

static zx_value activity(zx_value context, zx_value args) {
  (void)context;
  zx_value props = u_at(args, 0);
  int hidden = u_is(u_get(props, "mode"), "hidden");
  u_set(active, "hidden", zxv_boolean(hidden));
  u_set(active, "activity", zxv_boolean(1));
  if (hidden) {
    /* Hiding disconnects effects even if no dependencies changed. */
    mark_effects(active, "insertion");
  }
  if (u_is_object(u_get(active, "dom"))) {
    return u_get(props, "children");
  }
  u_set(active, "boundaryDraws", zxv_boolean(1));
  zx_value content = snapshot_children(u_get(props, "children"));
  return hidden ? hide_content(content) : content;
}

zx_value react_activity(void) {
  return react_component(zxv_bind(activity, zxv_undefined()));
}

/* The web host captures the named element before changing its DOM and reports
 * an update only for views that actually changed in the transition. */
static zx_value view_transition(zx_value context, zx_value args) {
  (void)context;
  zx_value props = u_at(args, 0);
  if (u_is_object(u_get(active, "dom"))) {
    return u_get(props, "children");
  }
  u_set(active, "boundaryDraws", zxv_boolean(1));
  zx_value content = snapshot_children(u_get(props, "children"));
  if (u_length(content) != 1 || !valid_element(u_at(content, 0))) {
    zxv_throw(zxv_string("ViewTransition requires one host element"));
  }
  zx_value name = u_get(props, "name");
  if (!zxv_is_string(name) || u_is(name, "auto")) {
    if (u_is_undefined(u_get(active, "viewName"))) {
      u_set(active, "viewName", u_number_suffix(zxv_string("zx-view-"), ++next_id, ""));
    }
    name = u_get(active, "viewName");
  }
  zx_value config = zxv_object(), overrides = zxv_object();
  u_set(config, "name", name);
  u_set(config, "onUpdate", u_get(props, "onUpdate"));
  u_set(overrides, "viewTransition", config);
  zx_value node = u_at(content, 0);
  return react_clone(node, overrides, u_get(node, "children"));
}

zx_value react_view_transition(void) {
  return react_component(zxv_bind(view_transition, zxv_undefined()));
}
