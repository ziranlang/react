#include "../ui/components.h"
static zx_value read_network, listeners, last_network, scheduled, net_effect, net_state;
static zx_value net_poll(zx_value unused, zx_value args);

static void network_sample(void) {
  zx_value value = zxv_call2(read_network, zxv_string("networkState"), zxv_array());
  int changed = !zxv_equal(zxv_json_stringify(value), zxv_json_stringify(last_network));
  last_network = value;
  zx_value current = listeners;
  for (size_t i = 0; i < u_length(current); i++) {
    zx_value item = u_at(current, i);
    if (changed || !zxv_truth(u_get(item, "sent"))) {
      u_set(item, "sent", zxv_boolean(1));
      zxv_call1(u_get(item, "fn"), value);
    }
  }
  if (u_length(listeners) && !zxv_truth(scheduled)) {
    scheduled = zxv_boolean(1);
    zxv_method1(zxv_delay(zxv_number(1000)), "then", zxv_bind(net_poll, zxv_null()));
  }
}

static zx_value net_poll(zx_value unused, zx_value args) {
  (void)unused;
  (void)args;
  scheduled = zxv_boolean(0);
  if (u_length(listeners)) {
    network_sample();
  }
  return zxv_undefined();
}

static zx_value network_read(void) {
  return zxv_call2(read_network, zxv_string("networkState"), zxv_array());
}

static zx_value net_fetch(void) {
  zx_value promise = zxv_promise_with_resolvers(),
           outcome = zxv_protect(zxv_callback(network_read));
  zxv_call1(u_get(promise, zxv_truth(u_at(outcome, 0)) ? "resolve" : "reject"),
            u_at(outcome, 1));
  return u_get(promise, "promise");
}

static zx_value net_remove(zx_value item, zx_value args) {
  (void)args;
  zx_value remaining = zxv_array();
  for (size_t i = 0; i < u_length(listeners); i++) {
    if (!zxv_equal(item, u_at(listeners, i))) {
      u_push(remaining, u_at(listeners, i));
    }
  }
  listeners = remaining;
  return zxv_undefined();
}

static zx_value net_subscribe(zx_value listener) {
  zx_value item = zxv_record("fn", listener);
  u_push(listeners, item);
  network_sample();
  return zxv_bind(net_remove, item);
}

static zx_value net_mount(zx_value setter, zx_value args) {
  (void)args;
  return net_subscribe(setter);
}

static zx_value net_hook(void) {
  zx_value pair = zxv_call1(net_state, last_network);
  zxv_call2(net_effect, zxv_bind(net_mount, u_at(pair, 1)), zxv_array());
  return u_at(pair, 0);
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface NetInfoState { type: string; isConnected: boolean | null; "
      "isInternetReachable: boolean | null; details: any; }\n"
      "export declare const fetch: () => Promise<NetInfoState>;\n"
      "export declare const refresh: () => Promise<NetInfoState>;\n"
      "export declare const addEventListener: (listener: (state: NetInfoState) => "
      "any) => () => void;\n"
      "export declare const useNetInfo: () => NetInfoState;\n");
  read_network = zxv_import("./native.c", "react_android_sync");
  net_state = zxv_import("./react.c", "react_state");
  net_effect = zxv_import("./react.c", "react_effect");
  listeners = zxv_array();
  last_network = zxv_record("type", zxv_string("unknown"), "isConnected", zxv_null(),
                            "isInternetReachable", zxv_null(), "details", zxv_null());
  zx_value fetch = zxv_callback(net_fetch), subscribe = zxv_callback(net_subscribe);
  zxv_export("fetch", fetch);
  zxv_export("refresh", fetch);
  zxv_export("addEventListener", subscribe);
  zxv_export("useNetInfo", zxv_callback(net_hook));
  zxv_export(
      "default",
      zxv_record("fetch", fetch, "refresh", fetch, "addEventListener", subscribe));
}
