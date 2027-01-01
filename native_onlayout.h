/* Android gives these for a font of its own, as a part of the text's size. */
static const double cap_part = 0.711, small_part = 0.528;

/* The lines of a text, when they are not those that the app knows. */
static int told_lines(zx_value handle, zx_value place) {
  zx_value fn = u_get(handle, "onTextLayout"), lines = u_get(place, "lines"),
           out = zxv_array();
  if (!u_is_function(fn) || !zxv_is_array(lines)) {
    return 0;
  }
  for (size_t i = 0; i < u_length(lines); i++) {
    zx_value line = u_at(lines, i);
    double size = u_num(line, "size"), capital = u_num(line, "capital"),
           small = u_num(line, "small");
    u_push(out,
           zxv_record("text", u_get(line, "text"), "x", u_get(line, "x"), "y",
                      u_get(line, "y"), "width", u_get(line, "width"), "height",
                      u_get(line, "height"), "descender", u_get(line, "descent"),
                      "capHeight", zxv_number(capital > 0 ? capital : size * cap_part),
                      "ascender", u_get(line, "ascent"), "xHeight",
                      zxv_number(small > 0 ? small : size * small_part)));
  }
  zx_value known = zxv_json_stringify(out);
  if (zxv_equal(known, u_get(handle, "lines"))) {
    return 0;
  }
  u_set(handle, "lines", known);
  notify_target(fn, event_from(target_event(zxv_string("onTextLayout"),
                                            zxv_record("lines", out, "target",
                                                       u_get(handle, "_nativeTag")),
                                            EVENT_DIRECT),
                               place));
  return 1;
}

static int same_number(zx_value handle, const char *name, zx_value value) {
  int same = zxv_equal(u_get(handle, name), value);
  u_set(handle, name, value);
  return same;
}

/* What a field holds and how far it is scrolled, as ReactTextContentSizeWatcher and
 * ReactTextScrollWatcher of Android tell. */
static int told_contents(zx_value handle, zx_value place) {
  zx_value width = u_get(place, "contentWidth"), height = u_get(place, "contentHeight"),
           x = u_get(place, "scrollX"), y = u_get(place, "scrollY"),
           resized = u_get(handle, "onContentSizeChange"),
           scrolled = u_get(handle, "onScroll");
  int told = 0;
  if (!zxv_is_number(width)) {
    return 0;
  }
  int same = same_number(handle, "contentWidth", width);
  same &= same_number(handle, "contentHeight", height);
  if (!same && u_is_function(resized)) {
    zx_value payload =
        zxv_record("contentSize", zxv_record("width", width, "height", height),
                   "target", u_get(handle, "_nativeTag"));
    notify_target(resized, event_from(target_event(zxv_string("onContentSizeChange"),
                                                   payload, EVENT_DIRECT),
                                      place));
    told = 1;
  }
  if (!zxv_is_number(u_get(handle, "scrollX"))) {
    u_number(handle, "scrollX", 0);
    u_number(handle, "scrollY", 0);
  }
  same = same_number(handle, "scrollX", x);
  same &= same_number(handle, "scrollY", y);
  if (!same && u_is_function(scrolled)) {
    zx_value none = zxv_number(0), payload = zxv_object();
    u_set(payload, "contentInset",
          zxv_record("top", none, "bottom", none, "left", none, "right", none));
    u_set(payload, "contentOffset", zxv_record("x", x, "y", y));
    u_set(payload, "contentSize", zxv_record("width", none, "height", none));
    u_set(payload, "layoutMeasurement",
          zxv_record("width", u_get(place, "width"), "height", u_get(place, "height")));
    u_set(payload, "velocity", zxv_record("x", none, "y", none));
    u_set(payload, "target", u_get(handle, "_nativeTag"));
    u_number(payload, "timestamp", zxv_now());
    u_set(payload, "responderIgnoreScroll", zxv_boolean(1));
    notify_target(
        scrolled,
        event_from(target_event(zxv_string("onScroll"), payload, EVENT_DIRECT), place));
    told = 1;
  }
  return told;
}

static zx_value window_size(void);

/* The layout has whole units, but the window of a phone need not. What is as large as
 * the window has its exact size, as in React Native. The size is asked for only once
 * for each window, since that is a question to Java. */
