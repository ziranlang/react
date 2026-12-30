/* A provider is a mounted component. Values live on its render frame so
 * providers in different branches or roots never mutate a shared default. */
static void invalidate_consumers(zx_value frame, zx_value context) {
  zx_value children = u_get(frame, "children"), keys = child_keys(children);
  for (size_t i = 0, count = u_length(keys); i < count; i++) {
    zx_value child = zxv_get(children, u_at(keys, i));
    if (zxv_equal(u_get(child, "provider"), context)) {
      continue;
    }
    zx_value contexts = u_get(child, "contexts");
    if (zxv_is_array(contexts)) {
      for (size_t j = 0; j < u_length(contexts); j++) {
        if (zxv_equal(u_at(contexts, j), context)) {
          dirty(child);
          break;
        }
      }
    }
    invalidate_consumers(child, context);
  }
}

static zx_value provide(zx_value context, zx_value args) {
  zx_value props = u_at(args, 0), value = u_get(props, "value");
  if (!same_value(value, u_get(active, "provided"))) {
    invalidate_consumers(active, context);
  }
  u_set(active, "provider", context);
  u_set(active, "provided", value);
  return u_get(props, "children");
}

zx_value react_read_context(zx_value context) {
  require_render();
  if (!u_is_object(context) || !u_is_function(u_get(context, "Provider")) ||
      !u_is_function(u_get(context, "Consumer"))) {
    zxv_throw(zxv_string("Expected a ZX context value"));
  }
  zx_value contexts = u_get(active, "contexts");
  if (!zxv_is_array(contexts)) {
    contexts = zxv_array();
    u_set(active, "contexts", contexts);
  }
  u_push(contexts, context);
  /* A lazily provided context asks its providers to start with the first read. */
  zx_value observe = u_get(context, "observe");
  if (u_is_function(observe) && zxv_truth(zxv_call0(observe))) {
    dirty(active);
  }
  for (zx_value owner = active; u_is_object(owner); owner = u_get(owner, "parent")) {
    if (zxv_equal(u_get(owner, "provider"), context)) {
      return u_get(owner, "provided");
    }
  }
  return u_get(context, "initial");
}

static zx_value consume(zx_value context, zx_value args) {
  zx_value content = u_get(u_at(args, 0), "children");
  if (u_length(content) != 1) {
    zxv_throw(zxv_string("A context consumer requires one render function"));
  }
  zx_value render = u_at(content, 0);
  /* JSX puts the function behind a getter, which takes nothing. createElement doesn't.
   */
  if (!u_is_function(render)) {
    zxv_throw(zxv_string("The context consumer child must be a function"));
  }
  if (u_num(render, "length") == 0) {
    render = zxv_call0(render);
  }
  return u_is_function(render) ? zxv_call1(render, react_read_context(context))
                               : render;
}

zx_value react_context(zx_value initial) {
  zx_value context = zxv_object();
  u_set(context, "initial", initial);
  u_set(context, "Provider", react_component(zxv_bind(provide, context)));
  u_set(context, "Consumer", zxv_bind(consume, context));
  return context;
}

static zx_value forward(zx_value render, zx_value args) {
  zx_value original = u_at(args, 0), names = zxv_keys(original), props = zxv_object();
  for (size_t i = 0; i < u_length(names); i++) {
    zx_value name = u_at(names, i);
    if (!u_is(name, "ref")) {
      zxv_set(props, name, zxv_get(original, name));
    }
  }
  zx_value ref = u_get(original, "ref");
  return zxv_call2(render, props, u_is_undefined(ref) ? zxv_null() : ref);
}

zx_value react_forward(zx_value render) {
  return react_component(zxv_bind(forward, render));
}
