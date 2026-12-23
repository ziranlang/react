/* Server rendering draws the same frames as a DOM root and writes them as HTML
 * instead of placing nodes. Effects are queued by the frames but never commit. */
static zx_value escape_html(zx_value text) {
  text = zxv_to_string(text);
  zx_value result = zxv_string("");
  size_t start = 0, length = u_length(text);
  for (size_t i = 0; i < length; i++) {
    unsigned code = u_code(text, i);
    const char *entity = code == '&'    ? "&amp;"
                         : code == '<'  ? "&lt;"
                         : code == '>'  ? "&gt;"
                         : code == '"'  ? "&quot;"
                         : code == '\'' ? "&#x27;"
                                        : "";
    if (*entity) {
      result = u_suffix(zxv_concat(result, zxv_units(text, start, i - start)), entity);
      start = i + 1;
    }
  }
  return start ? zxv_concat(result, zxv_units_after(text, start)) : text;
}

static void write_text(zx_value writer, zx_value text) {
  u_push(u_get(writer, "parts"), text);
}

#define write_html(writer, text) write_text((writer), zxv_string(text))

/* A comment keeps two adjacent text nodes apart for hydration. */
static void write_marker(zx_value writer, zx_value text) {
  if (!zxv_truth(u_get(writer, "static"))) {
    write_text(writer, text);
  }
  u_set(writer, "text", zxv_boolean(0));
}

static zx_value take_html(zx_value writer) {
  zx_value html = zxv_method1(u_get(writer, "parts"), "join", zxv_string(""));
  u_set(writer, "parts", zxv_array());
  u_set(writer, "text", zxv_boolean(0));
  return html;
}

static int safe_name(zx_value name) {
  for (size_t i = 0; i < u_length(name); i++) {
    unsigned code = u_code(name, i);
    if (code <= ' ' || code == '"' || code == '\'' || code == '>' || code == '<' ||
        code == '/' || code == '=') {
      return 0;
    }
  }
  return u_length(name) > 0;
}

static void write_attribute(zx_value writer, zx_value key, zx_value value) {
  int action = u_is(key, "action") || u_is(key, "formAction");
  if (event_name(key) || reserved_name(key)) {
    return;
  }
  if (action && u_is_function(value)) {
    value =
        zxv_string("javascript:throw new Error('React form unexpectedly submitted.')");
  } else {
    value = attribute_value(key, value);
  }
  key = attribute_name(key);
  if (missing(value) || !safe_name(key)) {
    return;
  }
  if (u_is(key, "style")) {
    size_t length = u_length(value);
    if (!length) {
      return;
    }
    if (u_code(value, length - 1) == ';') {
      value = zxv_units(value, 0, length - 1);
    }
  }
  write_html(writer, " ");
  write_text(writer, key);
  write_html(writer, "=\"");
  write_text(writer, escape_html(value));
  write_html(writer, "\"");
}

static int void_tag(zx_value tag) {
  const char *names[] = {"area",   "base",  "br",    "col",   "embed",
                         "hr",     "img",   "link",  "input", "meta",
                         "source", "track", "param", "wbr",   "keygen"};
  return one_of(tag, names, u_count(names));
}

static zx_value frame_text(zx_value frame) {
  if (u_is(u_get(frame, "type"), "#text")) {
    return u_get(frame, "text");
  }
  zx_value text = zxv_string(""), order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    text = zxv_concat(text, frame_text(u_at(order, i)));
  }
  return text;
}

static int option_selected(zx_value chosen, zx_value frame) {
  zx_value value = u_get(u_get(frame, "props"), "value");
  value = missing(value) ? frame_text(frame) : zxv_to_string(value);
  if (!zxv_is_array(chosen)) {
    return zxv_equal(zxv_to_string(chosen), value);
  }
  for (size_t i = 0; i < u_length(chosen); i++) {
    if (zxv_equal(zxv_to_string(u_at(chosen, i)), value)) {
      return 1;
    }
  }
  return 0;
}

static void write_children(zx_value writer, zx_value frame);

