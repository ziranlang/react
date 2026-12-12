/* Host elements carry both React's public fields and ZX's renderable tree.
 * Always copy props so cloning cannot change an earlier render. */
static zx_value copy_props(zx_value props, zx_value source, zx_value key) {
  if (u_is_object(source)) {
    zx_value keys = zxv_keys(source);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value name = u_at(keys, i), value = zxv_get(source, name);
      if (u_is(name, "key")) {
        if (!u_is_undefined(value)) {
          key = zxv_to_string(value);
        }
      } else {
        zxv_set(props, name, value);
      }
    }
  }
  return key;
}

static zx_value element(zx_value tag, zx_value original, zx_value key,
                        zx_value overrides, zx_value children) {
  zx_value props = zxv_object();
  copy_props(props, original, key);
  key = copy_props(props, overrides, key);
  if (!u_is_undefined(children)) {
    u_set(props, "children", children);
  }
  zx_value content = u_get(props, "children");
  zx_value node =
      u_element(tag, props, zxv_is_array(content) ? content : u_children(content));
  u_set(node, "type", tag);
  u_set(node, "key", key);
  return node;
}

zx_value react_element(zx_value tag, zx_value props, zx_value children) {
  return element(tag, zxv_undefined(), zxv_null(), props, children);
}

static int valid_element(zx_value node) {
  return u_is_object(node) && zxv_is_string(u_get(node, "tag")) &&
         u_is_object(u_get(node, "props")) && zxv_is_array(u_get(node, "children"));
}

zx_value react_valid(zx_value node) {
  return zxv_boolean(valid_element(node));
}

zx_value react_clone(zx_value node, zx_value overrides, zx_value children) {
  if (!valid_element(node)) {
    zxv_throw(zxv_string("cloneElement requires a ZX element"));
  }
  zx_value props = u_get(node, "props");
  if (u_is_undefined(children) && u_is_undefined(u_get(props, "children")) &&
      (!u_is_object(overrides) || u_is_undefined(u_get(overrides, "children")))) {
    children = u_get(node, "children");
  }
  zx_value key = u_get(node, "key");
  return element(u_get(node, "tag"), props, u_is_undefined(key) ? zxv_null() : key,
                 overrides, children);
}

zx_value react_fragment(zx_value props) {
  return u_get(props, "children");
}
