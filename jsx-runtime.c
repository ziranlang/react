#include <ziran_value.h>

/* Compiled JSX passes children in the properties and the key separately. */
static zx_value jsx(zx_value create, zx_value args) {
  zx_value config = zxv_get(args, zxv_number(1)), key = zxv_get(args, zxv_number(2));
  if (!zxv_equal(zxv_typeof(key), zxv_string("undefined"))) {
    zx_value props = zxv_object(), names = zxv_keys(config);
    for (double i = 0; i < zxv_length(names); i++) {
      zx_value name = zxv_get(names, zxv_number(i));
      zxv_set(props, name, zxv_get(config, name));
    }
    zxv_set(props, zxv_string("key"), zxv_to_string(key));
    config = props;
  }
  return zxv_call3(create, zxv_get(args, zxv_number(0)), config, zxv_undefined());
}

static void zx_module_init(void) {
  zx_value api = zxv_object();
  zx_value create = zxv_bind(jsx, zxv_import("./react.c", "react_element"));
  zxv_export("jsx", create);
  zxv_set(api, zxv_string("jsx"), create);
  zxv_export("jsxs", create);
  zxv_set(api, zxv_string("jsxs"), create);

  zxv_export("Fragment", zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("Fragment"), zxv_import("./react.c", "react_fragment"));

  zxv_export("default", api);
}
