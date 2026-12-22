#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source(
      "export type JSXRuntime = \"preserve\";\n"
      "export type JSXEvent = { target: any; currentTarget: any; nativeEvent: any; "
      "type: string; defaultPrevented: boolean; preventDefault: () => void; "
      "stopPropagation: () => void; key: string; code: string; altKey: boolean; "
      "ctrlKey: boolean; metaKey: boolean; shiftKey: boolean; pointerType: string; "
      "button: number; clientX: number; clientY: number; dataTransfer: any; };\n"
      "export type Root = { render: (children: any) => void; unmount: () => void };\n"
      "export declare const createRoot: (container: any, options?: any) => Root;\n"
      "export declare const hydrateRoot: (container: any, children: any, options?: "
      "any) => Root;\n");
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
