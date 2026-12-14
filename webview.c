#include "../ui/components.h"
/* A document is a regular ZX subtree. Loading and cancellation share the RN
 * networking adapter. No browser, page script, or secondary runtime exists. */
static zx_value document_effect, document_state, document_ref, document_scroll,
    document_net, document_imperative;

static void document_notify(zx_value task, const char *name, zx_value error) {
  zx_value owner = u_get(task, "owner"), fn = u_get(u_get(owner, "props"), name);
  if (!u_is_function(fn)) {
    return;
  }
  zx_value info = zxv_record("url", u_get(task, "url"), "loading",
                             zxv_boolean(u_is(zxv_string(name), "onLoadStart")));
  if (zxv_is_string(error)) {
    u_set(info, "description", error);
  }
  zxv_call1(fn, zxv_record("nativeEvent", info));
}

static void document_release(zx_value task) {
  zx_value subscriptions = u_get(task, "subscriptions");
  for (size_t i = 0; i < u_length(subscriptions); i++) {
    zxv_method0(u_at(subscriptions, i), "remove");
  }
  u_set(task, "subscriptions", zxv_array());
  u_set(task, "id", zxv_undefined());
}

static zx_value document_cancel(zx_value task, zx_value args) {
  (void)args;
  zx_value id = u_get(task, "id");
  document_release(task);
  if (zxv_is_number(id)) {
    zxv_method1(document_net, "abortRequest", id);
  }
  return zxv_undefined();
}

static void document_complete(zx_value task, zx_value html, zx_value error) {
  document_release(task);
  zx_value owner = u_get(task, "owner"), nodes = zxv_undefined();
  if (!zxv_is_string(error) && zxv_is_string(html)) {
    zx_value data =
        zxv_call1(zxv_service("react"), zxv_concat(zxv_string("html:"), html));
    if (zxv_is_string(data)) {
      nodes = u_get(zxv_json_parse_safe(data), "value");
    }
  }
  if (!zxv_is_array(nodes) && !zxv_is_string(error)) {
    error = zxv_string("Could not parse native HTML document");
  }
  zxv_call1(u_get(owner, "update"), zxv_is_array(nodes) ? nodes : zxv_array());
  document_notify(task, zxv_is_string(error) ? "onError" : "onLoad", error);
  document_notify(task, "onLoadEnd", error);
}

static zx_value document_request_id(zx_value task, zx_value args) {
  u_set(task, "id", u_at(args, 0));
  return zxv_undefined();
}

static zx_value document_packet(zx_value binding, zx_value args) {
  zx_value task = u_get(binding, "task"), packet = u_at(args, 0);
  if (zxv_equal(u_get(task, "id"), u_at(packet, 0))) {
    if (zxv_truth(u_get(binding, "done"))) {
      document_complete(task, u_get(task, "html"), u_at(packet, 1));
    } else {
      u_set(task, "html", u_at(packet, 1));
    }
  }
  return zxv_undefined();
}

static zx_value document_load(zx_value owner, zx_value args) {
  (void)args;
  zx_value props = u_get(owner, "props"), source = u_get(props, "source"),
           url = u_get(source, "uri"), html = u_get(source, "html"), subs = zxv_array();
  if (zxv_is_string(html)) {
    url = u_get(source, "baseUrl");
  }
  zx_value task = zxv_record("owner", owner, "subscriptions", subs, "url",
                             zxv_is_string(url) ? url : zxv_string("about:blank"));
  u_set(owner, "task", task);
  document_notify(task, "onLoadStart", zxv_undefined());
  if (zxv_truth(u_get(props, "javaScriptEnabled")) ||
      zxv_truth(u_get(props, "injectedJavaScript"))) {
    document_complete(task, zxv_undefined(),
                      zxv_string("Page JavaScript is unavailable in ZX"));
  } else if (zxv_is_string(html)) {
    document_complete(task, html, zxv_undefined());
  } else if (zxv_is_string(url)) {
    for (int i = 0; i < 2; i++) {
      zx_value fn =
          zxv_bind(document_packet, zxv_record("task", task, "done", zxv_boolean(i)));
      u_push(subs, zxv_method2(document_net, "addListener",
                               zxv_string(i ? "didCompleteNetworkResponse"
                                            : "didReceiveNetworkData"),
                               fn));
    }
    zx_value headers = u_get(source, "headers");
    zxv_call(u_get(document_net, "sendRequest"),
             zxv_list(zxv_string("GET"), zxv_undefined(), url,
                      u_is_object(headers) ? headers : zxv_object(), zxv_null(),
                      zxv_string("text"), zxv_boolean(0), zxv_number(30000),
                      zxv_bind(document_request_id, task), zxv_boolean(0)));
  } else {
    document_complete(task, zxv_undefined(),
                      zxv_string("Expected HTML or a document URI"));
  }
  return zxv_bind(document_cancel, task);
}

