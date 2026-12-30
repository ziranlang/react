/* An Android dialog and its short messages where the platform has none of its own: on a
 * desktop, in a browser and on iOS. They lie over the application that started last. */
static zx_value open_alerts, open_toasts;

static void notices_change(void) {
  zx_value state = zxv_get(mounted_apps, zxv_to_string(notice_tag));
  if (u_is_object(state)) {
    zxv_call0(u_get(u_get(state, "root"), "invalidate"));
  }
}

/* The dialog leaves before the program hears of it, since it may open the next one. */
static zx_value alert_leaves(zx_value notice, zx_value index) {
  if (zxv_equal(u_at(open_alerts, 0), notice)) {
    zxv_method0(open_alerts, "shift");
    notices_change();
    alert_selected(u_get(notice, "args"), index);
  }
  return zxv_undefined();
}

static zx_value alert_pressed(zx_value binding, zx_value args) {
  (void)args;
  return alert_leaves(u_get(binding, "notice"), u_get(binding, "index"));
}

/* Back, Escape and a press beside the dialog. */
static zx_value alert_cancelled(zx_value notice, zx_value args) {
  (void)args;
  return zxv_truth(u_get(notice, "cancelable")) ? alert_leaves(notice, zxv_number(-1))
                                                : zxv_undefined();
}

static zx_value notice_box(const char *tag, const char *style, zx_value children) {
  return u_element(zxv_string(tag), zxv_record("style", zxv_string(style)), children);
}

static zx_value alert_button(zx_value notice, size_t index, int dark) {
  zx_value label = u_at(u_get(notice, "labels"), index),
           binding = zxv_record("notice", notice, "index", zxv_number(index)),
           attrs = zxv_record(
               "onClick", zxv_bind(alert_pressed, binding), "style",
               u_suffix(zxv_string("border:0;background:transparent;padding:10px 12px;"
                                   "font-size:14px;font-weight:500;cursor:pointer;"
                                   "text-transform:uppercase;color:"),
                        dark ? "#80cbc4" : "#008577"));
  return u_element(zxv_string("button"), attrs, zxv_list(label));
}

/* Android puts the last button at the end, the one before it next to that, and a first
 * of three at the start. */
static zx_value alert_box(zx_value notice) {
  int dark = u_is(color_scheme(), "dark");
  size_t count = u_length(u_get(notice, "labels"));
  zx_value parts = zxv_array(), row = zxv_array(), screen = window_size(),
           title = u_get(notice, "title"), message = u_get(notice, "message");
  if (!u_is(title, "")) {
    u_push(parts,
           notice_box("div", "font-size:20px;font-weight:500;padding:18px 24px 0",
                      zxv_list(title)));
  }
  if (!u_is(message, "")) {
    u_push(parts, notice_box("div",
                             dark ? "font-size:16px;padding:12px 24px 0;color:#c4c4c4"
                                  : "font-size:16px;padding:12px 24px 0;color:#5f5f5f",
                             zxv_list(message)));
  }
  for (size_t i = 0; i < count; i++) {
    if (count == 3 && i == 1) {
      u_push(row, notice_box("div", "flex:1", zxv_array()));
    }
    u_push(row, alert_button(notice, i, dark));
  }
  u_push(parts,
         notice_box("div",
                    "display:flex;justify-content:flex-end;padding:16px 12px 8px",
                    row));
  zx_value card = zxv_record(
      "style",
      u_suffix(zxv_string("display:flex;flex-direction:column;position:relative;"
                          "min-width:280px;"
                          "max-width:560px;border-radius:4px;"
                          "box-shadow:0 12px 24px rgba(0,0,0,.4);"),
               dark ? "background:#424242;color:white"
                    : "background:white;color:#212121"));
  zx_value shade = zxv_record(
      "style",
      style_text(zxv_record(
          "display", zxv_string("flex"), "alignItems", zxv_string("center"),
          "justifyContent", zxv_string("center"), "width", u_get(screen, "width"),
          "maxWidth", u_get(screen, "width"), "height", u_get(screen, "height"),
          "maxHeight", u_get(screen, "height"), "backgroundColor",
          rgba_text(0, 0, 0, .6))),
      "open", zxv_boolean(1), "role", zxv_string("alertdialog"), "aria-modal",
      zxv_boolean(1), "aria-label", title, "onCancel",
      zxv_bind(alert_cancelled, notice));
  zx_value beside =
      zxv_record("aria-hidden", zxv_boolean(1), "style",
                 zxv_string("position:absolute;top:0;left:0;right:0;bottom:0"),
                 "onClick", zxv_bind(alert_cancelled, notice));
  return u_element(zxv_string("dialog"), shade,
                   zxv_list(u_element(zxv_string("div"), beside, zxv_array()),
                            u_element(zxv_string("div"), card, parts)));
}

static zx_value open_alert(zx_value title, zx_value message, zx_value labels,
                           int cancelable, zx_value args) {
  u_push(open_alerts, zxv_record("title", title, "message", message, "labels", labels,
                                 "cancelable", zxv_boolean(cancelable), "args", args));
  notices_change();
  return zxv_undefined();
}

static zx_value toast_ends(zx_value ignored, zx_value args);

/* Android's times: two seconds, or three and a half. */
static void toast_starts(void) {
  zx_value toast = u_at(open_toasts, 0);
  if (u_is_object(toast)) {
    after_delay(u_num(toast, "duration") == 1 ? 3500 : 2000, toast_ends, zxv_null());
  }
  notices_change();
}

/* The next message waits until the first one is gone. */
static zx_value toast_ends(zx_value ignored, zx_value args) {
  (void)ignored;
  (void)args;
  zxv_method0(open_toasts, "shift");
  toast_starts();
  return zxv_undefined();
}

