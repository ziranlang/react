/* A streamed response writes its shell once the tree outside every Suspense
 * boundary is ready. Boundaries that finish later follow as hidden segments
 * with a script that swaps them for their fallback. */
static const char *const reveal_script =
    "<script>$ZR=window.$ZR||function(b,s){b=document.getElementById(b);"
    "s=document.getElementById(s);if(b&&s){var m=b.previousSibling,p=m.parentNode,"
    "n=m.nextSibling,d=0;while(n){if(n.nodeType==8){if(n.data==\"/$\"){if(!d)break;"
    "d--}else if(n.data[0]==\"$\")d++}var x=n.nextSibling;p.removeChild(n);n=x}"
    "while(s.firstChild)p.insertBefore(s.firstChild,n);m.data=\"$\";s.remove()}};"
    "$ZR(\"B:";

static zx_value call_option(zx_value options, zx_value name, zx_value value) {
  zx_value callback = zxv_get(options, name);
  if (u_is_function(callback)) {
    return u_is_undefined(value) ? zxv_call0(callback) : zxv_call1(callback, value);
  }
  return zxv_undefined();
}

static int boundary_ready(zx_value frame) {
  return u_is(u_get(frame, "boundary"), "complete") ||
         zxv_truth(u_get(frame, "failed"));
}

static int pending_boundaries(zx_value frame) {
  if (!missing(u_get(frame, "boundary")) && !boundary_ready(frame)) {
    return 1;
  }
  zx_value order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    if (pending_boundaries(u_at(order, i))) {
      return 1;
    }
  }
  return 0;
}

static zx_value frame_path(zx_value frame) {
  zx_value path = zxv_array();
  for (; u_is_object(u_get(frame, "parent")); frame = u_get(frame, "parent")) {
    u_push(path, u_get(frame, "slot"));
  }
  return path;
}

static zx_value frame_at(zx_value frame, zx_value path) {
  for (size_t i = u_length(path); i > 0 && u_is_object(frame); i--) {
    frame = zxv_get(u_get(frame, "children"), u_at(path, i - 1));
  }
  return frame;
}

static void emit(zx_value request, zx_value html) {
  if (u_length(html)) {
    zxv_call1(u_get(request, "write"), html);
  }
}

static void write_bootstrap(zx_value writer, zx_value options) {
  zx_value content = u_get(options, "bootstrapScriptContent"),
           nonce = u_get(options, "nonce");
  zx_value attribute = zxv_string("");
  if (zxv_is_string(nonce)) {
    attribute = u_suffix(zxv_concat(zxv_string(" nonce=\""), escape_html(nonce)), "\"");
  }
  if (zxv_is_string(content)) {
    write_html(writer, "<script");
    write_text(writer, attribute);
    write_html(writer, ">");
    /* Keep a closing tag inside the text from ending the element. */
    write_text(writer, zxv_replace_all(content, zxv_string("</script"),
                                       zxv_string("<\\/script")));
    write_html(writer, "</script>");
  }
  for (int module = 0; module < 2; module++) {
    zx_value scripts = module ? u_get(options, "bootstrapModules")
                              : u_get(options, "bootstrapScripts");
    for (size_t i = 0; i < u_length(scripts); i++) {
      zx_value script = u_at(scripts, i);
      write_text(writer, module ? zxv_string("<script type=\"module\" src=\"")
                                : zxv_string("<script src=\""));
      write_text(writer,
                 escape_html(u_is_object(script) ? u_get(script, "src") : script));
      write_html(writer, "\"");
      write_text(writer, attribute);
      write_html(writer, " async=\"\"></script>");
    }
  }
}

static void write_segment(zx_value request, zx_value writer, zx_value item) {
  double id = u_num(item, "id");
  zx_value frame = u_get(item, "frame");
  write_text(writer, u_number_suffix(zxv_string("<div hidden id=\"S:"), id, "\">"));
  write_children(writer, frame);
  write_html(writer, "</div>");
  write_text(writer, u_number_suffix(zxv_string(reveal_script), id, "\",\"S:"));
  write_text(writer, u_number_suffix(zxv_string(""), id, "\")</script>"));
  (void)request;
}