static zx_value document_stop(zx_value owner, zx_value args) {
  zx_value task = u_get(owner, "task");
  return u_is_object(task) ? document_cancel(task, args) : zxv_undefined();
}

static zx_value document_reload(zx_value owner, zx_value args) {
  (void)args;
  return zxv_call1(u_get(owner, "reload"), zxv_object());
}

static zx_value document_commands(zx_value owner, zx_value args) {
  (void)args;
  return zxv_record("stopLoading", zxv_bind(document_stop, owner), "reload",
                    zxv_bind(document_reload, owner));
}

static zx_value document_render(zx_value props) {
  zx_value slot = zxv_call1(document_ref, zxv_null()), owner = u_get(slot, "current"),
           state = zxv_call1(document_state, zxv_array()),
           revision = zxv_call1(document_state, zxv_null());
  if (u_is_null(owner)) {
    owner = zxv_object();
    u_set(slot, "current", owner);
  }
  u_set(owner, "props", props);
  u_set(owner, "update", u_at(state, 1));
  u_set(owner, "reload", u_at(revision, 1));
  zxv_call3(document_imperative, u_get(props, "ref"),
            zxv_bind(document_commands, owner), zxv_list(owner));
  zxv_call2(document_effect, zxv_bind(document_load, owner),
            zxv_list(zxv_json_stringify(u_get(props, "source")), u_at(revision, 0),
                     u_get(props, "javaScriptEnabled"),
                     u_get(props, "injectedJavaScript")));
  return zxv_call1(document_scroll, zxv_record("style", u_get(props, "style"),
                                               "children", u_at(state, 0)));
}

static void zx_module_init(void) {
  document_scroll = zxv_import("./native.c", "ScrollView");
  document_net = zxv_import("./native.c", "Networking");
  document_effect = zxv_import("./react.c", "react_effect");
  document_ref = zxv_import("./react.c", "react_ref");
  document_imperative = zxv_import("./react.c", "react_imperative");
  document_state = zxv_import("./react.c", "react_state");
  zx_value component = zxv_call1(zxv_import("./react.c", "react_component"),
                                 zxv_callback(document_render));
  zxv_type_source("import type {Element} from 'ziran';",
                  "import type {ViewProps} from './native';",
                  "export interface WebViewHandle {reload():void;stopLoading():void}",
                  "type "
                  "Listener=(event:{nativeEvent:{url:string;loading:boolean;"
                  "description?:string}})=>void;",
                  "export interface WebViewProps "
                  "{source:{html:string;baseUrl?:string}|{uri:string;headers?:Record<"
                  "string,string>};javaScriptEnabled?:false;style?:ViewProps['style'];"
                  "ref?:{current:WebViewHandle|null};onLoadStart?:Listener;onLoad?:"
                  "Listener;onError?:Listener;onLoadEnd?:Listener}",
                  "type DocumentComponent=(props:WebViewProps)=>Element|null;");
  zxv_export("WebView", component, "DocumentComponent");
  zxv_export("default", component, "DocumentComponent");
}
