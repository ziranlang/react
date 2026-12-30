/* React Native's ErrorUtils: one handler for the errors that a program reports or that
 * a guarded function throws. No error comes here by itself. */
static zx_value guard_handler;
static int guard_depth;

static zx_value guard_shown(zx_value error, zx_value fatal) {
  zx_value message = u_is_object(error) ? u_get(error, "message") : error;
  message = zxv_to_string(message);
  zxv_print(message);
  log_show(zxv_string(zxv_truth(fatal) ? "fatal" : "error"), message);
  return zxv_undefined();
}

static zx_value guard_set(zx_value handler) {
  guard_handler = handler;
  return zxv_undefined();
}

static zx_value guard_get(void) {
  return guard_handler;
}

static zx_value guard_report(zx_value fatal, zx_value args) {
  if (zxv_truth(guard_handler)) {
    zxv_call2(guard_handler, u_at(args, 0), fatal);
  }
  return zxv_undefined();
}

static zx_value guard_run(zx_value call, zx_value ignored) {
  (void)ignored;
  zx_value args = u_at(call, 2);
  return zxv_call_this(u_at(call, 0), u_at(call, 1),
                       is_nothing(args) ? zxv_array() : args);
}

static zx_value guard_fail(zx_value error, zx_value args) {
  (void)args;
  return guard_report(zxv_boolean(0), zxv_list(error));
}

static zx_value guard_apply(zx_value ignored, zx_value args) {
  (void)ignored;
  guard_depth++;
  zx_value done = zxv_protect(zxv_bind(guard_run, args));
  int failed = !zxv_truth(u_at(done, 0));
  if (failed) {
    done = zxv_protect(zxv_bind(guard_fail, u_at(done, 1)));
  }
  guard_depth--;
  if (failed && !zxv_truth(u_at(done, 0))) {
    zxv_throw(u_at(done, 1));
  }
  return failed ? zxv_null() : u_at(done, 1);
}

static zx_value guard_apply_once(zx_value ignored, zx_value args) {
  if (guard_depth) {
    return guard_run(args, ignored);
  }
  guard_apply(ignored, args);
  return zxv_null();
}

static zx_value guard_active(void) {
  return zxv_boolean(guard_depth > 0);
}

/* CALL holds the function and its own receiver. ARGS start with that of this call. */
static zx_value guard_called(zx_value call, zx_value args) {
  zx_value own = u_at(call, 1);
  return guard_apply(call,
                     zxv_list(u_at(call, 0), is_nothing(own) ? u_at(args, 0) : own,
                              zxv_method1(args, "slice", zxv_number(1))));
}

static zx_value guard_wrap(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value function = u_at(args, 0);
  if (!u_is_function(function)) {
    zxv_print(
        zxv_concat(zxv_string("A function must be passed to ErrorUtils.guard, got "),
                   zxv_to_string(function)));
    return zxv_null();
  }
  return zxv_bind_receiver(guard_called, zxv_list(function, u_at(args, 2)),
                           zxv_string("guarded"), zxv_number(0));
}

static zx_value error_utils(void) {
  guard_handler = zxv_callback(guard_shown);
  zx_value out = zxv_object();
  u_set(out, "setGlobalHandler", zxv_callback(guard_set));
  u_set(out, "getGlobalHandler", zxv_callback(guard_get));
  u_set(out, "reportError", zxv_bind(guard_report, zxv_boolean(0)));
  u_set(out, "reportFatalError", zxv_bind(guard_report, zxv_boolean(1)));
  u_set(out, "applyWithGuard", zxv_bind(guard_apply, zxv_undefined()));
  u_set(out, "applyWithGuardIfNeeded", zxv_bind(guard_apply_once, zxv_undefined()));
  u_set(out, "inGuard", zxv_callback(guard_active));
  u_set(out, "guard", zxv_bind(guard_wrap, zxv_undefined()));
  return out;
}