/* Nothing is written before a destination asks for data. Work that finishes
 * earlier is part of the shell instead of a separate segment. */
static void flow(zx_value request) {
  if (!u_is_function(u_get(request, "write")) || !zxv_truth(u_get(request, "shell")) ||
      zxv_truth(u_get(request, "ended"))) {
    return;
  }
  zx_value writer = u_get(request, "writer"), pending = u_get(writer, "pending");
  if (!zxv_truth(u_get(request, "opened"))) {
    u_set(request, "opened", zxv_boolean(1));
    if (!zxv_truth(u_get(request, "resumed"))) {
      write_children(writer, u_get(request, "root"));
      write_bootstrap(writer, u_get(request, "options"));
      emit(request, take_html(writer));
      pending = u_get(writer, "pending");
    }
  }
  int progress = 1;
  while (progress) {
    progress = 0;
    zx_value waiting = zxv_array();
    u_set(writer, "pending", waiting);
    for (size_t i = 0; i < u_length(pending); i++) {
      zx_value item = u_at(pending, i);
      if (u_is(u_get(u_get(item, "frame"), "boundary"), "complete")) {
        write_segment(request, writer, item);
        emit(request, take_html(writer));
        progress = 1;
      } else if (!zxv_truth(u_get(u_get(item, "frame"), "failed"))) {
        u_push(waiting, item);
      }
    }
    pending = waiting;
  }
  if (!u_length(pending) || zxv_truth(u_get(request, "aborted"))) {
    u_set(request, "ended", zxv_boolean(1));
    dispose(u_get(request, "root"));
    zxv_call0(u_get(request, "end"));
  }
}

static void fail_request(zx_value request, zx_value reason) {
  zx_value options = u_get(request, "options");
  u_set(request, "ended", zxv_boolean(1));
  call_option(options, zxv_string("onError"), reason);
  call_option(options, zxv_string("onShellError"), reason);
  zx_value reject = u_get(request, "reject");
  if (u_is_function(reject)) {
    zxv_call1(reject, reason);
  }
}

static zx_value resume_request(zx_value request, zx_value args);

static void bind_holes(zx_value request) {
  zx_value holes = u_get(request, "holes"),
           pending = u_get(u_get(request, "writer"), "pending");
  for (size_t i = 0; i < u_length(holes); i++) {
    zx_value hole = u_at(holes, i),
             frame = frame_at(u_get(request, "root"), u_get(hole, "path"));
    if (!u_is_object(frame)) {
      zxv_throw(zxv_error(zxv_string("Couldn't find all resumable slots by key/index "
                                     "during replaying. The tree doesn't match so "
                                     "React will fallback to client rendering.")));
    }
    u_push(pending, zxv_record("id", u_get(hole, "id"), "frame", frame));
  }
  u_set(request, "holes", zxv_undefined());
}

static void work(zx_value request) {
  if (zxv_truth(u_get(request, "complete")) || zxv_truth(u_get(request, "ended"))) {
    return;
  }
  zx_value root = u_get(request, "root"), options = u_get(request, "options");
  u_set(request, "busy", zxv_boolean(1));
  zx_value result = try_server(root);
  u_set(request, "busy", zxv_boolean(0));
  if (!zxv_truth(u_at(result, 0))) {
    zx_value reason = u_at(result, 1);
    if (pending_info(zxv_promise_info(reason))) {
      /* The shell itself waits. Drop partial children and render it again. */
      u_set(root, "next", zxv_object());
      zx_value again = zxv_bind(resume_request, request);
      zxv_method2(reason, "then", again, again);
      return;
    }
    fail_request(request, reason);
    return;
  }
  int first = !zxv_truth(u_get(request, "shell")), waiting = pending_boundaries(root);
  if (first) {
    u_set(request, "shell", zxv_boolean(1));
    bind_holes(request);
    call_option(options, zxv_string("onShellReady"), zxv_undefined());
    if (u_is_function(u_get(request, "ready"))) {
      zxv_call0(u_get(request, "ready"));
    }
  }
  if (!waiting && !zxv_truth(u_get(request, "complete"))) {
    u_set(request, "complete", zxv_boolean(1));
    call_option(options, zxv_string("onAllReady"), zxv_undefined());
    if (u_is_function(u_get(request, "finished"))) {
      zxv_call0(u_get(request, "finished"));
    }
  }
  flow(request);
}