static void write_element(zx_value writer, zx_value frame) {
  zx_value tag = u_get(frame, "type"), props = u_get(frame, "props");
  zx_value value = u_get(props, "value"), chosen = u_get(writer, "chosen");
  int input = u_is(tag, "input"), area = u_is(tag, "textarea"),
      select = u_is(tag, "select"), option = u_is(tag, "option");
  if (!safe_name(tag)) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Invalid tag: "), tag)));
  }
  if (u_is(tag, "html") && zxv_truth(u_get(writer, "doctype"))) {
    write_html(writer, "<!DOCTYPE html>");
  }
  write_html(writer, "<");
  write_text(writer, tag);
  zx_value keys = zxv_keys(props);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i);
    if ((u_is(key, "value") && (input || area || select)) ||
        (u_is(key, "checked") && input) || (u_is(key, "selected") && option)) {
      continue;
    }
    write_attribute(writer, key, zxv_get(props, key));
  }
  if (missing(value)) {
    value = u_get(props, "defaultValue");
  }
  if (input) {
    zx_value checked = u_get(props, "checked");
    write_attribute(writer, zxv_string("checked"),
                    missing(checked) ? u_get(props, "defaultChecked") : checked);
    write_attribute(writer, zxv_string("value"), value);
  }
  if (option && (missing(chosen) ? zxv_truth(u_get(props, "selected"))
                                 : option_selected(chosen, frame))) {
    write_html(writer, " selected=\"\"");
  }
  u_set(writer, "text", zxv_boolean(0));
  if (void_tag(tag)) {
    if (u_length(u_get(frame, "order")) ||
        !missing(u_get(props, "dangerouslySetInnerHTML"))) {
      zxv_throw(zxv_error(u_suffix(tag, " is a self-closing tag and must neither have "
                                        "`children` nor use "
                                        "`dangerouslySetInnerHTML`.")));
    }
    write_html(writer, "/>");
    return;
  }
  write_html(writer, ">");
  zx_value inner = u_get(props, "dangerouslySetInnerHTML");
  if (area) {
    value = missing(value) ? frame_text(frame) : zxv_to_string(value);
  }
  if (area || u_is(tag, "pre") || u_is(tag, "listing")) {
    /* The parser drops the first newline of these elements. */
    zx_value first = area ? value : frame_text(frame);
    if (u_length(first) && u_code(first, 0) == '\n') {
      write_html(writer, "\n");
    }
  }
  if (area) {
    write_text(writer, escape_html(value));
  } else if (!missing(inner)) {
    write_text(writer, zxv_to_string(u_get(inner, "__html")));
  } else {
    if (select) {
      u_set(writer, "chosen", value);
    }
    write_children(writer, frame);
    u_set(writer, "chosen", chosen);
  }
  write_html(writer, "</");
  write_text(writer, tag);
  write_html(writer, ">");
  u_set(writer, "text", zxv_boolean(0));
}

static void write_boundary(zx_value writer, zx_value frame) {
  zx_value pending = u_get(writer, "pending");
  if (u_is(u_get(frame, "boundary"), "complete")) {
    write_marker(writer, zxv_string("<!--$-->"));
  } else if (zxv_is_array(pending) && !zxv_truth(u_get(frame, "failed"))) {
    double id = u_num(writer, "next");
    u_number(writer, "next", id + 1);
    u_push(pending, zxv_record("id", zxv_number(id), "frame", frame));
    write_marker(writer, u_number_suffix(zxv_string("<!--$?--><template id=\"B:"), id,
                                         "\"></template>"));
  } else {
    write_marker(writer, zxv_string("<!--$!--><template></template>"));
  }
  write_children(writer, frame);
  write_marker(writer, zxv_string("<!--/$-->"));
}

