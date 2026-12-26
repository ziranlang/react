/* Host elements carry both React's public fields and ZX's renderable tree.
 * Always copy props so cloning cannot change an earlier render. */
static zx_value copy_props(zx_value props, zx_value source, zx_value key) {
  if (u_is_object(source)) {
    zx_value keys = zxv_keys(source);
    for (size_t i = 0; i < (size_t)zxv_length(keys); i++) {
      zx_value name = u_at(keys, i), value = zxv_get(source, name);
      if (u_is(name, "key")) {
        /* A computed key in TSX is a binding, like every other computed property. */
        value = u_eval(value);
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

/* Construction and cloning each prepare private props. Only a clone has
 * an earlier element whose props precede the caller's overrides. */
static zx_value finish_element(zx_value tag, zx_value props, zx_value key,
                               zx_value children) {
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

zx_value react_element(zx_value tag, zx_value source, zx_value children) {
  zx_value props = zxv_object(), key = copy_props(props, source, zxv_null());
  return finish_element(tag, props, key, children);
}

static int valid_element(zx_value node) {
  return u_is_object(node) &&
         (zxv_is_string(u_get(node, "tag")) || u_is_function(u_get(node, "tag"))) &&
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
  zx_value key = u_get(node, "key"), tag = u_get(node, "tag"), next = zxv_object();
  copy_props(next, props, key);
  key = copy_props(next, overrides, u_is_undefined(key) ? zxv_null() : key);
  return finish_element(tag, next, key, children);
}

/* A fragment is a keyed group. Renderers mount its children under one frame so
 * a new key remounts the whole group. */
zx_value react_fragment(zx_value props) {
  return react_element(zxv_string("#fragment"), props, zxv_undefined());
}

/* A null child inside a list occupies an index. An absent list does not. */
static void flatten(zx_value nodes, zx_value list, int keep_empty) {
  if (zxv_is_array(nodes)) {
    for (size_t i = 0; i < u_length(nodes); i++) {
      flatten(u_at(nodes, i), list, keep_empty);
    }
  } else if (u_is_undefined(nodes) || u_is_null(nodes) ||
             u_is(zxv_typeof(nodes), "boolean")) {
    if (keep_empty) {
      u_push(list, zxv_null());
    }
  } else if (zxv_is_string(nodes) || zxv_is_number(nodes) || valid_element(nodes)) {
    u_push(list, nodes);
  } else if (u_is_object(nodes)) {
    zxv_throw(zxv_string("Objects are not valid as a child"));
  }
}

enum { CHILD_COUNT, CHILD_FLAT, CHILD_ONLY, CHILD_MAP, CHILD_EACH };

static zx_value visit_children(zx_value operation, zx_value args) {
  int mode = (int)zxv_as_number(operation);
  zx_value nodes = u_at(args, 0);
  if (mode == CHILD_ONLY) {
    if (!valid_element(nodes)) {
      zxv_throw(zxv_string("Children.only requires a single element"));
    }
    return nodes;
  }
  zx_value list = zxv_array();
  if (!u_is_undefined(nodes) && !u_is_null(nodes)) {
    flatten(nodes, list, mode != CHILD_FLAT);
  } else if (mode == CHILD_MAP) {
    return nodes;
  }
  if (mode == CHILD_FLAT) {
    return list;
  }
  if (mode == CHILD_COUNT) {
    return zxv_number(u_length(list));
  }
  zx_value result = zxv_array(), callback = u_at(args, 1);
  for (size_t i = 0; i < u_length(list); i++) {
    zx_value item = zxv_call2(callback, u_at(list, i), zxv_number(i));
    if (mode == CHILD_MAP) {
      if (zxv_is_array(item)) {
        flatten(item, result, 0);
      } else if (!u_is_undefined(item) && !u_is_null(item)) {
        u_push(result, item);
      }
    }
  }
  return mode == CHILD_MAP ? result : zxv_undefined();
}

zx_value react_children(void) {
  zx_value api = zxv_object();
  u_set(api, "count", zxv_bind(visit_children, zxv_number(CHILD_COUNT)));
  u_set(api, "only", zxv_bind(visit_children, zxv_number(CHILD_ONLY)));
  u_set(api, "toArray", zxv_bind(visit_children, zxv_number(CHILD_FLAT)));
  u_set(api, "forEach", zxv_bind(visit_children, zxv_number(CHILD_EACH)));
  u_set(api, "map", zxv_bind(visit_children, zxv_number(CHILD_MAP)));
  return api;
}