static zx_value resume_request(zx_value request, zx_value args) {
  (void)args;
  u_set(request, "queued", zxv_boolean(0));
  work(request);
  return zxv_undefined();
}

/* Several boundaries can wake in one turn. Render once after all of them. */
static zx_value schedule_request(zx_value request, zx_value args) {
  (void)args;
  if (!zxv_truth(u_get(request, "busy")) && !zxv_truth(u_get(request, "queued")) &&
      zxv_truth(u_get(request, "shell"))) {
    u_set(request, "queued", zxv_boolean(1));
    zxv_method1(zxv_promise_resolve(zxv_undefined()), "then",
                zxv_bind(resume_request, request));
  }
  return zxv_undefined();
}

static zx_value stream_request(zx_value content, zx_value options, zx_value postponed) {
  if (!u_is_object(options)) {
    options = zxv_object();
  }
  zx_value request = zxv_object(), writer = server_writer(0);
  u_set(writer, "pending", zxv_array());
  u_set(writer, "doctype", zxv_boolean(1));
  u_set(request, "writer", writer);
  u_set(request, "options", options);
  zx_value root = server_root(content, options, zxv_bind(schedule_request, request));
  if (u_is_object(postponed)) {
    u_set(request, "resumed", zxv_boolean(1));
    u_set(request, "holes", u_get(postponed, "holes"));
    u_set(writer, "next", u_get(postponed, "next"));
    u_set(root, "identifierPrefix", u_get(postponed, "identifierPrefix"));
  }
  u_set(request, "root", root);
  return request;
}

static void abandon(zx_value frame, zx_value reason, zx_value report) {
  if (!missing(u_get(frame, "boundary")) && !boundary_ready(frame)) {
    u_set(frame, "failed", zxv_boolean(1));
    if (u_is_function(report)) {
      zxv_call1(report, reason);
    }
  }
  zx_value order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    abandon(u_at(order, i), reason, report);
  }
}

static zx_value abort_request(zx_value request, zx_value args) {
  if (zxv_truth(u_get(request, "ended")) || zxv_truth(u_get(request, "complete"))) {
    return zxv_undefined();
  }
  zx_value reason = u_at(args, 0);
  if (u_is_undefined(reason)) {
    reason =
        zxv_error(zxv_string("The render was aborted by the server without a reason."));
  }
  if (!zxv_truth(u_get(request, "shell"))) {
    fail_request(request, reason);
    return zxv_undefined();
  }
  zx_value options = u_get(request, "options");
  u_set(request, "complete", zxv_boolean(1));
  abandon(u_get(request, "root"), reason, u_get(options, "onError"));
  call_option(options, zxv_string("onAllReady"), zxv_undefined());
  if (u_is_function(u_get(request, "finished"))) {
    zxv_call0(u_get(request, "finished"));
  }
  u_set(request, "aborted", zxv_boolean(1));
  flow(request);
  return zxv_undefined();
}

static zx_value abort_signal(zx_value binding, zx_value args) {
  (void)args;
  zx_value signal = u_get(binding, "signal");
  return zxv_call1(u_get(binding, "abort"), u_get(signal, "reason"));
}

