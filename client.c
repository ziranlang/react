#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source("import type { ReactNode } from \"./index\";",
                  "export type JSXRuntime = \"preserve\";",
                  "export type JSXEvent = {\n"
                  "  target: any;\n"
                  "  currentTarget: any;\n"
                  "  nativeEvent: any;\n"
                  "  type: string;\n"
                  "  defaultPrevented: boolean;\n"
                  "  preventDefault: () => void;\n"
                  "  stopPropagation: () => void;\n"
                  "  key: string;\n"
                  "  code: string;\n"
                  "  altKey: boolean;\n"
                  "  ctrlKey: boolean;\n"
                  "  metaKey: boolean;\n"
                  "  shiftKey: boolean;\n"
                  "  pointerType: string;\n"
                  "  button: number;\n"
                  "  clientX: number;\n"
                  "  clientY: number;\n"
                  "  dataTransfer: any;\n"
                  "};",
                  "export type Root = { render: (children: ReactNode) => void; "
                  "unmount: () => void };");
  zx_value api = zxv_object();

  zx_value createRoot = zxv_import("./react.c", "react_dom_root");
  zxv_export("createRoot", createRoot, "(container: object) => Root");
  zxv_set(api, zxv_string("createRoot"), createRoot);

  zx_value hydrateRoot = zxv_import("./react.c", "react_hydrate_root");
  zxv_export("hydrateRoot", hydrateRoot,
             "(container: object, children: ReactNode) => Root");
  zxv_set(api, zxv_string("hydrateRoot"), hydrateRoot);

  zxv_export("default", api,
             "{"
             "createRoot: typeof createRoot; hydrateRoot: typeof hydrateRoot; "
             "}");
}
