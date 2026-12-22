#include <ziran_value.h>

/* Factories whose public call shape differs from react.c's: bound once so
   the named export and the namespace member are the same function. */
/* React.memo has an optional comparator; bound calls accept either arity. */
static zx_value memo_args(zx_value pure, zx_value args) {
  return zxv_call2(pure, zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)));
}

/* JSX passes one child value. Direct calls list any number of children. */
static zx_value rest_children(zx_value args) {
  double count = zxv_length(args);
  if (count <= 3) {
    return zxv_get(args, zxv_number(2));
  }
  zx_value children = zxv_array();
  for (double i = 2; i < count; i++) {
    zxv_append(children, zxv_get(args, zxv_number(i)));
  }
  return children;
}

static zx_value create_args(zx_value create, zx_value args) {
  return zxv_call3(create, zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)),
                   rest_children(args));
}

/* Missing overrides and children retain the original element's values. */
static zx_value clone_args(zx_value clone, zx_value args) {
  return zxv_call3(clone, zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)),
                   rest_children(args));
}

static void zx_module_init(void) {
  zxv_export("createElement",
             zxv_bind(create_args, zxv_import("./react.c", "react_element")));
  zxv_export("cloneElement",
             zxv_bind(clone_args, zxv_import("./react.c", "react_clone")));
  zxv_export("memo", zxv_bind(memo_args, zxv_import("./react.c", "react_pure")));
}