static void watch_signal(zx_value signal, zx_value stop) {
  if (!u_is_object(signal)) {
    return;
  }
  zx_value listener =
      zxv_bind(abort_signal, zxv_record("signal", signal, "abort", stop));
  if (zxv_truth(u_get(signal, "aborted"))) {
    zxv_call0(listener);
  } else {
    zxv_method2(signal, "addEventListener", zxv_string("abort"), listener);
  }
}

static zx_value pipe_write(zx_value destination, zx_value args) {
  return zxv_method1(destination, "write", u_at(args, 0));
}

static zx_value pipe_end(zx_value destination, zx_value args) {
  (void)args;
  return zxv_method0(destination, "end");
}

static zx_value pipe_request(zx_value request, zx_value args) {
  zx_value destination = u_at(args, 0);
  if (u_is_function(u_get(request, "write"))) {
    zxv_throw(zxv_error(
        zxv_string("React currently only supports piping to one writable stream.")));
  }
  u_set(request, "write", zxv_bind(pipe_write, destination));
  u_set(request, "end", zxv_bind(pipe_end, destination));
  flow(request);
  return destination;
}

static zx_value pipeable(zx_value request) {
  /* Callbacks may use the returned stream, so start after it is returned. */
  zxv_method1(zxv_promise_resolve(zxv_undefined()), "then",
              zxv_bind(resume_request, request));
  return zxv_record("pipe", zxv_bind(pipe_request, request), "abort",
                    zxv_bind(abort_request, request));
}

zx_value react_server_pipe(zx_value content, zx_value options) {
  return pipeable(stream_request(content, options, zxv_undefined()));
}

zx_value react_server_resume_pipe(zx_value content, zx_value postponed,
                                  zx_value options) {
  return pipeable(stream_request(content, options, postponed));
}

/* A byte stream with the reader protocol of the web platform. It is plain ZX
 * data, so a native server and a browser read it the same way. */
static zx_value read_result(zx_value chunk) {
  return zxv_record("done", zxv_boolean(u_is_undefined(chunk)), "value", chunk);
}

static zx_value encoded(zx_value text) {
  char *bytes = zxv_utf8(text);
  unsigned length = (unsigned)strlen(bytes);
  zx_value chunk = zxv_new_bytes(zxv_number(length));
  for (unsigned i = 0; i < length; i++) {
    zxv_set(chunk, zxv_number(i), zxv_number((unsigned char)bytes[i]));
  }
  free(bytes);
  return chunk;
}

static zx_value stream_write(zx_value stream, zx_value args) {
  zx_value html = u_at(args, 0), readers = u_get(stream, "readers");
  zx_value chunk = encoded(html);
  if (u_length(readers)) {
    zx_value reader = zxv_method0(readers, "shift");
    zxv_call1(u_get(reader, "resolve"), read_result(chunk));
  } else {
    u_push(u_get(stream, "chunks"), chunk);
  }
  return zxv_boolean(1);
}

static zx_value stream_end(zx_value stream, zx_value args) {
  (void)args;
  zx_value readers = u_get(stream, "readers");
  u_set(stream, "closed", zxv_boolean(1));
  u_set(stream, "readers", zxv_array());
  for (size_t i = 0; i < u_length(readers); i++) {
    zxv_call1(u_get(u_at(readers, i), "resolve"), read_result(zxv_undefined()));
  }
  zxv_call0(u_get(u_get(stream, "finish"), "resolve"));
  return zxv_undefined();
}

static zx_value stream_read(zx_value stream, zx_value args) {
  (void)args;
  zx_value chunks = u_get(stream, "chunks"), request = u_get(stream, "request");
  if (!u_is_function(u_get(request, "write"))) {
    u_set(request, "write", zxv_bind(stream_write, stream));
    u_set(request, "end", zxv_bind(stream_end, stream));
    flow(request);
  }
  if (u_length(chunks)) {
    return zxv_promise_resolve(read_result(zxv_method0(chunks, "shift")));
  }
  if (zxv_truth(u_get(stream, "closed"))) {
    return zxv_promise_resolve(read_result(zxv_undefined()));
  }
  zx_value pending = zxv_promise_with_resolvers();
  u_push(u_get(stream, "readers"), pending);
  return u_get(pending, "promise");
}

