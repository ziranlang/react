/* Native Animated graph. Value channels and public Animated share the same
 * clock and subscriptions. Batch writes invalidate a mounted view only once. */
static zx_value graph_nodes, graph_runs, graph_dirty;
static int graph_depth;

static zx_value graph_node(zx_value tag) {
  zx_value node = zxv_get(graph_nodes, zxv_to_string(tag));
  if (!u_is_object(node)) {
    zxv_throw(zxv_error(zxv_string("Unknown animated node")));
  }
  return node;
}

static zx_value graph_read(zx_value node, int depth) {
  if (depth > 64) {
    zxv_throw(zxv_error(zxv_string("Animated graph cycle")));
    return zxv_undefined();
  }
  zx_value config = u_get(node, "config"), kind = u_get(config, "type");
  if (u_is(kind, "value")) {
    return anim_read(u_get(node, "channel"));
  }
  if (u_is(kind, "interpolation")) {
    zx_value parent = graph_node(u_get(node, "parent"));
    zx_value range =
                 zxv_record("config", config, "parent", graph_read(parent, depth + 1)),
             outs = u_get(config, "outputRange");
    if (zxv_is_string(u_at(outs, 0))) {
      range_strings(range, outs);
    }
    return anim_range(range, zxv_undefined());
  }
  if (u_is(kind, "style") || u_is(kind, "props")) {
    zx_value map = zxv_get(config, kind), keys = zxv_keys(map), out = zxv_object();
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value key = u_at(keys, i);
      zxv_set(out, key, graph_read(graph_node(zxv_get(map, key)), depth + 1));
    }
    return out;
  }
  if (u_is(kind, "transform")) {
    zx_value entries = u_get(config, "transforms"), out = zxv_array();
    for (size_t i = 0; i < u_length(entries); i++) {
      zx_value t = u_at(entries, i),
               value = u_is(u_get(t, "type"), "animated")
                           ? graph_read(graph_node(u_get(t, "nodeTag")), depth + 1)
                           : u_get(t, "value"),
               item = zxv_object();
      zxv_set(item, u_get(t, "property"), value);
      u_push(out, item);
    }
    return transform_text(out);
  }
  zx_value inputs = u_get(config, "input");
  if (u_is(kind, "modulus") || u_is(kind, "diffclamp")) {
    double current = u_value_number(graph_read(graph_node(inputs), depth + 1));
    if (u_is(kind, "modulus")) {
      double modulus = u_num(config, "modulus");
      if (modulus <= 0) {
        zxv_throw(zxv_error(zxv_string("Expected positive modulus")));
      }
      return zxv_number(current - floor(current / modulus) * modulus);
    }
    double diff = current - anim_num(node, "previous", 0);
    double result =
        fmin(u_num(config, "max"),
             fmax(u_num(config, "min"), anim_num(node, "accumulated", 0) + diff));
    u_number(node, "previous", current);
    u_number(node, "accumulated", result);
    return zxv_number(result);
  }
  if (zxv_is_array(inputs) && u_length(inputs)) {
    double n = u_value_number(graph_read(graph_node(u_at(inputs, 0)), depth + 1));
    for (size_t i = 1; i < u_length(inputs); i++) {
      double v = u_value_number(graph_read(graph_node(u_at(inputs, i)), depth + 1));
      if (u_is(kind, "addition")) {
        n += v;
      } else if (u_is(kind, "subtraction")) {
        n -= v;
      } else if (u_is(kind, "multiplication")) {
        n *= v;
      } else if (u_is(kind, "division") && v != 0) {
        n /= v;
      } else {
        zxv_throw(zxv_error(zxv_string("Invalid animated operation")));
        return zxv_undefined();
      }
    }
    return zxv_number(n);
  }
  zxv_throw(zxv_error(zxv_string("Unsupported animated node")));
  return zxv_undefined();
}

