/* ZX hosts refresh after events and async progress. Track pending work on its
 * own root so a settled promise can invalidate memoized ancestors without a
 * polling timer. Remove entries when their owner leaves the mounted tree. */
static int pending_info(zx_value info) {
  return zxv_is_array(info) && u_is(u_at(info, 0), "pending");
}

static zx_value retry_suspended(zx_value owner, zx_value args) {
  (void)args;
  if (zxv_truth(u_get(owner, "mounted"))) {
    dirty(owner);
  }
  return zxv_undefined();
}

static void watch_promise(zx_value owner, zx_value promise) {
  zx_value root = root_frame(owner), waiting = u_get(root, "waiting");
  if (!zxv_is_array(waiting)) {
    waiting = zxv_array();
    u_set(root, "waiting", waiting);
  }
  for (size_t i = 0; i < u_length(waiting); i++) {
    zx_value item = u_at(waiting, i);
    if (zxv_equal(u_get(item, "owner"), owner) &&
        zxv_equal(u_get(item, "promise"), promise)) {
      return;
    }
  }
  zx_value item = zxv_object();
  u_set(item, "owner", owner);
  u_set(item, "promise", promise);
  u_push(waiting, item);
  if (u_is_object(u_get(root, "dom"))) {
    zx_value retry = zxv_bind(retry_suspended, owner);
    zxv_method2(promise, "then", retry, retry);
  }
}

static void wake_settled(zx_value root) {
  zx_value waiting = u_get(root, "waiting");
  if (!u_length(waiting)) {
    return;
  }
  zx_value remaining = zxv_array();
  for (size_t i = 0; i < u_length(waiting); i++) {
    zx_value item = u_at(waiting, i), owner = u_get(item, "owner");
    if (zxv_truth(u_get(owner, "mounted")) && zxv_equal(root_frame(owner), root)) {
      if (pending_info(zxv_promise_info(u_get(item, "promise")))) {
        u_push(remaining, item);
      } else {
        dirty(owner);
      }
    }
  }
  u_set(root, "waiting", remaining);
}

/* Associate optimistic actions with the promise returned by the transition.
 * A ZX async body runs as a separate task, so it also exposes its own promise. */
static zx_value current_action;

static zx_value run_transition(zx_value action) {
  zx_value previous = transition, parent = current_action;
  if (!zxv_is_array(previous)) {
    transition = zxv_array();
  }
  zx_value token = zxv_object();
  current_action = token;
  zx_value result = zxv_protect(action);
  current_action = parent;
  transition = previous;
  if (!zxv_truth(u_at(result, 0))) {
    zxv_throw(u_at(result, 1));
  }
  u_set(token, "promise", u_at(result, 1));
  return token;
}

void react_start_transition(zx_value action) {
  run_transition(action);
}

static zx_value begin_transition(zx_value slot, zx_value args) {
  zx_value token = run_transition(u_at(args, 0));
  zx_value promise = u_get(token, "promise");
  if (zxv_is_array(zxv_promise_info(promise))) {
    u_push(u_get(slot, "actions"), token);
  } else {
    queue_update(slot, zxv_undefined(), zxv_undefined());
  }
  dirty(u_get(slot, "owner"));
  return zxv_undefined();
}

static zx_value optimistic_update(zx_value slot, zx_value args) {
  zx_value token = current_action;
  if (!u_is_object(token)) {
    token = zxv_object();
    u_set(token, "promise", zxv_task_promise());
  }
  zx_value entry = zxv_object();
  u_set(entry, "token", token);
  u_set(entry, "value", u_at(args, 0));
  u_push(u_get(slot, "actions"), entry);
  dirty(u_get(slot, "owner"));
  return zxv_undefined();
}

static zx_value action_pair(zx_value slot, zx_value value, zx_value reducer,
                            int optimistic) {
  zx_value actions = u_get(slot, "actions"), pending = zxv_array();
  if (!zxv_is_array(actions)) {
    u_set(slot, "dispatch",
          optimistic ? zxv_bind(optimistic_update, slot)
                     : zxv_bind(begin_transition, slot));
  }
  for (size_t i = 0; i < u_length(actions); i++) {
    zx_value entry = u_at(actions, i),
             token = optimistic ? u_get(entry, "token") : entry;
    zx_value promise = u_get(token, "promise"), info = zxv_promise_info(promise);
    if (pending_info(info)) {
      watch_promise(active, promise);
      u_push(pending, entry);
      if (optimistic) {
        zx_value action = u_get(entry, "value");
        value = u_is_function(reducer)  ? zxv_call2(reducer, value, action)
                : u_is_function(action) ? zxv_call1(action, value)
                                        : action;
      }
    } else if (zxv_is_array(info) && u_is(u_at(info, 0), "rejected") && !optimistic) {
      zxv_throw(u_at(info, 1));
    }
  }
  u_set(slot, "actions", pending);
  zx_value pair = zxv_array();
  u_push(pair,
         optimistic ? value : zxv_boolean(u_length(pending) || u_num(slot, "pending")));
  u_push(pair, u_get(slot, "dispatch"));
  return pair;
}

zx_value react_transition(void) {
  return action_pair(hook("transition"), zxv_undefined(), zxv_undefined(), 0);
}

zx_value react_optimistic(zx_value initial, zx_value reducer) {
  return action_pair(hook("optimistic"), initial, reducer, 1);
}