static zx_value window_sized(zx_value box) {
  static const char *const sides[] = {"width", "height"};
  static double whole[2], exact[2];
  if (!zxv_truth(android_host) || !u_is_object(box)) {
    return box;
  }
  zx_value view = zxv_viewport();
  const double now[] = {u_num(view, "width"), u_num(view, "height")};
  for (size_t i = 0; i < 2; i++) {
    if (!(now[i] > 0) || u_num(box, sides[i]) != now[i]) {
      continue;
    }
    if (now[0] != whole[0] || now[1] != whole[1]) {
      zx_value size = window_size();
      for (size_t j = 0; j < 2; j++) {
        const double wanted = u_num(size, sides[j]);
        whole[j] = now[j];
        exact[j] = fabs(wanted - now[j]) <= .5 ? wanted : now[j];
      }
    }
    u_number(box, sides[i], exact[i]);
  }
  return box;
}

/* The host reports a place after every layout. An app hears of it when its view
 * mounts and then only when the place differs. The last place belongs to the
 * mounted handle, so a view that mounts again is told again. */
static zx_value laid_out(zx_value handle, zx_value args) {
  static const char *const sides[] = {"x", "y", "width", "height"};
  zx_value place = window_sized(u_at(args, 0)), last = u_get(handle, "layout"),
           fn = u_get(handle, "onLayout");
  int same = u_is_object(last),
      told = told_lines(handle, place) + told_contents(handle, place);
  for (size_t i = 0; i < 4 && same; i++) {
    same = zxv_equal(u_get(last, sides[i]), u_get(place, sides[i]));
  }
  if (same || !u_is_function(fn)) {
    return zxv_boolean(told);
  }
  zx_value layout = zxv_object();
  for (size_t i = 0; i < 4; i++) {
    u_set(layout, sides[i], u_get(place, sides[i]));
  }
  u_set(handle, "layout", layout);
  zx_value payload =
      zxv_record("layout", layout, "target", u_get(handle, "_nativeTag"));
  zxv_call1(fn, event_from(target_event(zxv_string("onLayout"), payload, EVENT_DIRECT),
                           place));
  return zxv_boolean(1);
}

/* attributes() hands placeHandler to the host. The app's own onLayout expects
 * React Native's event and never reaches the host itself. */
static void watch_layout(zx_value input, zx_value handle) {
  zx_value fn = u_get(input, "onLayout");
  u_set(handle, "onLayout", fn);
  if (u_is_function(fn)) {
    u_set(input, "placeHandler", zxv_bind(laid_out, handle));
  }
}

/* A text also tells of its lines, and a field of its contents. */
static int watches_detail(zx_value props, zx_value kind) {
  return u_is(kind, "RCTText")
             ? u_is_function(u_get(props, "onTextLayout"))
             : u_is(kind, "AndroidTextInput") &&
                   (u_is_function(u_get(props, "onContentSizeChange")) ||
                    u_is_function(u_get(props, "onScroll")));
}

static void watch_detail(zx_value input, zx_value handle, zx_value kind) {
  static const char *const names[] = {"onTextLayout", "onContentSizeChange",
                                      "onScroll"};
  if (!watches_detail(input, kind)) {
    return;
  }
  for (size_t i = 0; i < u_count(names); i++) {
    u_set(handle, names[i], u_get(input, names[i]));
  }
  u_set(input, "placeHandler", zxv_bind(laid_out, handle));
  u_set(input, "layoutDetail",
        zxv_string(u_is(kind, "RCTText") ? "lines" : "contents"));
}

static zx_value render_placed(zx_value component, zx_value args) {
  zx_value slot = zxv_call1(gesture_ref, zxv_null()), handle = u_get(slot, "current"),
           input = zxv_object();
  if (u_is_null(handle)) {
    last_handle = zxv_number(u_value_number(last_handle) + 1);
    handle = zxv_record("_nativeTag", last_handle);
    u_set(slot, "current", handle);
  }
  merge(input, u_at(args, 0));
  watch_layout(input, handle);
  return zxv_call1(component, input);
}

static zx_value choose_placed(zx_value entry, zx_value args) {
  zx_value props = u_at(args, 0);
  int watched = u_is_function(u_get(props, "onLayout"));
  return zxv_call1(u_get(entry, watched ? "placed" : "render"), props);
}

/* Components without a mounted handle keep the last place in a slot of their
 * own, and only while the app asks for it. */
static zx_value with_layout(zx_value component) {
  return zxv_bind(
      choose_placed,
      zxv_record("render", component, "placed",
                 zxv_call1(wrap_component, zxv_bind(render_placed, component))));
}

static zx_value pure_component(zx_value render) {
  return zxv_call2(zxv_import("./react.c", "react_pure"), render, zxv_undefined());
}

/* React Native's lists are pure: the same props do not draw them again. */
#define pure_list(render) with_layout(pure_component(zxv_callback(render)))
