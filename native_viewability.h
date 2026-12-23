/* Which rows count as seen, by React Native's ViewabilityHelper.js. A watcher has a
 * viewabilityConfig, a handler and the rows it told about. */

static double config_number(zx_value config, const char *name) {
  zx_value value = u_is_object(config) ? u_get(config, name) : zxv_undefined();
  return is_nothing(value) ? -1 : u_value_number(value);
}

static zx_value seen_rows(zx_value state, zx_value config) {
  double area = config_number(config, "viewAreaCoveragePercentThreshold"),
         part = config_number(config, "itemVisiblePercentThreshold"),
         visible = u_num(state, "viewport"), offset = u_num(state, "offset");
  if (!u_is_object(config)) {
    area = 0;
  }
  require((area >= 0) != (part >= 0),
          "Must set exactly one of itemVisiblePercentThreshold "
          "or viewAreaCoveragePercentThreshold");
  zx_value rows = zxv_array();
  int found = 0;
  for (double i = u_num(state, "first"); i <= u_num(state, "last"); i++) {
    Frame frame;
    if (!cell_frame(state, i, &frame)) {
      continue;
    }
    double top = floor(frame.offset - offset), bottom = floor(top + frame.length);
    if (top < visible && bottom > 0) {
      double shown = fmax(0, fmin(bottom, visible) - fmax(top, 0)),
             percent = 100 * shown / (area >= 0 ? visible : frame.length);
      found = 1;
      if ((top >= 0 && bottom <= visible && bottom > top) ||
          percent >= (area >= 0 ? area : part)) {
        u_push(rows, zxv_number(i));
      }
    } else if (found) {
      break;
    }
  }
  return rows;
}

static int same_rows(zx_value a, zx_value b) {
  int same = u_length(a) == u_length(b);
  for (size_t i = 0; same && i < u_length(a); i++) {
    same = zxv_equal(u_at(a, i), u_at(b, i));
  }
  return same;
}

static int has_token(zx_value tokens, zx_value key) {
  for (size_t i = 0; i < u_length(tokens); i++) {
    if (zxv_equal(u_get(u_at(tokens, i), "key"), key)) {
      return 1;
    }
  }
  return 0;
}

static void tell_seen(zx_value watcher, zx_value rows) {
  zx_value state = u_get(watcher, "state"), before = u_get(watcher, "tokens"),
           now = u_get(watcher, "rows"), next = zxv_array(), changed = zxv_array();
  for (size_t i = 0; i < u_length(rows); i++) {
    double index = u_at_number(rows, i);
    int still = 0;
    for (size_t j = 0; j < u_length(now) && !still; j++) {
      still = u_at_number(now, j) == index;
    }
    if (!still || index >= u_num(state, "count")) {
      continue;
    }
    zx_value item = list_item(state, index), key = list_key(state, item, index),
             token = zxv_record("index", zxv_number(index), "item", item, "key", key,
                                "isViewable", zxv_boolean(1));
    u_push(next, token);
    if (!has_token(before, key)) {
      u_push(changed, token);
    }
  }
  for (size_t i = 0; i < u_length(before); i++) {
    zx_value token = u_at(before, i);
    if (!has_token(next, u_get(token, "key"))) {
      zx_value hidden = zxv_object();
      merge(hidden, token);
      u_set(hidden, "isViewable", zxv_boolean(0));
      u_push(changed, hidden);
    }
  }
  if (!u_length(changed)) {
    return;
  }
  u_set(watcher, "tokens", next);
  zx_value handler = u_get(watcher, "handler");
  if (!u_is_function(handler)) {
    handler = u_get(u_get(state, "props"), "onViewableItemsChanged");
  }
  if (u_is_function(handler)) {
    zx_value config = u_get(watcher, "config");
    if (!u_is_object(config)) {
      config = zxv_record("viewAreaCoveragePercentThreshold", zxv_number(0));
    }
    zxv_call1(handler, zxv_record("viewableItems", next, "changed", changed,
                                  "viewabilityConfig", config));
  }
}

static zx_value seen_long_enough(zx_value pending, zx_value args) {
  (void)args;
  zx_value watcher = u_get(pending, "watcher"), rows = u_get(pending, "rows");
  if (zxv_equal(u_get(watcher, "rows"), rows) &&
      !zxv_truth(u_get(u_get(watcher, "state"), "gone"))) {
    tell_seen(watcher, rows);
  }
  return zxv_undefined();
}

static void update_viewable(zx_value state) {
  zx_value watchers = u_get(state, "watchers");
  Frame first;
  if (zxv_truth(u_get(state, "moving")) || u_num(state, "count") <= 0 ||
      !u_length(watchers) || !cell_frame(state, 0, &first)) {
    return;
  }
  for (size_t i = 0; i < u_length(watchers); i++) {
    zx_value watcher = u_at(watchers, i), config = u_get(watcher, "config");
    if (u_is_object(config) && zxv_truth(u_get(config, "waitForInteraction")) &&
        !zxv_truth(u_get(state, "touched"))) {
      continue;
    }
    zx_value rows = seen_rows(state, config);
    if (same_rows(u_get(watcher, "rows"), rows)) {
      continue;
    }
    u_set(watcher, "rows", rows);
    double wait = config_number(config, "minimumViewTime");
    if (wait > 0) {
      after_delay(wait, seen_long_enough, zxv_record("watcher", watcher, "rows", rows));
    } else {
      tell_seen(watcher, rows);
    }
  }
}

static zx_value watcher(zx_value state, zx_value config, zx_value handler) {
  return zxv_record("state", state, "config", config, "handler", handler, "rows",
                    zxv_array(), "tokens", zxv_array());
}

/* React Native reads the pairs, or the one handler, when the list mounts. */
static zx_value list_watchers(zx_value state, zx_value props) {
  zx_value watchers = zxv_array(),
           pairs = u_get(props, "viewabilityConfigCallbackPairs");
  for (size_t i = 0; zxv_is_array(pairs) && i < u_length(pairs); i++) {
    zx_value pair = u_at(pairs, i);
    u_push(watchers, watcher(state, u_get(pair, "viewabilityConfig"),
                             u_get(pair, "onViewableItemsChanged")));
  }
  if (!zxv_is_array(pairs) && u_is_function(u_get(props, "onViewableItemsChanged"))) {
    u_push(watchers,
           watcher(state, u_get(props, "viewabilityConfig"), zxv_undefined()));
  }
  return watchers;
}
