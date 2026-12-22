#include <ziran_value.h>

/* The default export: one object holding every React member, built only
   when a program imports the namespace (import React from "react"). */
static void zx_module_init(void) {
  zx_value api = zxv_object();
  zxv_set(api, zxv_string("useState"), zxv_import("./react.c", "react_state"));
  zxv_set(api, zxv_string("useReducer"), zxv_import("./react.c", "react_reducer"));
  zxv_set(api, zxv_string("useMemo"), zxv_import("./react.c", "react_memo"));
  zxv_set(api, zxv_string("useCallback"), zxv_import("./react.c", "react_callback"));
  zxv_set(api, zxv_string("useRef"), zxv_import("./react.c", "react_ref"));
  zxv_set(api, zxv_string("useId"), zxv_import("./react.c", "react_id"));
  zxv_set(api, zxv_string("createRef"), zxv_import("./react.c", "react_create_ref"));
  zxv_set(api, zxv_string("createElement"), zxv_import("./binds.c", "createElement"));
  zxv_set(api, zxv_string("cloneElement"), zxv_import("./binds.c", "cloneElement"));
  zxv_set(api, zxv_string("isValidElement"), zxv_import("./react.c", "react_valid"));
  zxv_set(api, zxv_string("Fragment"), zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("memo"), zxv_import("./binds.c", "memo"));
  zxv_set(api, zxv_string("useEffect"), zxv_import("./react.c", "react_effect"));
  zxv_set(api, zxv_string("useLayoutEffect"), zxv_import("./react.c", "react_layout"));
  zxv_set(api, zxv_string("useInsertionEffect"),
          zxv_import("./react.c", "react_insert"));
  zxv_set(api, zxv_string("useEffectEvent"),
          zxv_import("./react.c", "react_effect_event"));
  zxv_set(api, zxv_string("useImperativeHandle"),
          zxv_import("./react.c", "react_imperative"));
  zxv_set(api, zxv_string("useSyncExternalStore"),
          zxv_import("./react.c", "react_store"));
  zxv_set(api, zxv_string("useDebugValue"), zxv_import("./react.c", "react_debug"));
  zxv_set(api, zxv_string("cache"), zxv_import("./react.c", "react_cache"));
  zxv_set(api, zxv_string("cacheSignal"),
          zxv_import("./react.c", "react_cache_signal"));
  zxv_set(api, zxv_string("StrictMode"), zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("Profiler"), zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("Children"), zxv_import("./values.c", "Children"));
  zxv_set(api, zxv_string("createContext"), zxv_import("./react.c", "react_context"));
  zxv_set(api, zxv_string("useContext"), zxv_import("./react.c", "react_read_context"));
  zxv_set(api, zxv_string("use"), zxv_import("./react.c", "react_use"));
  zxv_set(api, zxv_string("forwardRef"), zxv_import("./react.c", "react_forward"));
  zxv_set(api, zxv_string("Activity"), zxv_import("./values.c", "Activity"));
  zxv_set(api, zxv_string("ViewTransition"),
          zxv_import("./values.c", "ViewTransition"));
  zxv_set(api, zxv_string("startTransition"),
          zxv_import("./react.c", "react_start_transition"));
  zxv_set(api, zxv_string("addTransitionType"),
          zxv_import("./react.c", "react_add_transition_type"));
  zxv_set(api, zxv_string("useDeferredValue"),
          zxv_import("./react.c", "react_deferred"));
  zxv_set(api, zxv_string("useActionState"),
          zxv_import("./react.c", "react_action_state"));
  zxv_set(api, zxv_string("Component"), zxv_import("./values.c", "Component"));
  zxv_set(api, zxv_string("PureComponent"), zxv_import("./values.c", "PureComponent"));
  zxv_set(api, zxv_string("Suspense"), zxv_import("./values.c", "Suspense"));
  zxv_set(api, zxv_string("lazy"), zxv_import("./react.c", "react_lazy"));
  zxv_set(api, zxv_string("useTransition"),
          zxv_import("./react.c", "react_transition"));
  zxv_set(api, zxv_string("useOptimistic"),
          zxv_import("./react.c", "react_optimistic"));
  zxv_set(api, zxv_string("act"), zxv_import("./react.c", "react_act"));
  zxv_set(api, zxv_string("__COMPILER_RUNTIME"),
          zxv_import("./values.c", "__COMPILER_RUNTIME"));
  zxv_set(api, zxv_string("unstable_useCacheRefresh"),
          zxv_import("./react.c", "react_cache_refresh"));
  zxv_set(api, zxv_string("version"), zxv_import("./values.c", "version"));
  zxv_set(api,
          zxv_string("__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE"),
          zxv_import("./internals.c", "internals"));
  zxv_export("default", api);
}