static zx_value toast_box(zx_value toast) {
  enum { TOP = 0x30, BOTTOM = 0x50, SIDE = 64 };

  int gravity = (int)u_num(toast, "gravity"), top = (gravity & 0x70) == TOP,
      bottom = (gravity & 0x70) == BOTTOM;
  double x = u_num(toast, "x"), y = u_num(toast, "y");
  zx_value place = zxv_record(
      "display", zxv_string("flex"), "position", zxv_string("absolute"), "left",
      zxv_number(x), "width", u_get(window_size(), "width"), "height",
      u_get(window_size(), "height"), "top", zxv_number(top || bottom ? 0 : y),
      "flexDirection", zxv_string("column"), "alignItems", zxv_string("center"),
      "justifyContent",
      zxv_string(top      ? "flex-start"
                 : bottom ? "flex-end"
                          : "center"),
      "pointerEvents", zxv_string("none"));
  if (top || bottom) {
    u_number(place, top ? "paddingTop" : "paddingBottom", SIDE + y);
  }
  u_set(place, "boxSizing", zxv_string("border-box"));
  zx_value attrs = zxv_record("style", style_text(place), "role", zxv_string("status"));
  return u_element(zxv_string("div"), attrs,
                   zxv_list(notice_box("div",
                                       "background:#323232;color:white;font-size:14px;"
                                       "padding:12px 24px;border-radius:24px;"
                                       "max-width:300px",
                                       zxv_list(u_get(toast, "message")))));
}

static zx_value show_toast(zx_value message, zx_value duration, zx_value gravity,
                           zx_value x, zx_value y) {
  u_push(open_toasts, zxv_record("message", zxv_to_string(message), "duration",
                                 duration, "gravity", gravity, "x", x, "y", y));
  if (u_length(open_toasts) == 1) {
    toast_starts();
  }
  return zxv_undefined();
}

/* What lies over the application of TAG. */
static void add_notices(zx_value children, zx_value tag) {
  if (!zxv_equal(tag, notice_tag)) {
    return;
  }
  if (u_length(open_alerts)) {
    u_push(children, alert_box(u_at(open_alerts, 0)));
  }
  if (u_length(open_toasts)) {
    u_push(children, toast_box(u_at(open_toasts, 0)));
  }
}

static zx_value toast_shown(zx_value placed, zx_value args) {
  int own = zxv_truth(placed);
  zx_value none = zxv_number(0), x = u_at(args, 3), y = u_at(args, 4);
  return show_toast(u_at(args, 0), u_at(args, 1), own ? u_at(args, 2) : zxv_number(81),
                    zxv_is_number(x) ? x : none, zxv_is_number(y) ? y : none);
}

/* The clipboard of the platform. A browser asks before it answers. */
static zx_value clipboard_begin, clipboard_result;

static zx_value clipboard_wait(zx_value answer, zx_value ignored) {
  (void)ignored;
  zx_value text = zxv_call0(clipboard_result);
  if (u_is_null(text)) {
    after_delay(30, clipboard_wait, answer);
  } else {
    zxv_awaitable_settle(answer, zxv_is_string(text) ? text : zxv_string(""), 0);
  }
  return zxv_undefined();
}

static zx_value clipboard_read(void) {
  zx_value answer = zxv_awaitable_new(), text = zxv_call1(clipboard_begin, zxv_null());
  if (u_is_null(text)) {
    after_delay(30, clipboard_wait, answer);
  } else {
    zxv_awaitable_settle(answer, zxv_is_string(text) ? text : zxv_string(""), 0);
  }
  return answer;
}

static zx_value clipboard_write(zx_value text) {
  zxv_call1(clipboard_begin, zxv_to_string(text));
  return zxv_undefined();
}

/* No desktop asks for Android's permissions, so none is granted. */
static zx_value permission_answer(zx_value answer, zx_value args) {
  (void)args;
  zx_value result = zxv_awaitable_new();
  zxv_awaitable_settle(result, answer, 0);
  return result;
}

static zx_value permissions_refused(zx_value names) {
  zx_value answers = zxv_object();
  for (size_t i = 0; i < u_length(names); i++) {
    zxv_set(answers, u_at(names, i), zxv_string("denied"));
  }
  return permission_answer(answers, zxv_undefined());
}

/* Replace the services that only Android's own side has. */
static void desktop_services(zx_value toast, zx_value clipboard, zx_value permissions) {
  open_alerts = zxv_array();
  open_toasts = zxv_array();
  if (zxv_truth(android_host)) {
    return;
  }
  u_set(toast, "show", zxv_bind(toast_shown, zxv_boolean(0)));
  u_set(toast, "showWithGravity", zxv_bind(toast_shown, zxv_boolean(1)));
  u_set(toast, "showWithGravityAndOffset", zxv_bind(toast_shown, zxv_boolean(1)));
  clipboard_begin = zxv_import("ziran/clipboard/clipboard", "beginText");
  clipboard_result = zxv_import("ziran/clipboard/clipboard", "textResult");
  u_set(clipboard, "getString", zxv_callback(clipboard_read));
  u_set(clipboard, "setString", zxv_callback(clipboard_write));
  const char *asks[] = {"check", "checkPermission", "requestPermission"};
  for (size_t i = 0; i < u_count(asks); i++) {
    u_set(permissions, asks[i], zxv_bind(permission_answer, zxv_boolean(0)));
  }
  u_set(permissions, "request", zxv_bind(permission_answer, zxv_string("denied")));
  u_set(permissions, "requestMultiple", zxv_callback(permissions_refused));
}
