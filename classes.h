/* A class instance belongs to the same keyed lifetime as a function component.
 * Queue partial updates so multiple updaters observe each other's results while
 * a handler reading this.state continues to see its committed snapshot. */
static zx_value set_class_state(zx_value slot, zx_value args) {
  if (zxv_truth(u_get(u_get(slot, "owner"), "mounted"))) {
    u_push(u_get(slot, "updates"), args);
    dirty(u_get(slot, "owner"));
  }
  return zxv_undefined();
}

/* A forced update skips shouldComponentUpdate and keeps the current state. */
static zx_value force_class_update(zx_value slot, zx_value args) {
  if (zxv_truth(u_get(u_get(slot, "owner"), "mounted"))) {
    zx_value update = zxv_array();
    u_push(update, zxv_undefined());
    u_push(update, u_at(args, 0));
    u_push(u_get(slot, "updates"), update);
    u_set(slot, "forced", zxv_boolean(1));
    dirty(u_get(slot, "owner"));
  }
  return zxv_undefined();
}

static void merge_fields(zx_value target, zx_value source) {
  if (u_is_object(source)) {
    zx_value keys = zxv_keys(source);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      zxv_set(target, key, zxv_get(source, key));
    }
  }
}

static zx_value class_commit(zx_value events, zx_value args) {
  (void)args;
  zx_value handler = u_get(events, "handler");
  if (u_is_function(handler)) {
    if (zxv_truth(u_get(events, "mount"))) {
      zxv_call0(handler);
    } else {
      zxv_call2(handler, u_get(events, "props"), u_get(events, "state"));
    }
  }
  zx_value updates = u_get(events, "updates");
  for (size_t i = 0; i < u_length(updates); i++) {
    zx_value callback = u_at(u_at(updates, i), 1);
    if (u_is_function(callback)) {
      zxv_call0(callback);
    }
  }
  return zxv_undefined();
}

static zx_value class_render(zx_value descriptor, zx_value args) {
  zx_value slot = hook("class"), props = u_at(args, 0);
  zx_value self = u_get(slot, "self");
  int mount = u_is_undefined(self);
  if (mount) {
    self = zxv_object();
    u_set(slot, "self", self);
    u_set(slot, "updates", zxv_array());
    u_set(self, "props", props);
    u_set(self, "setState", zxv_bind(set_class_state, slot));
    u_set(self, "forceUpdate", zxv_bind(force_class_update, slot));
    if (zxv_truth(u_get(descriptor, "pure"))) {
      u_set(self, "isPureReactComponent", zxv_boolean(1));
    }
    zxv_call1(u_get(descriptor, "initialize"), self);
    u_set(slot, "cleanup", u_get(self, "componentWillUnmount"));
  }
  zx_value prior = u_get(self, "state"), state = prior;
  zx_value updates = u_get(slot, "updates"), previous = u_get(self, "props");
  u_set(slot, "updates", zxv_array());
  for (size_t i = 0; i < u_length(updates); i++) {
    zx_value patch = u_at(u_at(updates, i), 0);
    if (u_is_function(patch)) {
      patch = zxv_call2(patch, state, props);
    }
    if (!u_is_undefined(patch) && !u_is_null(patch)) {
      if (!u_is_object(patch)) {
        zxv_throw(zxv_string("setState requires a state object or updater"));
      }
      zx_value merged = zxv_object();
      merge_fields(merged, state);
      merge_fields(merged, patch);
      state = merged;
    }
  }
  u_set(active, "boundaryDraws", zxv_boolean(1));
  int render = 1, forced = zxv_truth(u_get(slot, "forced"));
  u_set(slot, "forced", zxv_boolean(0));
  zx_value should = u_get(self, "shouldComponentUpdate");
  if (forced) {
    /* The caller changed something React cannot see. */
  } else if (!mount && u_is_function(should)) {
    render = zxv_truth(zxv_call2(should, props, state));
  } else if (!mount && zxv_truth(u_get(descriptor, "pure")) && u_length(updates)) {
    render =
        !same_props(previous, props, zxv_undefined()) ||
        (!same_value(prior, state) && (!u_is_object(prior) || !u_is_object(state) ||
                                       !same_props(prior, state, zxv_undefined())));
  }
  u_set(self, "props", props);
  u_set(self, "state", state);
  zx_value events = zxv_object();
  u_set(events, "mount", zxv_boolean(mount));
  u_set(events, "updates", updates);
  u_set(events, "props", previous);
  u_set(events, "state", prior);
  if (render) {
    u_set(events, "handler",
          mount ? u_get(self, "componentDidMount") : u_get(self, "componentDidUpdate"));
    u_set(slot, "view",
          u_is_object(u_get(active, "dom"))
              ? zxv_call0(u_get(self, "render"))
              : snapshot_children(zxv_call0(u_get(self, "render"))));
  } else {
    u_set(active, "next", u_get(active, "children"));
  }
  if (u_length(updates) || u_is_function(u_get(events, "handler"))) {
    enqueue(zxv_object(), "layout", zxv_bind(class_commit, events));
  }
  return u_get(slot, "view");
}

static zx_value extend_class(zx_value pure, zx_value args) {
  zx_value descriptor = zxv_object();
  u_set(descriptor, "initialize", u_at(args, 0));
  u_set(descriptor, "pure", pure);
  zx_value render = zxv_bind(class_render, descriptor);
  return zxv_truth(pure) ? react_pure(render, zxv_undefined())
                         : react_component(render);
}

zx_value react_base_class(zx_value pure) {
  zx_value base = zxv_object();
  u_set(base, "extend", zxv_bind(extend_class, pure));
  return base;
}
