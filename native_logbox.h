/* React Native's list of warnings and errors: what is ignored, what counts as the same
 * log, and the notices for the newest warning and the newest error. A host only shows
 * the notices. Phones do so while an application is being debugged. */
static zx_value log_state;

static zx_value log_installed(void) {
  return u_get(log_state, "installed");
}

static int text_has(zx_value text, const char *part) {
  return zxv_truth(zxv_method1(text, "includes", zxv_string(part)));
}

static double text_at(zx_value text, const char *part) {
  return u_value_number(zxv_method1(text, "indexOf", zxv_string(part)));
}

static double text_end(zx_value text, const char *part) {
  return u_value_number(zxv_method1(text, "lastIndexOf", zxv_string(part)));
}

static zx_value text_part(zx_value text, double start, double end) {
  return zxv_method2(text, "slice", zxv_number(start), zxv_number(end));
}

static double text_size(zx_value text) {
  return u_num(text, "length");
}

/* Takes ":12" from the end of the text at PLACE and gives the number, or null. */
static zx_value trailing_number(zx_value *place) {
  double colon = text_end(*place, ":"), size = text_size(*place);
  if (colon < 0 || colon + 1 == size) {
    return zxv_null();
  }
  double number = zxv_as_number(text_part(*place, colon + 1, size));
  if (isnan(number)) {
    return zxv_null();
  }
  *place = text_part(*place, 0, colon);
  return zxv_number(number);
}

/* The calls in a trace: "at name (file:line:column)", "name@file:line:column" or only
 * the place. */
static zx_value trace_frames(zx_value trace) {
  zx_value frames = zxv_array();
  if (!zxv_is_string(trace)) {
    return zxv_is_array(trace) ? trace : frames;
  }
  zx_value lines = zxv_method1(trace, "split", zxv_string("\n"));
  for (size_t i = 0; i < u_length(lines); i++) {
    zx_value line = zxv_method0(u_at(lines, i), "trim"), name = zxv_string("<unknown>"),
             place;
    double size = text_size(line), open = text_end(line, " ("), at = text_at(line, "@");
    if (text_at(line, "at ") == 0) {
      place = text_part(line, 3, size);
      if (open > 3 && zxv_truth(zxv_method1(line, "endsWith", zxv_string(")")))) {
        name = text_part(line, 3, open);
        place = text_part(line, open + 2, size - 1);
      }
    } else if (at >= 0) {
      name = at > 0 ? text_part(line, 0, at) : name;
      place = text_part(line, at + 1, size);
    } else {
      place = line;
    }
    zx_value column = trailing_number(&place), row = trailing_number(&place);
    if (u_is_null(column)) {
      continue; /* Without a place it is no call. */
    }
    int both = !u_is_null(row);
    u_push(frames,
           zxv_record("methodName", name, "file", place, "lineNumber",
                      both ? row : column, "column", both ? column : zxv_null()));
  }
  return frames;
}

/* The older shape of a component's trace, which programs still hand over. */
static zx_value component_frames(zx_value trace) {
  if (!zxv_is_array(trace) || !u_length(trace) ||
      !zxv_is_string(u_get(u_at(trace, 0), "content"))) {
    return trace_frames(trace);
  }
  zx_value frames = zxv_array();
  for (size_t i = 0; i < u_length(trace); i++) {
    zx_value old = u_at(trace, i), place = u_get(old, "location");
    u_push(frames, zxv_record("methodName", u_get(old, "content"), "file",
                              u_get(old, "fileName"), "lineNumber", u_get(place, "row"),
                              "column", u_get(place, "column")));
  }
  return frames;
}

static zx_value log_json(zx_value value, zx_value args) {
  (void)args;
  return zxv_json_stringify(value);
}

/* A value inside a message, as React Native's stringifySafe writes it. */
static zx_value log_word(zx_value value) {
  if (zxv_is_string(value)) {
    return value;
  }
  if (u_is_object(value) && zxv_is_string(u_get(value, "stack")) &&
      zxv_is_string(u_get(value, "message"))) {
    return zxv_concat(u_suffix(zxv_to_string(u_get(value, "name")), ": "),
                      u_get(value, "message"));
  }
  if (!u_is_object(value) && !zxv_is_array(value)) {
    return zxv_to_string(value);
  }
  zx_value text = zxv_protect(zxv_bind(log_json, value));
  return zxv_truth(u_at(text, 0)) && zxv_is_string(u_at(text, 1))
             ? u_at(text, 1)
             : zxv_string("[\"object\" failed to stringify]");
}

static int is_component_trace(zx_value text) {
  double at = text_at(text, "@");
  return text_has(text, "\n    at") ||
         (at >= 0 && text_has(text_part(text, at, text_size(text)), "\n"));
}