static void graph_update(zx_value node, int depth) {
  if (depth > 64) {
    zxv_throw(zxv_error(zxv_string("Animated graph cycle")));
    return;
  }
  if (graph_depth) {
    zxv_set(graph_dirty, zxv_to_string(u_get(node, "tag")), node);
    return;
  }
  if (zxv_truth(u_get(node, "listening"))) {
    zxv_method2(android_events, "emit", zxv_string("onAnimatedValueUpdate"),
                zxv_record("tag", u_get(node, "tag"), "value", graph_read(node, 0)));
  }
  zx_value view = mounted_handle(u_get(node, "view"));
  if (u_is_object(view)) {
    zxv_call1(u_get(view, "applyAnimated"), graph_read(node, 0));
  }
  zx_value children = u_get(node, "children");
  for (size_t i = 0; i < u_length(children); i++) {
    graph_update(u_at(children, i), depth + 1);
  }
}

static zx_value graph_changed(zx_value node, zx_value args) {
  (void)args;
  graph_update(node, 0);
  return zxv_undefined();
}

static zx_value graph_curve(zx_value frames, zx_value args) {
  size_t last = u_length(frames) - 1;
  double position = u_at_number(args, 0) * last;
  size_t i = (size_t)position;
  return i >= last ? u_at(frames, last)
                   : zxv_number(u_at_number(frames, i) +
                                (position - i) * (u_at_number(frames, i + 1) -
                                                  u_at_number(frames, i)));
}

static zx_value graph_complete(zx_value run, zx_value args) {
  zxv_set(graph_runs, u_get(run, "key"), zxv_undefined());
  zx_value callback = u_get(run, "callback"), result = u_at(args, 0);
  u_set(result, "value", anim_read(u_get(run, "node")));
  if (u_is_function(callback)) {
    zxv_call1(callback, result);
  }
  return zxv_undefined();
}

static zx_value graph_animate(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value key = zxv_to_string(u_at(args, 0)),
           node = u_get(graph_node(u_at(args, 1)), "channel"), config = zxv_object();
  merge(config, u_at(args, 2));
  zx_value kind = u_get(config, "type"), frames = u_get(config, "frames"),
           prior = zxv_get(graph_runs, key);
  if (u_is_object(prior)) {
    zxv_method0(prior, "stop");
  }
  if (u_is(kind, "frames") && u_length(frames)) {
    u_number(config, "duration", (u_length(frames) - 1) * 1000.0 / 60);
    u_set(config, "easing", zxv_bind(graph_curve, frames));
  } else if (!u_is(kind, "spring") && !u_is(kind, "decay")) {
    zxv_throw(zxv_error(zxv_string("Invalid animation driver")));
    return zxv_undefined();
  }
  if (zxv_is_number(u_get(config, "initialVelocity"))) {
    u_set(config, "velocity", u_get(config, "initialVelocity"));
  }
  zx_value driver = anim_driver(u_is(kind, "frames") ? zxv_string("timing") : kind,
                                zxv_list(node, config));
  if (anim_num(config, "iterations", 1) != 1) {
    driver = motion_group(zxv_string("loop"), zxv_list(driver, config));
  }
  zxv_set(graph_runs, key, driver);
  return zxv_method1(driver, "start",
                     zxv_bind(graph_complete, zxv_record("key", key, "node", node,
                                                         "callback", u_at(args, 3))));
}

static void graph_unlink(zx_value parent, zx_value child) {
  zx_value children = u_get(parent, "children"), next = zxv_array();
  for (size_t i = 0; i < u_length(children); i++) {
    if (!zxv_equal(u_at(children, i), child)) {
      u_push(next, u_at(children, i));
    }
  }
  u_set(parent, "children", next);
  if (zxv_equal(u_get(child, "parent"), u_get(parent, "tag"))) {
    u_set(child, "parent", zxv_undefined());
  }
}

