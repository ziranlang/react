#include <ziran_value.h>

static void zx_module_init(void) {
  zx_value api = zxv_object(), c = zxv_import("./react.c", "react_memo_cache");
  zxv_export("c", c);
  zxv_set(api, zxv_string("c"), c);
  zxv_export("default", api);
}
