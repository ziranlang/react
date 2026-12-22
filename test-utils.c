#include <ziran_value.h>

static void zx_module_init(void) {
  zx_value api = zxv_object(), act = zxv_import("./react.c", "react_act");
  zxv_export("act", act);
  zxv_set(api, zxv_string("act"), act);
  zxv_export("default", api);
}
