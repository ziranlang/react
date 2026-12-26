/* Keep this beside native.c so its relative ZX imports resolve unchanged.
 * Select Android field styling after initializing the real desktop services. */
#define react_resource test_resource
#define react_android_sync test_android_sync
#define zx_module_init native_init
#include "native.c"
#undef zx_module_init

static void zx_module_init(void) {
  android_host = zxv_boolean(1);
  state_hook = zxv_import("./react.c", "react_state");
  gesture_ref = zxv_import("./react.c", "react_ref");
  system_effect = zxv_import("./react.c", "react_effect");
  zxv_export("AndroidField", zxv_callback(text_input));
}
