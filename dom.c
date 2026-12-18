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
  zx_value api = zxv_object();

  zx_value createPortal = zxv_import("./react.c", "react_portal");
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

  zxv_export("default", api);
}