static void write_children(zx_value writer, zx_value frame) {
  zx_value order = u_get(frame, "order");
  for (size_t i = 0; i < u_length(order); i++) {
    zx_value child = u_at(order, i), type = u_get(child, "type");
    if (!missing(u_get(child, "container"))) {
      zxv_throw(zxv_error(zxv_string(
          "Portals are not currently supported on the server renderer. Render them "
          "conditionally so that they only appear on the client render.")));
    } else if (u_is(type, "#text")) {
      if (u_length(u_get(child, "text"))) {
        if (zxv_truth(u_get(writer, "text"))) {
          write_marker(writer, zxv_string("<!-- -->"));
        }
        write_text(writer, escape_html(u_get(child, "text")));
        u_set(writer, "text", zxv_boolean(1));
      }
    } else if (zxv_is_string(type) && !u_is(type, "#fragment")) {
      write_element(writer, child);
    } else if (!missing(u_get(child, "boundary"))) {
      write_boundary(writer, child);
    } else if (zxv_truth(u_get(child, "activity"))) {
      if (!zxv_truth(u_get(child, "hidden"))) {
        write_marker(writer, zxv_string("<!--&-->"));
        write_children(writer, child);
        write_marker(writer, zxv_string("<!--/&-->"));
      }
    } else {
      write_children(writer, child);
    }
  }
}

static zx_value server_release(zx_value context, zx_value args) {
  (void)context;
  (void)args;
  return zxv_undefined();
}

static zx_value server_fail(zx_value server, zx_value args) {
  zx_value report = u_get(server, "onError");
  return u_is_function(report) ? zxv_call1(report, u_at(args, 0)) : zxv_undefined();
}

static zx_value server_root(zx_value content, zx_value options, zx_value schedule) {
  zx_value root = instance(zxv_undefined()), server = zxv_object();
  u_set(server, "onError", u_get(options, "onError"));
  u_set(server, "fail", zxv_bind(server_fail, server));
  u_set(root, "dom", root);
  u_set(root, "server", server);
  u_set(root, "treeIds", zxv_boolean(1));
  u_set(root, "identifierPrefix", u_get(options, "identifierPrefix"));
  u_set(root, "schedule", schedule);
  u_set(root, "release", zxv_bind(server_release, zxv_undefined()));
  u_set(root, "renderChildren", zxv_bind(dom_render_children, root));
  u_set(root, "content", content);
  u_set(root, "render", zxv_bind(dom_content, root));
  return root;
}

static zx_value draw_server(zx_value root, zx_value args) {
  (void)args;
  tree_reset();
  draw(root, zxv_undefined(), zxv_undefined(), 1);
  return zxv_undefined();
}

/* Restore the caller's frame after a throw; a server render can be nested in a
 * component, for example to produce the body of a document. */
static zx_value try_server(zx_value root) {
  zx_value parent = active, overflow = tree_overflow;
  unsigned path = tree_path;
  zx_value result = zxv_protect(zxv_bind(draw_server, root));
  active = parent;
  tree_path = path;
  tree_overflow = overflow;
  return result;
}

static zx_value server_writer(int plain) {
  return zxv_record("parts", zxv_array(), "static", zxv_boolean(plain), "text",
                    zxv_boolean(0), "next", zxv_number(0));
}

static zx_value server_string(zx_value content, zx_value options, int plain) {
  if (!u_is_object(options)) {
    options = zxv_object();
  }
  zx_value root =
      server_root(content, options, zxv_bind(server_release, zxv_undefined()));
  zx_value result = try_server(root);
  if (!zxv_truth(u_at(result, 0))) {
    zx_value reason = u_at(result, 1);
    if (zxv_is_array(zxv_promise_info(reason))) {
      reason = zxv_error(zxv_string(
          "A component suspended while responding to synchronous input. This will "
          "cause the UI to be replaced with a loading indicator. To fix, updates that "
          "suspend should be wrapped with startTransition."));
    }
    dispose(root);
    zxv_throw(reason);
  }
  zx_value writer = server_writer(plain);
  write_children(writer, root);
  dispose(root);
  return take_html(writer);
}

zx_value react_server_string(zx_value content, zx_value options) {
  return server_string(content, options, 0);
}

zx_value react_server_markup(zx_value content, zx_value options) {
  return server_string(content, options, 1);
}

zx_value react_dom_version(void) {
  return zxv_string("19.3.1");
}

#include "server_stream.h"
