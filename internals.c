#include <ziran_value.h>

/* The object that React packages read as the current dispatcher. */
static void zx_module_init(void) {
  zx_value dispatcher = zxv_object();
  zxv_set(dispatcher, zxv_string("use"), zxv_import("./react.c", "react_use"));
  zxv_set(dispatcher, zxv_string("useActionState"),
          zxv_import("./react.c", "react_action_state"));
  zxv_set(dispatcher, zxv_string("useCallback"),
          zxv_import("./react.c", "react_callback"));
  zxv_set(dispatcher, zxv_string("useContext"),
          zxv_import("./react.c", "react_read_context"));
  zxv_set(dispatcher, zxv_string("useDebugValue"),
          zxv_import("./react.c", "react_debug"));
  zxv_set(dispatcher, zxv_string("useDeferredValue"),
          zxv_import("./react.c", "react_deferred"));
  zxv_set(dispatcher, zxv_string("useEffect"), zxv_import("./react.c", "react_effect"));
  zxv_set(dispatcher, zxv_string("useEffectEvent"),
          zxv_import("./react.c", "react_effect_event"));
  zxv_set(dispatcher, zxv_string("useId"), zxv_import("./react.c", "react_id"));
  zxv_set(dispatcher, zxv_string("useImperativeHandle"),
          zxv_import("./react.c", "react_imperative"));
  zxv_set(dispatcher, zxv_string("useInsertionEffect"),
          zxv_import("./react.c", "react_insert"));
  zxv_set(dispatcher, zxv_string("useLayoutEffect"),
          zxv_import("./react.c", "react_layout"));
  zxv_set(dispatcher, zxv_string("useMemo"), zxv_import("./react.c", "react_memo"));
  zxv_set(dispatcher, zxv_string("useOptimistic"),
          zxv_import("./react.c", "react_optimistic"));
  zxv_set(dispatcher, zxv_string("useReducer"),
          zxv_import("./react.c", "react_reducer"));
  zxv_set(dispatcher, zxv_string("useRef"), zxv_import("./react.c", "react_ref"));
  zxv_set(dispatcher, zxv_string("useState"), zxv_import("./react.c", "react_state"));
  zxv_set(dispatcher, zxv_string("useSyncExternalStore"),
          zxv_import("./react.c", "react_store"));
  zxv_set(dispatcher, zxv_string("useTransition"),
          zxv_import("./react.c", "react_transition"));
  zxv_set(dispatcher, zxv_string("useMemoCache"),
          zxv_import("./react.c", "react_memo_cache"));
  zxv_set(dispatcher, zxv_string("useCacheRefresh"),
          zxv_import("./react.c", "react_cache_refresh"));
  zxv_export("internals",
             zxv_call1(zxv_import("./react.c", "react_internals"), dispatcher));
}