static zx_value stream_cancel(zx_value stream, zx_value args) {
  abort_request(u_get(stream, "request"), args);
  u_set(stream, "chunks", zxv_array());
  stream_end(stream, args);
  return zxv_promise_resolve(zxv_undefined());
}

static zx_value stream_release(zx_value stream, zx_value args) {
  (void)args;
  u_set(u_get(stream, "api"), "locked", zxv_boolean(0));
  return zxv_undefined();
}

static zx_value stream_reader(zx_value stream, zx_value args) {
  (void)args;
  zx_value api = u_get(stream, "api");
  if (zxv_truth(u_get(api, "locked"))) {
    zxv_throw(zxv_type_error(zxv_string("The stream is locked to another reader")));
  }
  u_set(api, "locked", zxv_boolean(1));
  return zxv_record("read", zxv_bind(stream_read, stream), "cancel",
                    zxv_bind(stream_cancel, stream), "releaseLock",
                    zxv_bind(stream_release, stream), "closed",
                    u_get(u_get(stream, "finish"), "promise"));
}

static zx_value byte_stream(zx_value request) {
  zx_value stream = zxv_record("request", request, "chunks", zxv_array(), "readers",
                               zxv_array(), "finish", zxv_promise_with_resolvers());
  zx_value api =
      zxv_record("locked", zxv_boolean(0), "getReader", zxv_bind(stream_reader, stream),
                 "cancel", zxv_bind(stream_cancel, stream));
  u_set(stream, "api", api);
  return api;
}

static zx_value stream_ready(zx_value request, zx_value args) {
  (void)args;
  zx_value api = byte_stream(request);
  u_set(api, "allReady", u_get(u_get(request, "all"), "promise"));
  zxv_call1(u_get(u_get(request, "opening"), "resolve"), api);
  return zxv_undefined();
}

static zx_value web_stream(zx_value request) {
  zx_value opening = zxv_promise_with_resolvers(), all = zxv_promise_with_resolvers();
  u_set(request, "opening", opening);
  u_set(request, "all", all);
  u_set(request, "ready", zxv_bind(stream_ready, request));
  u_set(request, "finished", u_get(all, "resolve"));
  u_set(request, "reject", u_get(opening, "reject"));
  work(request);
  watch_signal(u_get(u_get(request, "options"), "signal"),
               zxv_bind(abort_request, request));
  return u_get(opening, "promise");
}

zx_value react_server_stream(zx_value content, zx_value options) {
  return web_stream(stream_request(content, options, zxv_undefined()));
}

zx_value react_server_resume(zx_value content, zx_value postponed, zx_value options) {
  return web_stream(stream_request(content, options, postponed));
}

/* A Node readable delivers its data to listeners or a piped destination. */
static zx_value node_flow(zx_value stream, zx_value args) {
  (void)args;
  zx_value request = u_get(stream, "request");
  if (!u_is_function(u_get(request, "write"))) {
    u_set(request, "write", u_get(stream, "write"));
    u_set(request, "end", u_get(stream, "end"));
    flow(request);
  }
  return zxv_undefined();
}

static zx_value node_emit(zx_value listeners, zx_value args) {
  for (size_t i = 0; i < u_length(listeners); i++) {
    zxv_call(u_at(listeners, i), args);
  }
  return zxv_boolean(1);
}

static void node_start(zx_value stream) {
  zxv_method1(zxv_promise_resolve(zxv_undefined()), "then",
              zxv_bind(node_flow, stream));
}

static zx_value node_on(zx_value stream, zx_value args) {
  zx_value name = u_at(args, 0);
  if (u_is(name, "data")) {
    u_push(u_get(stream, "data"), u_at(args, 1));
    node_start(stream);
  } else if (u_is(name, "end")) {
    u_push(u_get(stream, "ends"), u_at(args, 1));
  }
  return u_get(stream, "api");
}

