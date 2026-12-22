#include <ziran_value.h>

/* Public callbacks may be called by browser code with omitted arguments.
 * The imported C functions have a fixed parameter count. */
static zx_value optional_options(zx_value callback, zx_value args) {
  return zxv_call2(callback, zxv_get(args, zxv_number(0)),
                   zxv_get(args, zxv_number(1)));
}

static zx_value optional_reason(zx_value callback, zx_value args) {
  return zxv_call1(callback, zxv_get(args, zxv_number(0)));
}

static zx_value optional_key(zx_value portal, zx_value args) {
  return zxv_call3(portal, zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)),
                   zxv_get(args, zxv_number(2)));
}

/* React's own packages call the renderer through short names whose arguments are
 * positional. Adapt them to the public functions they stand for. */
static zx_value positional(zx_value binding, zx_value args) {
  zx_value names = zxv_get(binding, zxv_string("names")), options = zxv_object();
  zx_value last = zxv_get(args, zxv_number(zxv_length(names) + 1));
  zx_value fixed = zxv_get(binding, zxv_string("as"));
  if (zxv_equal(zxv_typeof(last), zxv_string("object")) && zxv_truth(last)) {
    zx_value keys = zxv_keys(last);
    for (double i = 0; i < zxv_length(keys); i++) {
      zx_value key = zxv_get(keys, zxv_number(i));
      zxv_set(options, key, zxv_get(last, key));
    }
  }
  for (double i = 0; i < zxv_length(names); i++) {
    zxv_set(options, zxv_get(names, zxv_number(i)), zxv_get(args, zxv_number(i + 1)));
  }
  if (zxv_truth(fixed)) {
    zxv_set(options, zxv_string("as"), fixed);
  }
  return zxv_call2(zxv_get(binding, zxv_string("call")), zxv_get(args, zxv_number(0)),
                   options);
}

static zx_value adapt(zx_value call, const char *name, const char *as) {
  zx_value names = zxv_array();
  if (*name) {
    zxv_append(names, zxv_string(name));
  }
  return zxv_bind(positional, zxv_record("call", call, "names", names, "as",
                                         *as ? zxv_string(as) : zxv_undefined()));
}

/* Updates outside an event already share one render. The call itself is all that
 * remains of the legacy batching interface. */
