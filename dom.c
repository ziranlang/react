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

static void zx_module_init(void) {
  zxv_type_source(
      "import type { Element } from \"ziran\";",
      "import type { ReactNode } from \"./index\";",
      "export interface ResourceOptions { as?: string; crossOrigin?: string; "
      "integrity?: string; nonce?: string; fetchPriority?: string; precedence?: "
      "string; type?: string; media?: string; referrerPolicy?: string; imageSrcSet?: "
      "string; imageSizes?: string; }",
      "export interface FormData { get(name: string): string | object | null; "
      "getAll(name: string): (string | object)[]; has(name: string): boolean; "
      "append(name: string, value: string | object): void; set(name: string, value: "
      "string | object): void; delete(name: string): void; }",
      "export type FormStatus = { pending: false; data: null; method: null; action: "
      "null } | { pending: true; data: FormData; method: string; action: (data: "
      "FormData) => unknown };");
  zx_value api = zxv_object();

  zx_value createPortal = zxv_import("./react.c", "react_portal");
  zxv_export("createPortal", createPortal,
             "( children: ReactNode, container: object, key?: string | number | null ) "
             "=> Element");
  zxv_set(api, zxv_string("createPortal"), createPortal);

  zx_value flushSync = zxv_import("./react.c", "react_flush_sync");
  zxv_export("flushSync", flushSync, "<T>(callback: () => T) => T");
  zxv_set(api, zxv_string("flushSync"), flushSync);

  zx_value useFormState = zxv_import("./index.c", "useActionState");
  zxv_export("useFormState", useFormState,
             "(action: (previous: any, payload: any) => any, initial: any) => [any, "
             "(action: any) => void, boolean]");
  zxv_set(api, zxv_string("useFormState"), useFormState);

  zx_value browser =
      zxv_bind(optional_reason, zxv_import("./react.c", "react_browser"));
  zxv_export("browser", browser,
             "(reason?: unknown) => { $$typeof: symbol; _reason: unknown }");
  zxv_set(api, zxv_string("browser"), browser);

  zx_value preconnect =
      zxv_bind(optional_options, zxv_import("./react.c", "react_preconnect"));
  zxv_export("preconnect", preconnect,
             "(href: string, options?: { crossOrigin?: string }) => void");
  zxv_set(api, zxv_string("preconnect"), preconnect);

  zx_value prefetchDNS = zxv_import("./react.c", "react_prefetch_dns");
  zxv_export("prefetchDNS", prefetchDNS, "(href: string) => void");
  zxv_set(api, zxv_string("prefetchDNS"), prefetchDNS);

  zx_value preload = zxv_import("./react.c", "react_preload");
  zxv_export("preload", preload,
             "(href: string, options: ResourceOptions & { as: string }) => void");
  zxv_set(api, zxv_string("preload"), preload);

  zx_value preloadModule =
      zxv_bind(optional_options, zxv_import("./react.c", "react_preload_module"));
  zxv_export("preloadModule", preloadModule,
             "(href: string, options?: ResourceOptions) => void");
  zxv_set(api, zxv_string("preloadModule"), preloadModule);

  zx_value preinit = zxv_import("./react.c", "react_preinit");
  zxv_export("preinit", preinit,
             "(href: string, options: ResourceOptions & { as: \"script\" | \"style\" "
             "}) => void");
  zxv_set(api, zxv_string("preinit"), preinit);

  zx_value preinitModule =
      zxv_bind(optional_options, zxv_import("./react.c", "react_preinit_module"));
  zxv_export("preinitModule", preinitModule,
             "(href: string, options?: ResourceOptions) => void");
  zxv_set(api, zxv_string("preinitModule"), preinitModule);

  zx_value requestFormReset = zxv_import("./react.c", "react_reset_form");
  zxv_export("requestFormReset", requestFormReset, "(form: object) => void");
  zxv_set(api, zxv_string("requestFormReset"), requestFormReset);

  zx_value useFormStatus = zxv_import("./react.c", "react_form_status");
  zxv_export("useFormStatus", useFormStatus, "() => FormStatus");
  zxv_set(api, zxv_string("useFormStatus"), useFormStatus);

  zxv_export("default", api,
             "{"
             "browser: typeof browser; "
             "preconnect: typeof preconnect; "
             "prefetchDNS: typeof prefetchDNS; "
             "preload: typeof preload; "
             "preloadModule: typeof preloadModule; "
             "preinit: typeof preinit; "
             "preinitModule: typeof preinitModule; "
             "requestFormReset: typeof requestFormReset; "
             "useFormStatus: typeof useFormStatus; "
             "useFormState: typeof useFormState; "
             "flushSync: typeof flushSync; "
             "createPortal: typeof createPortal; "
             "}");
}