/* Fills the places %s of a message. Logs that differ only there are of one kind. */
static zx_value log_words(zx_value args) {
  zx_value kinds = zxv_array(), words = zxv_array(), marks = zxv_array(),
           space = zxv_string(" ");
  size_t next = 0;
  if (zxv_is_string(u_at(args, 0))) {
    zx_value parts = zxv_method1(u_at(args, 0), "split", zxv_string("%s")),
             kind = u_at(parts, 0), text = kind;
    for (next = 1; next < u_length(parts); next++) {
      int given = next < u_length(args);
      zx_value word = given ? log_word(u_at(args, next)) : zxv_string("%s");
      u_push(marks, zxv_record("offset", u_get(text, "length"), "length",
                               u_get(word, "length")));
      kind = u_suffix(kind, given ? "\xef\xbb\xbf%s" : "%s");
      kind = zxv_concat(kind, u_at(parts, next));
      text = zxv_concat(zxv_concat(text, word), u_at(parts, next));
    }
    u_push(kinds, kind);
    u_push(words, text);
  }
  for (; next < u_length(args); next++) {
    zx_value word = log_word(u_at(args, next));
    u_push(kinds, word);
    u_push(words, word);
  }
  return zxv_record(
      "category", zxv_method1(kinds, "join", space), "message",
      zxv_record("content", zxv_method1(words, "join", space), "substitutions", marks));
}

/* The message in ARGS without the trace of a component that React put into them. */
static zx_value log_parsed(zx_value args) {
  zx_value rest = zxv_array(), frames = zxv_array(), first = u_at(args, 0);
  size_t count = u_length(args);
  zx_value last = count ? u_at(args, count - 1) : zxv_undefined();
  if (count > 1 && zxv_is_string(first) && zxv_is_string(last) &&
      zxv_truth(zxv_method1(first, "endsWith", zxv_string("%s"))) &&
      is_component_trace(last)) {
    frames = trace_frames(last);
    rest = zxv_method2(args, "slice", zxv_number(0), zxv_number(count - 1));
    zxv_set(rest, zxv_number(0), text_part(first, 0, text_size(first) - 2));
  } else {
    for (size_t i = 0; i < count; i++) {
      zx_value word = u_at(args, i);
      if (!zxv_is_string(word) || !is_component_trace(word)) {
        u_push(rest, word);
        continue;
      }
      double end = text_at(word, "\n    at");
      end = end < 0 ? text_at(word, "\n") : end;
      if (end > 0) {
        u_push(rest, text_part(word, 0, end));
      }
      frames = trace_frames(word);
    }
  }
  zx_value log = log_words(rest);
  u_set(log, "componentStack", frames);
  return log;
}

static int log_ignored(zx_value text) {
  zx_value patterns = u_get(log_state, "patterns");
  for (size_t i = 0; i < u_length(patterns); i++) {
    zx_value pattern = u_at(patterns, i);
    if (zxv_is_string(pattern) ? zxv_truth(zxv_method1(text, "includes", pattern))
                               : zxv_truth(zxv_method1(pattern, "test", text))) {
      return 1;
    }
  }
  return 0;
}

static int is_warning(zx_value log) {
  return u_is(u_get(log, "level"), "warn");
}

static zx_value log_title(zx_value log) {
  return zxv_string(zxv_truth(u_get(log, "isComponentError")) ? "Render Error"
                    : is_warning(log)                         ? "Console Warning"
                    : u_is(u_get(log, "level"), "fatal")      ? "Uncaught Error"
                                                              : "Console Error");
}

static zx_value frame_lines(zx_value frames) {
  zx_value lines = zxv_array();
  for (size_t i = 0; i < u_length(frames); i++) {
    zx_value frame = u_at(frames, i), row = u_get(frame, "lineNumber");
    zx_value line =
        zxv_concat(u_suffix(zxv_to_string(u_get(frame, "methodName")), " ("),
                   zxv_to_string(u_get(frame, "file")));
    if (zxv_is_number(row)) {
      line = zxv_concat(u_suffix(line, ":"), zxv_to_string(row));
    }
    u_push(lines, u_suffix(line, ")"));
  }
  return lines;
}

/* What a host shows of LOG, of which there are TOTAL of the same level. */
static zx_value log_notice(zx_value log, int total) {
  return zxv_record("level", zxv_string(is_warning(log) ? "warn" : "error"), "total",
                    zxv_number(total), "title", log_title(log), "text",
                    u_get(u_get(log, "message"), "content"), "stack",
                    frame_lines(u_get(log, "stack")), "componentStack",
                    frame_lines(u_get(log, "componentStack")));
}

/* The newest warning and the newest error. */
static zx_value log_notices(void) {
  zx_value notices = zxv_array(), logs = u_get(log_state, "logs");
  for (int warning = 1; warning >= 0 && !zxv_truth(u_get(log_state, "muted"));
       warning--) {
    zx_value newest = zxv_null();
    int total = 0;
    for (size_t i = 0; i < u_length(logs); i++) {
      if (is_warning(u_at(logs, i)) == warning) {
        newest = u_at(logs, i);
        total++;
      }
    }
    if (total) {
      u_push(notices, log_notice(newest, total));
    }
  }
  return notices;
}