static zx_value batched(zx_value context, zx_value args) {
  (void)context;
  return zxv_call1(zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)));
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface ResourceOptions { as?: string; crossOrigin?: string; "
      "integrity?: string; nonce?: string; fetchPriority?: string; precedence?: "
      "string; type?: string; media?: string; referrerPolicy?: string; "
      "imageSrcSet?: string; imageSizes?: string; }\n"
      "export interface FormData { get(name: string): any; getAll(name: string): "
      "any[]; has(name: string): boolean; append(name: string, value: any): void; "
      "set(name: string, value: any): void; delete(name: string): void; }\n"
      "export type FormStatus = { pending: false; data: null; method: null; action: "
      "null } | { pending: true; data: FormData; method: string; action: any };\n"
      "export declare const createPortal: (children: any, container: any, key?: "
      "string | number | null) => any;\n"
      "export declare const flushSync: (callback: () => any) => any;\n"
      "export declare const browser: (reason?: any) => any;\n"
      "export declare const preconnect: (href: string, options?: { crossOrigin?: "
      "string }) => void;\n"
      "export declare const prefetchDNS: (href: string) => void;\n"
      "export declare const preload: (href: string, options: ResourceOptions) => "
      "void;\n"
      "export declare const preloadModule: (href: string, options?: "
      "ResourceOptions) => void;\n"
      "export declare const preinit: (href: string, options: ResourceOptions) => "
      "void;\n"
      "export declare const preinitModule: (href: string, options?: "
      "ResourceOptions) => void;\n"
      "export declare const requestFormReset: (form: any) => void;\n"
      "export declare const useFormStatus: () => FormStatus;\n");
  zx_value api = zxv_object();

  zx_value createPortal =
      zxv_bind(optional_key, zxv_import("./react.c", "react_portal"));
  zxv_export("createPortal", createPortal);
  zxv_set(api, zxv_string("createPortal"), createPortal);

  zx_value flushSync = zxv_import("./react.c", "react_flush_sync");
  zxv_export("flushSync", flushSync);
  zxv_set(api, zxv_string("flushSync"), flushSync);

  zx_value useFormState = zxv_import("./index.c", "useActionState");
  zxv_export("useFormState", useFormState);
  zxv_set(api, zxv_string("useFormState"), useFormState);

  zx_value browser =
      zxv_bind(optional_reason, zxv_import("./react.c", "react_browser"));
  zxv_export("browser", browser);
  zxv_set(api, zxv_string("browser"), browser);

  zx_value preconnect =
      zxv_bind(optional_options, zxv_import("./react.c", "react_preconnect"));
  zxv_export("preconnect", preconnect);
  zxv_set(api, zxv_string("preconnect"), preconnect);

  zx_value prefetchDNS = zxv_import("./react.c", "react_prefetch_dns");
  zxv_export("prefetchDNS", prefetchDNS);
  zxv_set(api, zxv_string("prefetchDNS"), prefetchDNS);

  zx_value preload = zxv_import("./react.c", "react_preload");
  zxv_export("preload", preload);
  zxv_set(api, zxv_string("preload"), preload);

  zx_value preloadModule =
      zxv_bind(optional_options, zxv_import("./react.c", "react_preload_module"));
  zxv_export("preloadModule", preloadModule);
  zxv_set(api, zxv_string("preloadModule"), preloadModule);

  zx_value preinit = zxv_import("./react.c", "react_preinit");
  zxv_export("preinit", preinit);
  zxv_set(api, zxv_string("preinit"), preinit);

  zx_value preinitModule =
      zxv_bind(optional_options, zxv_import("./react.c", "react_preinit_module"));
  zxv_export("preinitModule", preinitModule);
  zxv_set(api, zxv_string("preinitModule"), preinitModule);

  zx_value requestFormReset = zxv_import("./react.c", "react_reset_form");
  zxv_export("requestFormReset", requestFormReset);
  zxv_set(api, zxv_string("requestFormReset"), requestFormReset);

  zx_value useFormStatus = zxv_import("./react.c", "react_form_status");
  zxv_export("useFormStatus", useFormStatus);
  zxv_set(api, zxv_string("useFormStatus"), useFormStatus);

  zx_value batchedUpdates = zxv_bind(batched, zxv_undefined());
  zxv_export("unstable_batchedUpdates", batchedUpdates);
  zxv_set(api, zxv_string("unstable_batchedUpdates"), batchedUpdates);

  zx_value version = zxv_call0(zxv_import("./react.c", "react_dom_version"));
  zxv_export("version", version);
  zxv_set(api, zxv_string("version"), version);

  zx_value methods = zxv_object();
  zxv_set(methods, zxv_string("f"), flushSync);
  zxv_set(methods, zxv_string("r"), requestFormReset);
  zxv_set(methods, zxv_string("D"), prefetchDNS);
  zxv_set(methods, zxv_string("C"), adapt(preconnect, "crossOrigin", ""));
  zxv_set(methods, zxv_string("L"), adapt(preload, "as", ""));
  zxv_set(methods, zxv_string("m"), preloadModule);
  zxv_set(methods, zxv_string("X"), adapt(preinit, "", "script"));
  zxv_set(methods, zxv_string("S"), adapt(preinit, "precedence", "style"));
  zxv_set(methods, zxv_string("M"), preinitModule);
  zx_value internals =
      zxv_record("d", methods, "p", zxv_number(0), "findDOMNode", zxv_null());
  zxv_export("__DOM_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE", internals);
  zxv_set(api,
          zxv_string("__DOM_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE"),
          internals);

  zxv_export("default", api);
}
