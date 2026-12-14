#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source("import type { Element } from \"ziran\";",
                  "import type { ReactNode } from \"./index\";");
  zx_value api = zxv_object();

  zx_value createPortal = zxv_import("./react.c", "react_portal");
  zxv_export("createPortal", createPortal,
             "( children: ReactNode, container: object, key?: string | number | null ) "
             "=> Element");
  zxv_set(api, zxv_string("createPortal"), createPortal);

  zx_value flushSync = zxv_import("./react.c", "react_flush_sync");
  zxv_export("flushSync", flushSync, "<T>(callback: () => T) => T");
  zxv_set(api, zxv_string("flushSync"), flushSync);

  zx_value useFormState = zxv_import("./index.c", "useActionState");
  zxv_export("useFormState", useFormState,
             "(action: (previous: any, payload: any) => any, initial: any) => [any, "
             "(action: any) => void, boolean]");
  zxv_set(api, zxv_string("useFormState"), useFormState);

  zxv_export("default", api,
             "{"
             "useFormState: typeof useFormState; "
             "flushSync: typeof flushSync; "
             "createPortal: typeof createPortal; "
             "}");
}
