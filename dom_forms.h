/* The form owns the status value. A nested component sees only the nearest
 * ancestor form and each submission has a distinct identity. */
zx_value react_form_status(void) {
  require_render();
  zx_value frame = u_get(active, "parent");
  while (u_is_object(frame)) {
    if (u_is(u_get(frame, "type"), "form")) {
      zx_value status = u_get(frame, "submission");
      if (u_is_object(status)) {
        return status;
      }
      break;
    }
    frame = u_get(frame, "parent");
  }
  return zxv_record("pending", zxv_boolean(0), "data", zxv_null(), "method", zxv_null(),
                    "action", zxv_null());
}

zx_value react_reset_form(zx_value form) {
  if (!u_is_object(form) || !u_is(u_get(form, "localName"), "form")) {
    zxv_throw(zxv_error(zxv_string("Expected a form element")));
    return zxv_undefined();
  }
  zxv_call1(zxv_value_service("react"), zxv_record("resetForm", form));
  return zxv_undefined();
}

static void finish_submission(zx_value entry, int success) {
  zx_value frame = u_get(entry, "frame");
  if (zxv_equal(u_get(frame, "submission"), u_get(entry, "status"))) {
    u_set(frame, "submission", zxv_undefined());
    zx_value node = u_get(frame, "node");
    if (!missing(node) && !zxv_truth(u_get(u_get(frame, "dom"), "closed"))) {
      if (success) {
        react_reset_form(node);
      }
      dirty(frame);
    }
  }
}

static zx_value submit_success(zx_value entry, zx_value args) {
  (void)args;
  finish_submission(entry, 1);
  return zxv_undefined();
}

static zx_value submit_error(zx_value entry, zx_value args) {
  finish_submission(entry, 0);
  zxv_throw(u_at(args, 0));
  return zxv_undefined();
}

static zx_value run_submission(zx_value status, zx_value args) {
  (void)args;
  return zxv_call1(u_get(status, "action"), u_get(status, "data"));
}

static void submit_form(zx_value frame, zx_value native) {
  zx_value action = u_get(u_get(frame, "props"), "action");
  if (!u_is_function(action) || zxv_truth(u_get(native, "defaultPrevented"))) {
    return;
  }
  zx_value form = u_get(frame, "node"), button = u_get(native, "submitter");
  zxv_method0(native, "preventDefault");
  zx_value data = zxv_call1(zxv_value_service("react"),
                            zxv_record("form", form, "submitter", button));
  zx_value status = zxv_record("pending", zxv_boolean(1), "data", data, "method",
                               u_get(form, "method"), "action", action);
  zx_value entry = zxv_record("frame", frame, "status", status);
  u_set(frame, "submission", status);
  dirty(frame);
  zx_value result = zxv_protect(zxv_bind(run_submission, status));
  zx_value value = u_at(result, 1);
  if (!zxv_truth(u_at(result, 0))) {
    finish_submission(entry, 0);
    zxv_throw(value);
  } else if (u_is_object(value) && u_is_function(u_get(value, "then"))) {
    zxv_method2(value, "then", zxv_bind(submit_success, entry),
                zxv_bind(submit_error, entry));
  } else {
    finish_submission(entry, 1);
  }
}
