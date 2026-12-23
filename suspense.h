/* Protect the entire child render, including lazy intrinsic bindings. Preserve
 * the boundary's hook cursor and never commit effects from a suspended render. */
static zx_value suspense_content(zx_value context, zx_value args) {
  (void)context;
  return u_get(u_at(args, 0), "children");
}

static zx_value suspense_try(zx_value binding, zx_value args) {
  (void)args;
  zx_value view = zxv_call1(u_get(binding, "content"), u_get(binding, "props"));
  /* Mount inside the protected call: components suspend while mounting. */
  zx_value dom = u_get(active, "dom");
  if (u_is_object(dom)) {
    zxv_call1(u_get(dom, "renderChildren"), view);
    return zxv_undefined();
  }
  return snapshot_children(view);
}

static zx_value suspense(zx_value context, zx_value args) {
  (void)context;
  zx_value boundary = active, props = u_at(args, 0), slot = hook("suspense");
  u_set(active, "boundaryDraws", zxv_boolean(1));
  zx_value base = place_base;
  int first = place_first, depth = place_depth;
  if (u_is_undefined(u_get(slot, "content"))) {
    u_set(slot, "content",
          react_component(zxv_bind(suspense_content, zxv_undefined())));
  }
  u_set(slot, "props", props);
  zx_value result = zxv_protect(zxv_bind(suspense_try, slot));
  active = boundary;
  place_base = base;
  place_first = first;
  place_depth = depth;
  u_set(slot, "props", zxv_undefined());
  u_set(boundary, "boundary", zxv_string("complete"));
  if (zxv_truth(u_at(result, 0))) {
    return u_at(result, 1);
  }
  zx_value reason = u_at(result, 1), dom = u_get(boundary, "dom");
  zx_value server = u_is_object(dom) ? u_get(dom, "server") : zxv_undefined();
  if (!pending_info(zxv_promise_info(reason))) {
    /* A server reports the error and leaves this boundary to the client. */
    if (!u_is_object(server)) {
      zxv_throw(reason);
    }
    zxv_call1(u_get(server, "fail"), reason);
    u_set(boundary, "failed", zxv_boolean(1));
  } else {
    watch_promise(boundary, reason);
  }
  u_set(boundary, "boundary", zxv_string("fallback"));
  u_set(boundary, "next", zxv_object());
  if (u_is_object(u_get(boundary, "dom"))) {
    u_set(boundary, "order", zxv_array());
  }
  /* The fallback never takes over the state of the content it stands in for. */
  enter_place(zxv_string("fallback"));
  return u_get(props, "fallback");
}

zx_value react_suspense(void) {
  return react_component(zxv_bind(suspense, zxv_undefined()));
}

static zx_value read_promise(zx_value promise, zx_value info) {
  if (pending_info(info)) {
    zxv_throw(promise);
  }
  if (u_is(u_at(info, 0), "rejected")) {
    zxv_throw(u_at(info, 1));
  }
  return u_at(info, 1);
}

zx_value react_use(zx_value resource) {
  require_render();
  zx_value info = zxv_promise_info(resource);
  return zxv_is_array(info) ? read_promise(resource, info)
                            : react_read_context(resource);
}

static zx_value lazy_render(zx_value descriptor, zx_value args) {
  zx_value result = u_get(descriptor, "result");
  if (u_is_undefined(result)) {
    result = zxv_protect(u_get(descriptor, "loader"));
    u_set(descriptor, "result", result);
  }
  zx_value promise = u_at(result, 1);
  if (!zxv_truth(u_at(result, 0))) {
    zxv_throw(promise);
  }
  zx_value info = zxv_promise_info(promise);
  if (!zxv_is_array(info)) {
    zxv_throw(zxv_string("lazy loader must return a promise"));
  }
  zx_value module = read_promise(promise, info);
  if (!u_is_object(module) || !u_is_function(u_get(module, "default"))) {
    zxv_throw(zxv_string("lazy module needs a default component"));
  }
  return zxv_call1(u_get(module, "default"), u_at(args, 0));
}

zx_value react_lazy(zx_value loader) {
  zx_value descriptor = zxv_object();
  u_set(descriptor, "loader", loader);
  return react_component(zxv_bind(lazy_render, descriptor));
}
