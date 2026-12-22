#include <ziran_value.h>

/* Exports that React defines as built objects rather than functions. This
   module runs only when a program reads one of them. */
static void zx_module_init(void) {
  zxv_export("Children", zxv_call0(zxv_import("./react.c", "react_children")));
  zxv_export("Activity", zxv_call0(zxv_import("./react.c", "react_activity")));
  zxv_export("ViewTransition",
             zxv_call0(zxv_import("./react.c", "react_view_transition")));
  zxv_export("Component",
             zxv_call1(zxv_import("./react.c", "react_base_class"), zxv_boolean(0)));
  zxv_export("PureComponent",
             zxv_call1(zxv_import("./react.c", "react_base_class"), zxv_boolean(1)));
  zxv_export("Suspense", zxv_call0(zxv_import("./react.c", "react_suspense")));
  zxv_export("__COMPILER_RUNTIME",
             zxv_record("c", zxv_import("./react.c", "react_memo_cache")));
  zxv_export("version", zxv_call0(zxv_import("./react.c", "react_dom_version")));
}
