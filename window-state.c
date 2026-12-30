#include "../ui/components.h"

/* The state of the program's window, "active" or "background". The host tells of a
 * change while it happens: Android while the activity pauses and a browser while it
 * hides or closes the page, so a listener can still save. Android also tells of
 * "focus" and "blur". X11 reports when the window is hidden and restored. */
static zx_value state, listeners;

static zx_value state_changed(zx_value next) {
  if (!u_is(next, "focus") && !u_is(next, "blur")) {
    if (zxv_equal(next, state)) {
      return zxv_undefined();
    }
    state = next;
  }
  zx_value told = listeners;
  for (size_t i = 0; i < u_length(told); i++) {
    zxv_call1(u_get(u_at(told, i), "listener"), next);
  }
  return zxv_undefined();
}

static zx_value state_now(void) {
  if (!zxv_truth(state)) {
    zx_value answer = zxv_call1(zxv_value_service("react"),
                                zxv_record("windowState", zxv_callback(state_changed)));
    state = zxv_is_string(answer) ? answer : zxv_string("active");
  }
  return state;
}

/* Changes copy the list, so a round that runs keeps its own. */
static zx_value state_forget(zx_value item) {
  zx_value left = zxv_array();
  for (size_t i = 0; i < u_length(listeners); i++) {
    if (!zxv_equal(u_at(listeners, i), item)) {
      u_push(left, u_at(listeners, i));
    }
  }
  listeners = left;
  return zxv_undefined();
}

static zx_value state_listen(zx_value listener) {
  zx_value item = zxv_record("listener", listener), more = zxv_array();
  for (size_t i = 0; i < u_length(listeners); i++) {
    u_push(more, u_at(listeners, i));
  }
  u_push(more, item);
  listeners = more;
  state_now();
  return zxv_bind(state_forget, item);
}

static void zx_module_init(void) {
  zxv_type_source(
      "export type WindowState = \"active\" | \"background\";\n"
      "export declare const windowState: () => WindowState;\n"
      "export declare const onWindowState: (listener: (state: WindowState | \"focus\" "
      "| \"blur\") => void) => () => void;\n");
  listeners = zxv_array();
  zxv_export("windowState", zxv_callback(state_now));
  zxv_export("onWindowState", zxv_callback(state_listen));
}