static zx_value node_pipe(zx_value stream, zx_value args) {
  zx_value destination = u_at(args, 0);
  u_push(u_get(stream, "data"), zxv_bind(pipe_write, destination));
  u_push(u_get(stream, "ends"), zxv_bind(pipe_end, destination));
  node_start(stream);
  return destination;
}

static zx_value node_stream(zx_value request) {
  zx_value data = zxv_array(), ends = zxv_array(), api = zxv_object();
  zx_value stream =
      zxv_record("request", request, "data", data, "ends", ends, "api", api, "write",
                 zxv_bind(node_emit, data), "end", zxv_bind(node_emit, ends));
  u_set(api, "on", zxv_bind(node_on, stream));
  u_set(api, "pipe", zxv_bind(node_pipe, stream));
  return api;
}

static void collect_holes(zx_value frame, zx_value holes, zx_value writer) {
  if (!missing(u_get(frame, "boundary")) && !boundary_ready(frame)) {
    double id = u_num(writer, "next") + u_length(holes);
    u_push(holes, zxv_record("id", zxv_number(id), "path", frame_path(frame)));
    return;
  }
  zx_value order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    collect_holes(u_at(order, i), holes, writer);
  }
}

/* The prelude is written when it is read. Holes use the order in which the
 * writer numbers unfinished boundaries, so both agree on every identifier. */
static zx_value finish_prerender(zx_value request, zx_value args) {
  (void)args;
  if (zxv_truth(u_get(request, "settled"))) {
    return zxv_undefined();
  }
  u_set(request, "settled", zxv_boolean(1));
  zx_value holes = zxv_array(), writer = u_get(request, "writer"),
           root = u_get(request, "root"), postponed = zxv_null();
  collect_holes(root, holes, writer);
  if (u_length(holes)) {
    postponed = zxv_record("holes", holes, "next",
                           zxv_number(u_num(writer, "next") + u_length(holes)),
                           "identifierPrefix", u_get(root, "identifierPrefix"));
  }
  u_set(request, "aborted", zxv_boolean(1));
  zx_value prelude =
      zxv_truth(u_get(request, "node")) ? node_stream(request) : byte_stream(request);
  zxv_call1(u_get(u_get(request, "opening"), "resolve"),
            zxv_record("postponed", postponed, "prelude", prelude));
  return zxv_undefined();
}

static zx_value stop_prerender(zx_value request, zx_value args) {
  if (zxv_truth(u_get(request, "settled"))) {
    return zxv_undefined();
  }
  if (!zxv_truth(u_get(request, "shell"))) {
    return abort_request(request, args);
  }
  call_option(u_get(request, "options"), zxv_string("onError"), u_at(args, 0));
  u_set(request, "complete", zxv_boolean(1));
  return finish_prerender(request, args);
}

static zx_value prerender(zx_value content, zx_value postponed, zx_value options,
                          int node) {
  zx_value request = stream_request(content, options, postponed),
           opening = zxv_promise_with_resolvers();
  u_set(request, "opening", opening);
  u_set(request, "node", zxv_boolean(node));
  u_set(request, "finished", zxv_bind(finish_prerender, request));
  u_set(request, "reject", u_get(opening, "reject"));
  work(request);
  watch_signal(u_get(u_get(request, "options"), "signal"),
               zxv_bind(stop_prerender, request));
  return u_get(opening, "promise");
}

zx_value react_static(zx_value content, zx_value options) {
  return prerender(content, zxv_undefined(), options, 0);
}

zx_value react_static_node(zx_value content, zx_value options) {
  return prerender(content, zxv_undefined(), options, 1);
}

zx_value react_static_resume(zx_value content, zx_value postponed, zx_value options) {
  return prerender(content, postponed, options, 0);
}

zx_value react_static_resume_node(zx_value content, zx_value postponed,
                                  zx_value options) {
  return prerender(content, postponed, options, 1);
}