static void graph_map_event(zx_value view, zx_value name, zx_value id,
                            zx_value mapping) {
  zx_value events = u_get(view, "events"), items = zxv_get(events, name),
           keep = zxv_array();
  for (size_t i = 0; i < u_length(items); i++) {
    zx_value item = u_at(items, i);
    if (!zxv_equal(u_get(item, "tag"), id)) {
      u_push(keep, item);
    }
  }
  if (u_is_object(mapping)) {
    zx_value path = u_get(mapping, "nativeEventPath"), node = graph_node(id);
    if (!zxv_is_array(path)) {
      zxv_throw(zxv_error(zxv_string("Missing native event path")));
    }
    u_push(keep,
           zxv_record("tag", id, "path", path, "channel", u_get(node, "channel")));
  }
  zxv_set(events, name, keep);
  if ((u_length(keep) > 0) != (u_length(items) > 0)) {
    zxv_call1(u_get(view, "refreshEvents"), zxv_object());
  }
}

static zx_value graph_operation(zx_value op, zx_value args) {
  zx_value tag = u_at(args, 0), key = zxv_to_string(tag), value = u_at(args, 1);
  if (u_is(op, "addAnimatedEventToView") || u_is(op, "removeAnimatedEventFromView")) {
    zx_value view = mounted_handle(tag), mapping = u_at(args, 2);
    int add = u_is(op, "addAnimatedEventToView");
    if (!u_is_object(view)) {
      if (add) {
        zxv_throw(zxv_error(zxv_string("Missing animated view")));
      }
      return zxv_undefined();
    }
    graph_map_event(view, value, add ? u_get(mapping, "animatedValueTag") : mapping,
                    add ? mapping : zxv_undefined());
    return zxv_undefined();
  }
  if (u_is(op, "startOperationBatch")) {
    graph_depth++;
    return zxv_undefined();
  }
  if (u_is(op, "finishOperationBatch")) {
    if (graph_depth && !--graph_depth) {
      zx_value entries = graph_dirty, keys = zxv_keys(entries);
      graph_dirty = zxv_object();
      for (size_t i = 0; i < u_length(keys); i++) {
        zx_value k = u_at(keys, i);
        if (zxv_equal(zxv_get(entries, k), zxv_get(graph_nodes, k))) {
          graph_update(zxv_get(entries, k), 0);
        }
      }
    }
    return zxv_undefined();
  }
  if (u_is(op, "stopAnimation")) {
    zx_value driver = zxv_get(graph_runs, key);
    if (u_is_object(driver)) {
      zxv_method0(driver, "stop");
    }
    return zxv_undefined();
  }
  if (u_is(op, "createAnimatedNode")) {
    zx_value channel = anim_value(zxv_number(anim_num(value, "value", 0))),
             node = zxv_record("tag", tag, "config", value, "channel", channel,
                               "children", zxv_array());
    u_number(channel, "offset", anim_num(value, "offset", 0));
    anim_listen(channel, zxv_list(zxv_bind(graph_changed, node)));
    zxv_set(graph_nodes, key, node);
    return zxv_undefined();
  }
  zx_value node = graph_node(tag), channel = u_get(node, "channel");
  if (u_is(op, "getValue")) {
    return zxv_call1(value, graph_read(node, 0));
  }
  if (u_is(op, "setAnimatedNodeValue")) {
    return zxv_method1(channel, "setValue", value);
  }
  if (u_is(op, "setAnimatedNodeOffset")) {
    zxv_method1(channel, "setOffset", value);
    graph_update(node, 0);
    return zxv_undefined();
  }
  if (u_is(op, "flattenAnimatedNodeOffset")) {
    return zxv_method0(channel, "flattenOffset");
  }
  if (u_is(op, "extractAnimatedNodeOffset")) {
    return zxv_method0(channel, "extractOffset");
  }
  if (u_is(op, "updateAnimatedNodeConfig")) {
    u_set(node, "config", value);
    if (u_is(u_get(value, "type"), "value")) {
      u_number(channel, "offset", anim_num(value, "offset", 0));
      return zxv_method1(channel, "setValue", zxv_number(anim_num(value, "value", 0)));
    }
    graph_update(node, 0);
  }
  if (u_is(op, "connectAnimatedNodes") || u_is(op, "disconnectAnimatedNodes")) {
    zx_value child = graph_node(value);
    graph_unlink(node, child);
    if (u_is(op, "connectAnimatedNodes")) {
      u_push(u_get(node, "children"), child);
      u_set(child, "parent", tag);
    }
  }
  if (u_is(op, "connectAnimatedNodeToView")) {
    u_set(node, "view", value);
    graph_update(node, 0);
  }
  if (u_is(op, "disconnectAnimatedNodeFromView") || u_is(op, "restoreDefaultValues") ||
      u_is(op, "dropAnimatedNode")) {
    zx_value view = mounted_handle(u_get(node, "view"));
    if (u_is_object(view)) {
      zxv_call1(u_get(view, "applyAnimated"), zxv_null());
    }
    if (!u_is(op, "restoreDefaultValues")) {
      u_set(node, "view", zxv_undefined());
    }
  }
  if (u_is(op, "startListeningToAnimatedNodeValue") ||
      u_is(op, "stopListeningToAnimatedNodeValue")) {
    u_set(node, "listening",
          zxv_boolean(u_is(op, "startListeningToAnimatedNodeValue")));
  }
  if (u_is(op, "dropAnimatedNode")) {
    zx_value keys = zxv_keys(graph_nodes);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value other = zxv_get(graph_nodes, u_at(keys, i));
      if (u_is_object(other)) {
        if (u_length(u_get(other, "children"))) {
          graph_unlink(other, node);
        }
        if (zxv_equal(u_get(other, "parent"), tag)) {
          u_set(other, "parent", zxv_undefined());
        }
      }
    }
    keys = zxv_keys(mounted_views);
    for (size_t i = 0; i < u_length(keys); i++) {
      zx_value view = zxv_get(mounted_views, u_at(keys, i));
      if (!u_is_object(view)) {
        continue;
      }
      zx_value names = zxv_keys(u_get(view, "events"));
      for (size_t j = 0; j < u_length(names); j++) {
        graph_map_event(view, u_at(names, j), tag, zxv_undefined());
      }
    }
    anim_finish(channel, 0);
    anim_clear(channel, zxv_undefined());
    zxv_set(graph_nodes, key, zxv_undefined());
  }
  return zxv_undefined();
}

static void install_driver(void) {
  graph_nodes = zxv_object();
  graph_runs = zxv_object();
  graph_dirty = zxv_object();
  const char *methods[] = {"createAnimatedNode",
                           "addAnimatedEventToView",
                           "removeAnimatedEventFromView",
                           "updateAnimatedNodeConfig",
                           "getValue",
                           "setAnimatedNodeValue",
                           "setAnimatedNodeOffset",
                           "flattenAnimatedNodeOffset",
                           "extractAnimatedNodeOffset",
                           "startListeningToAnimatedNodeValue",
                           "stopListeningToAnimatedNodeValue",
                           "connectAnimatedNodes",
                           "disconnectAnimatedNodes",
                           "connectAnimatedNodeToView",
                           "disconnectAnimatedNodeFromView",
                           "restoreDefaultValues",
                           "dropAnimatedNode",
                           "stopAnimation",
                           "startOperationBatch",
                           "finishOperationBatch"};
  zx_value api = zxv_record("startAnimatingNode", zxv_bind(graph_animate, zxv_null()));
  for (size_t i = 0; i < u_count(methods); i++) {
    u_set(api, methods[i], zxv_bind(graph_operation, zxv_string(methods[i])));
  }
  event_module("NativeAnimatedModule", api);
}
