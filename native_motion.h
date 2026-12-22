/* Composite animations follow React Native's rules, including what a stop, a reset or
 * a second start does to a group that is already part of the way through. */
static zx_value motion_done(zx_value callback, zx_value result) {
  return u_is_function(callback) ? zxv_call1(callback, result) : zxv_undefined();
}

static zx_value motion_finished(void) {
  return zxv_record("finished", zxv_boolean(1));
}

static zx_value sequence_next(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), items = u_get(owner, "items"),
           result = u_at(args, 0);
  if (!zxv_truth(u_get(result, "finished"))) {
    return motion_done(u_get(binding, "callback"), result);
  }
  double current = u_num(owner, "current") + 1;
  if (current == u_length(items)) {
    u_number(owner, "current", 0);
    return motion_done(u_get(binding, "callback"), result);
  }
  u_number(owner, "current", current);
  return zxv_method1(zxv_get(items, zxv_number(current)), "start",
                     zxv_bind(sequence_next, binding));
}

static zx_value motion_stop(zx_value owner, zx_value args) {
  (void)args;
  zx_value kind = u_get(owner, "kind"), items = u_get(owner, "items"),
           ended = u_get(owner, "ended");
  if (u_is(kind, "sequence")) {
    zx_value item = zxv_get(items, u_get(owner, "current"));
    return u_is_object(item) ? zxv_method0(item, "stop") : zxv_undefined();
  }
  if (u_is(kind, "loop")) {
    u_set(owner, "stopped", zxv_boolean(1));
    return zxv_method0(u_at(items, 0), "stop");
  }
  for (size_t i = 0; i < u_length(items); i++) {
    if (!zxv_truth(u_at(ended, i))) {
      zxv_method0(u_at(items, i), "stop");
    }
    zxv_set(ended, zxv_number(i), zxv_boolean(1));
  }
  return zxv_undefined();
}

static zx_value parallel_ended(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), result = u_at(args, 0);
  zxv_set(u_get(owner, "ended"), u_get(binding, "index"), zxv_boolean(1));
  double count = u_num(owner, "done") + 1;
  if (count == u_length(u_get(owner, "items"))) {
    u_number(owner, "done", 0);
    return motion_done(u_get(binding, "callback"), result);
  }
  u_number(owner, "done", count);
  if (!zxv_truth(u_get(result, "finished")) &&
      !zxv_equal(u_get(u_get(owner, "options"), "stopTogether"), zxv_boolean(0))) {
    motion_stop(owner, zxv_undefined());
  }
  return zxv_undefined();
}

static zx_value loop_next(zx_value binding, zx_value args) {
  zx_value owner = u_get(binding, "owner"), result = u_at(args, 0),
           options = u_get(owner, "options"), item = u_at(u_get(owner, "items"), 0);
  double count = u_num(owner, "count");
  if (zxv_truth(u_get(owner, "stopped")) ||
      count == anim_num(options, "iterations", -1) ||
      !zxv_truth(u_get(result, "finished"))) {
    return motion_done(u_get(binding, "callback"), result);
  }
  u_number(owner, "count", count + 1);
  if (!zxv_equal(u_get(options, "resetBeforeIteration"), zxv_boolean(0))) {
    zxv_method0(item, "reset");
  }
  return zxv_method1(item, "start", zxv_bind(loop_next, binding));
}

static zx_value motion_reset(zx_value owner, zx_value args) {
  (void)args;
  zx_value items = u_get(owner, "items");
  int sequence = u_is(u_get(owner, "kind"), "sequence");
  for (size_t i = 0; i < u_length(items); i++) {
    if (!sequence || i <= u_num(owner, "current")) {
      zxv_method0(u_at(items, i), "reset");
    }
  }
  u_number(owner, "current", 0);
  u_number(owner, "done", 0);
  u_number(owner, "count", 0);
  u_set(owner, "stopped", zxv_boolean(0));
  u_set(owner, "ended", zxv_array());
  return zxv_undefined();
}

static zx_value motion_start(zx_value owner, zx_value args) {
  zx_value kind = u_get(owner, "kind"), items = u_get(owner, "items"),
           callback = u_at(args, 0),
           binding = zxv_record("owner", owner, "callback", callback);
  if (!u_length(items) || (u_is(kind, "loop") &&
                           anim_num(u_get(owner, "options"), "iterations", -1) == 0)) {
    return motion_done(callback, motion_finished());
  }
  if (u_is(kind, "loop")) {
    return loop_next(binding, zxv_list(motion_finished()));
  }
  if (u_is(kind, "sequence")) {
    return zxv_method1(zxv_get(items, u_get(owner, "current")), "start",
                       zxv_bind(sequence_next, binding));
  }
  for (size_t i = 0; i < u_length(items); i++) {
    zx_value end =
        zxv_bind(parallel_ended, zxv_record("owner", owner, "callback", callback,
                                            "index", zxv_number(i)));
    zxv_method1(u_at(items, i), "start", end);
  }
  return zxv_undefined();
}

static zx_value motion_group(zx_value kind, zx_value args) {
  zx_value options = u_at(args, 1), items = u_at(args, 0);
  if (u_is(kind, "loop")) {
    items = zxv_list(items);
  }
  zx_value owner = zxv_record("kind", kind, "items", items, "options",
                              u_is_object(options) ? options : zxv_object(), "ended",
                              zxv_array(), "current", zxv_number(0), "done",
                              zxv_number(0), "count", zxv_number(0));
  return zxv_record("start", zxv_bind(motion_start, owner), "stop",
                    zxv_bind(motion_stop, owner), "reset",
                    zxv_bind(motion_reset, owner));
}

static zx_value motion_delay(zx_value ms) {
  return anim_driver(zxv_string("timing"),
                     zxv_list(anim_value(zxv_number(0)),
                              zxv_record("delay", ms, "duration", zxv_number(0),
                                         "toValue", zxv_number(0))));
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
  u_set(api, "event", optional_args(zxv_callback(motion_event)));
  return api;
}
