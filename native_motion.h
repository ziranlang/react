/* Composite animations own each start separately. A child may synchronously
 * finish or restart its parent, so detach the token before invoking callbacks. */
static zx_value motion_finish(zx_value run, int finished) {
  zx_value owner = u_get(run, "owner"), callback = u_get(run, "callback");
  if (!zxv_equal(u_get(owner, "run"), run)) {
    return zxv_undefined();
  }
  u_set(owner, "run", zxv_undefined());
  if (!finished) {
    zx_value active = u_get(run, "active");
    for (size_t i = 0; i < u_length(active); i++) {
      if (u_is_object(u_at(active, i))) {
        zxv_method0(u_at(active, i), "stop");
      }
    }
  }
  if (u_is_function(callback)) {
    zxv_call1(callback, zxv_record("finished", zxv_boolean(finished)));
  }
  return zxv_undefined();
}

static zx_value motion_step(zx_value run, zx_value ignored);

static zx_value motion_child(zx_value binding, zx_value args) {
  zx_value run = u_get(binding, "run"), owner = u_get(run, "owner"),
           kind = u_get(owner, "kind"), options = u_get(owner, "options");
  if (!zxv_equal(run, u_get(owner, "run"))) {
    return zxv_undefined();
  }
  zxv_set(u_get(run, "active"), u_get(binding, "index"), zxv_undefined());
  if (!zxv_truth(u_get(u_at(args, 0), "finished"))) {
    if (!u_is(kind, "parallel") ||
        !zxv_equal(u_get(options, "stopTogether"), zxv_boolean(0))) {
      return motion_finish(run, 0);
    }
    u_set(run, "interrupted", zxv_boolean(1));
  }
  double n = u_num(run, "completed") + 1;
  u_number(run, "completed", n);
  if (u_is(kind, "loop")) {
    if (n == anim_num(options, "iterations", -1)) {
      return motion_finish(run, 1);
    }
    zxv_method1(zxv_delay(zxv_number(1)), "then", zxv_bind(motion_step, run));
  } else if (n >= u_length(u_get(owner, "items"))) {
    return motion_finish(run, !zxv_truth(u_get(run, "interrupted")));
  } else if (u_is(kind, "sequence")) {
    return motion_step(run, zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value motion_step(zx_value run, zx_value ignored) {
  (void)ignored;
  zx_value owner = u_get(run, "owner"), kind = u_get(owner, "kind"),
           items = u_get(owner, "items"), options = u_get(owner, "options");
  if (!zxv_equal(run, u_get(owner, "run"))) {
    return zxv_undefined();
  }
  int loop = u_is(kind, "loop");
  if (!u_length(items) || (loop && anim_num(options, "iterations", -1) == 0)) {
    return motion_finish(run, 1);
  }
  size_t first = u_is(kind, "sequence") ? (size_t)u_num(run, "completed") : 0;
  size_t end = u_is(kind, "parallel") ? u_length(items) : first + 1;
  for (size_t i = first; i < end && zxv_equal(run, u_get(owner, "run")); i++) {
    zx_value child = u_at(items, i), index = zxv_number(i);
    if (loop && !zxv_equal(u_get(options, "resetBeforeIteration"), zxv_boolean(0))) {
      zxv_method0(child, "reset");
    }
    zxv_set(u_get(run, "active"), index, child);
    zxv_method1(child, "start",
                zxv_bind(motion_child, zxv_record("run", run, "index", index)));
  }
  return zxv_undefined();
}

static zx_value motion_stop(zx_value owner, zx_value args) {
  (void)args;
  zx_value run = u_get(owner, "run");
  return u_is_object(run) ? motion_finish(run, 0) : zxv_undefined();
}

static zx_value motion_reset(zx_value owner, zx_value args) {
  motion_stop(owner, args);
  zx_value items = u_get(owner, "items");
  for (size_t i = 0; i < u_length(items); i++) {
    zxv_method0(u_at(items, i), "reset");
  }
  return zxv_undefined();
}

static zx_value motion_start(zx_value owner, zx_value args) {
  motion_stop(owner, args);
  zx_value run = zxv_record("owner", owner, "callback", u_at(args, 0), "active",
                            zxv_array(), "completed", zxv_number(0));
  u_set(owner, "run", run);
  return motion_step(run, zxv_undefined());
}

static zx_value motion_group(zx_value kind, zx_value args) {
  zx_value options = u_at(args, 1), items = u_at(args, 0);
  if (u_is(kind, "loop")) {
    items = zxv_list(items);
  }
  zx_value owner = zxv_record("kind", kind, "items", items, "options",
                              u_is_object(options) ? options : zxv_object());
  return zxv_record("start", zxv_bind(motion_start, owner), "stop",
                    zxv_bind(motion_stop, owner), "reset",
                    zxv_bind(motion_reset, owner));
}

static zx_value motion_delay(zx_value ms) {
  return anim_driver(zxv_boolean(0),
                     zxv_list(anim_value(zxv_number(0)),
                              zxv_record("delay", ms, "duration", zxv_number(0),
                                         "toValue", zxv_number(1))));
}

static zx_value motion_stagger(zx_value ms, zx_value items) {
  zx_value list = zxv_array();
  for (size_t i = 0; i < u_length(items); i++) {
    u_push(list, motion_group(
                     zxv_string("sequence"),
                     zxv_list(zxv_list(motion_delay(zxv_number(u_value_number(ms) * i)),
                                       u_at(items, i)))));
  }
  return motion_group(zxv_string("parallel"), zxv_list(list));
}

static zx_value motion_decay(zx_value node, zx_value config) {
  zx_value options = zxv_object();
  merge(options, config);
  double rate = 1 - anim_num(config, "deceleration", 0.998);
  if (rate <= 0 || rate > 1 || !zxv_is_number(u_get(config, "velocity"))) {
    zxv_throw(zxv_type_error(zxv_string("Invalid scalar decay parameters")));
  }
  u_number(options, "decayRate", rate);
  return anim_driver(zxv_boolean(0), zxv_list(node, options));
}

static void motion_map(zx_value mapping, zx_value value) {
  if (u_is_object(mapping) && u_is_function(u_get(mapping, "setValue"))) {
    zxv_method1(mapping, "setValue", value);
    return;
  }
  if (!u_is_object(mapping) && !zxv_is_array(mapping)) {
    return;
  }
  zx_value keys = zxv_keys(mapping);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i);
    motion_map(zxv_get(mapping, key), zxv_get(value, key));
  }
}

static zx_value motion_packet(zx_value state, zx_value args) {
  motion_map(u_get(state, "map"), args);
  zx_value listener = u_get(state, "listener");
  return u_is_function(listener) ? zxv_call(listener, args) : zxv_undefined();
}

static zx_value motion_event(zx_value mapping, zx_value options) {
  return zxv_bind(
      motion_packet,
      zxv_record("map", mapping, "listener",
                 u_is_object(options) ? u_get(options, "listener") : zxv_undefined()));
}

static zx_value motion_api(void) {
  zx_value api = animated();
  const char *groups[] = {"sequence", "parallel", "loop"};
  for (size_t i = 0; i < u_count(groups); i++) {
    u_set(api, groups[i], zxv_bind(motion_group, zxv_string(groups[i])));
  }
  u_set(api, "stagger", zxv_callback(motion_stagger));
  u_set(api, "delay", zxv_callback(motion_delay));
  u_set(api, "decay", zxv_callback(motion_decay));
  u_set(api, "event", optional_args(zxv_callback(motion_event)));
  return api;
}