/* OPENED is a log that a host shows at once and in full, or null. */
static zx_value log_draw(zx_value opened) {
  return ask_module("LogBox", "update",
                    zxv_list(log_notices(),
                             u_is_object(opened) ? log_notice(opened, 1) : zxv_null()));
}

static zx_value log_clear(void) {
  if (u_length(u_get(log_state, "logs"))) {
    u_set(log_state, "logs", zxv_array());
    log_draw(zxv_null());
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
  u_set(log_state, "installed", zxv_boolean(0));
  return zxv_undefined();
}

/* A new pattern takes away the logs that are already there, too. */
static zx_value log_ignore(zx_value entries) {
  zx_value patterns = u_get(log_state, "patterns"), logs = u_get(log_state, "logs"),
           kept = zxv_array();
  for (size_t i = 0; i < u_length(entries); i++) {
    if (!zxv_truth(zxv_method1(patterns, "includes", u_at(entries, i)))) {
      u_push(patterns, u_at(entries, i));
    }
  }
  for (size_t i = 0; i < u_length(logs); i++) {
    if (!log_ignored(u_get(u_get(u_at(logs, i), "message"), "content"))) {
      u_push(kept, u_at(logs, i));
    }
  }
  if (u_length(kept) != u_length(logs)) {
    u_set(log_state, "logs", kept);
    log_draw(zxv_null());
  }
  return zxv_undefined();
}

static zx_value log_ignore_all(zx_value value) {
  zx_value muted = zxv_boolean(is_nothing(value) || zxv_truth(value));
  if (!zxv_equal(muted, u_get(log_state, "muted"))) {
    u_set(log_state, "muted", muted);
    log_draw(zxv_null());
  }
  return zxv_undefined();
}

/* A log like the one before only counts there. An uncaught error opens by itself. */
static zx_value log_append(zx_value log) {
  zx_value logs = u_get(log_state, "logs");
  size_t count = u_length(logs);
  if (!zxv_truth(log_installed()) ||
      log_ignored(u_get(u_get(log, "message"), "content"))) {
    return zxv_undefined();
  }
  if (count &&
      zxv_equal(u_get(u_at(logs, count - 1), "category"), u_get(log, "category"))) {
    return zxv_undefined();
  }
  u_push(logs, log);
  return log_draw(u_is(u_get(log, "level"), "fatal") ? log : zxv_null());
}

/* A message of this module or of the phone. */
static zx_value log_show(zx_value level, zx_value message) {
  zx_value log = log_parsed(zxv_list(log_word(message)));
  u_set(log, "level", level);
  return log_append(log);
}

static zx_value log_console(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value log = log_parsed(zxv_method1(args, "slice", zxv_number(1)));
  u_set(log, "level", u_at(args, 0));
  return log_append(log);
}

static zx_value log_item(zx_value item) {
  return log_append(zxv_record(
      "level", u_get(item, "level"), "category", u_get(item, "category"), "message",
      u_get(item, "message"), "stack", trace_frames(u_get(item, "stack")),
      "componentStack", component_frames(u_get(item, "componentStack"))));
}

static zx_value log_exception(zx_value error) {
  zx_value text = u_get(error, "originalMessage"),
           trace = u_get(error, "componentStack"),
           args = zxv_list(is_nothing(text) ? zxv_string("Unknown") : text), log;
  int component = zxv_truth(u_get(error, "isComponentError")),
      fatal = component || zxv_truth(u_get(error, "isFatal"));
  if (fatal || !is_nothing(trace)) {
    log = log_words(args);
    u_set(log, "componentStack", trace_frames(trace));
  } else {
    log = log_parsed(args);
  }
  u_set(log, "level", zxv_string(fatal ? "fatal" : "error"));
  u_set(log, "stack", trace_frames(u_get(error, "stack")));
  u_set(log, "isComponentError", zxv_boolean(component));
  return log_append(log);
}

static zx_value log_box(void) {
  log_state = zxv_record("installed", zxv_boolean(0), "patterns", zxv_array(), "logs",
                         zxv_array(), "muted", zxv_boolean(0));
  log_install();
  return zxv_record(
      "install", zxv_callback(log_install), "uninstall", zxv_callback(log_uninstall),
      "isInstalled", zxv_callback(log_installed), "ignoreLogs",
      zxv_callback(log_ignore), "ignoreAllLogs",
      optional_args(zxv_callback(log_ignore_all)), "clearAllLogs",
      zxv_callback(log_clear), "addConsoleLog", zxv_bind(log_console, zxv_undefined()),
      "addLog", zxv_callback(log_item), "addException", zxv_callback(log_exception));
}
