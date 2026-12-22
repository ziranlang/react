/* The Android banner is a presentation surface. Development log filtering,
 * coalescing and control live with the component runtime. */
static zx_value log_state;

static zx_value log_installed(void) {
  return u_get(log_state, "installed");
}

static zx_value log_clear(void) {
  u_number(log_state, "count", 0);
  u_set(log_state, "last", zxv_undefined());
  if (zxv_truth(android_host) && zxv_truth(log_installed())) {
    host_sync(zxv_string("logBox"), zxv_list(zxv_null()));
  }
  return zxv_undefined();
}

static zx_value log_install(void) {
  u_set(log_state, "installed",
        zxv_boolean(!zxv_truth(android_host) ||
                    zxv_truth(u_get(system_info(), "debuggable"))));
  return zxv_undefined();
}

static zx_value log_uninstall(void) {
  log_clear();
  u_set(log_state, "installed", zxv_boolean(0));
  return zxv_undefined();
}

static zx_value log_ignore(zx_value entries) {
  zx_value patterns = u_get(log_state, "patterns");
  for (size_t i = 0; i < u_length(entries); i++) {
    u_push(patterns, u_at(entries, i));
  }
  return zxv_undefined();
}

static zx_value log_ignore_all(zx_value value) {
  int muted = !zxv_equal(value, zxv_boolean(0));
  u_set(log_state, "muted", zxv_boolean(muted));
  if (muted) {
    log_clear();
  }
  return zxv_undefined();
}

static zx_value log_show(zx_value level, zx_value message) {
  if (!zxv_truth(android_host) || !zxv_truth(log_installed()) ||
      zxv_truth(u_get(log_state, "muted"))) {
    return zxv_undefined();
  }
  zx_value text = zxv_to_string(message), patterns = u_get(log_state, "patterns");
  for (size_t i = 0; i < u_length(patterns); i++) {
    zx_value pattern = u_at(patterns, i);
    if (zxv_is_string(pattern) ? zxv_truth(zxv_method1(text, "includes", pattern))
                               : zxv_truth(zxv_method1(pattern, "test", text))) {
      return zxv_undefined();
    }
  }
  int error = !u_is(level, "warn") && !u_is(level, "warning");
  int same = zxv_equal(text, u_get(log_state, "last")) &&
             zxv_equal(level, u_get(log_state, "level"));
  double count = same ? u_num(log_state, "count") + 1 : 1;
  u_number(log_state, "count", count);
  u_set(log_state, "last", text);
  u_set(log_state, "level", level);
  zx_value label = zxv_string(error ? "Error  " : "Warning  ");
  if (same) {
    label = u_number_suffix(label, count, " × ");
  }
  host_sync(zxv_string("logBox"),
            zxv_list(zxv_concat(label, text), zxv_boolean(error)));
  return zxv_undefined();
}

static zx_value log_console(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value text = zxv_string("");
  for (size_t i = 1; i < u_length(args); i++) {
    if (i > 1) {
      text = u_suffix(text, " ");
    }
    text = zxv_concat(text, zxv_to_string(u_at(args, i)));
  }
  return log_show(u_at(args, 0), text);
}

static zx_value log_item(zx_value item) {
  zx_value message = u_get(item, "message");
  return log_show(u_get(item, "level"),
                  u_is_object(message) ? u_get(message, "content") : message);
}

static zx_value log_box(void) {
  log_state = zxv_record("installed", zxv_boolean(0), "patterns", zxv_array());
  log_install();
  return zxv_record("install", zxv_callback(log_install), "uninstall",
                    zxv_callback(log_uninstall), "isInstalled",
                    zxv_callback(log_installed), "ignoreLogs", zxv_callback(log_ignore),
                    "ignoreAllLogs", optional_args(zxv_callback(log_ignore_all)),
                    "clearAllLogs", zxv_callback(log_clear), "addConsoleLog",
                    zxv_bind(log_console, zxv_undefined()), "addLog",
                    zxv_callback(log_item), "addException", zxv_callback(log_item));
}
