#include <ziran_value.h>

static void zx_module_init(void) {
  zx_value api = zxv_object();

  zx_value createRoot = zxv_import("./react.c", "react_dom_root");
  zxv_export("createRoot", createRoot);
  zxv_set(api, zxv_string("createRoot"), createRoot);

  zx_value hydrateRoot = zxv_import("./react.c", "react_hydrate_root");
  zxv_export("hydrateRoot", hydrateRoot);
  zxv_set(api, zxv_string("hydrateRoot"), hydrateRoot);

  zx_value version = zxv_call0(zxv_import("./react.c", "react_dom_version"));
  zxv_export("version", version);
  zxv_set(api, zxv_string("version"), version);

  zxv_export("default", api);
}
