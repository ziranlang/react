#include <ziran_value.h>

/* The JSX contract the compiler reads from the view library: JSXNamespace
   qualifies React.* type names and JSXFormEvent makes intrinsic onSubmit
   and text onChange handlers receive the form event object instead of the
   bare value. C's own scalars carry the types: bare zx_value is any, char
   pointers are strings, _Bool is boolean; C has no word for the rest, so
   the line annotations stay empty and the shapes speak for themselves. */
typedef enum { React } JSXNamespace;

/* JSX must defer the subtree until the provider frame owns the render. */
typedef zx_value ContextChild(void);

typedef struct ContextProviderProps {
  zx_value value;
  ZX_ARRAY ContextChild *children;
} ContextProviderProps;

typedef struct Context {
  zx_value (*Provider)(ContextProviderProps props);
  zx_value (*Consumer)(zx_value props);
} Context;

extern Context createContext(zx_value initial);

/* The JSX caller must pass props to the component returned by each factory.
 * A boundary receives unevaluated children so it owns their hooks and keys. */
typedef zx_value FunctionComponent(zx_value props);
extern FunctionComponent *component(zx_value render);
extern FunctionComponent *forwardRef(zx_value render);
extern FunctionComponent *lazy(zx_value loader);

typedef struct FragmentProps {
  ZX_OPTIONAL zx_value key;
  ZX_ARRAY ContextChild *children;
} FragmentProps;

extern zx_value Fragment(FragmentProps props);
extern zx_value StrictMode(FragmentProps props);

typedef struct ActivityProps {
  ZX_OPTIONAL zx_value key;
  ZX_OPTIONAL const char *mode;
  ZX_ARRAY ContextChild *children;
} ActivityProps;

extern zx_value Activity(ActivityProps props);

typedef struct SuspenseProps {
  ZX_OPTIONAL zx_value key;
  ZX_OPTIONAL zx_value fallback;
  ZX_ARRAY ContextChild *children;
} SuspenseProps;

extern zx_value Suspense(SuspenseProps props);

typedef union ChildrenMap {
  zx_value items[1];
  ZX_NULL zx_value null_value;
  ZX_UNDEFINED zx_value undefined_value;
} ChildrenMap;

typedef struct ChildrenAPI {
  double (*count)(zx_value children);
  zx_value (*only)(zx_value children);
  ZX_ARRAY zx_value (*toArray)(zx_value children);
  void (*forEach)(zx_value children, void (*visit)(zx_value child, double index));
  ChildrenMap (*map)(zx_value children,
                     zx_value (*visit)(zx_value child, double index));
} ChildrenAPI;

extern const ChildrenAPI Children;

/* These are declaration shapes, not another hook implementation. Each
   exported signature binds HookValue independently; react.c owns execution. */
ZX_PARAMETER typedef struct HookValue {
  zx_value opaque;
} HookValue;

typedef union HookInitial {
  HookValue value;
  HookValue (*initializer)(void);
} HookInitial;

typedef union HookUpdate {
  HookValue value;
  HookValue (*updater)(HookValue previous);
} HookUpdate;

ZX_TUPLE typedef struct HookState {
  HookValue value;
  void (*set)(HookUpdate next);
} HookState;

typedef union HookRefValue {
  HookValue value;
  ZX_NULL zx_value null_value;
} HookRefValue;

typedef struct HookNullableRef {
  HookRefValue current;
} HookNullableRef;

typedef struct HookRef {
  HookValue current;
} HookRef;

typedef union HookUndefinedValue {
  HookValue value;
  ZX_UNDEFINED zx_value undefined_value;
} HookUndefinedValue;

typedef struct HookUndefinedRef {
  HookUndefinedValue current;
} HookUndefinedRef;

typedef union HookUndefinedUpdate {
  HookUndefinedValue value;
  HookUndefinedValue (*updater)(HookUndefinedValue previous);
} HookUndefinedUpdate;

ZX_TUPLE typedef struct HookUndefinedState {
  HookUndefinedValue value;
  void (*set)(HookUndefinedUpdate next);
} HookUndefinedState;

ZX_OVERLOAD typedef union HookStateOverloads {
  HookState (*present)(HookInitial initial);
  HookUndefinedState (*undefined)(void);
} HookStateOverloads;

extern HookStateOverloads useState;

ZX_OVERLOAD typedef union HookRefOverloads {
  HookRef (*present)(HookValue initial);
  HookNullableRef (*nullable)(HookRefValue initial);
  HookUndefinedRef (*undefined)(HookUndefinedValue initial);
} HookRefOverloads;

extern HookRefOverloads useRef;
// clang-format off
extern HookValue useMemo(HookValue (*factory)(void),
                         ZX_OPTIONAL ZX_ARRAY zx_value dependencies);
extern HookValue useCallback(HookValue callback,
                             ZX_OPTIONAL ZX_ARRAY zx_value dependencies);
// clang-format on
/* ZX_OPTIONAL applies to the first parameter on its source line. */
// clang-format off
extern zx_value useReducer(zx_value reducer, zx_value initialArg,
                           ZX_OPTIONAL zx_value init);
extern zx_value useDeferredValue(zx_value value,
                                 ZX_OPTIONAL zx_value initialValue);
extern void useDebugValue(zx_value value,
                          ZX_OPTIONAL zx_value format);
extern void useEffect(zx_value setup,
                      ZX_OPTIONAL zx_value deps);
extern void useLayoutEffect(zx_value setup,
                            ZX_OPTIONAL zx_value deps);
extern void useInsertionEffect(zx_value setup,
                               ZX_OPTIONAL zx_value deps);
extern void useImperativeHandle(zx_value ref, zx_value create,
                                ZX_OPTIONAL zx_value deps);
// clang-format on

typedef struct FormEvent {
  zx_value currentTarget;
  zx_value target;
  zx_value nativeEvent;
  const char *type;
  void (*preventDefault)(void);
  void (*stopPropagation)(void);
  void (*submitted)(void);
  _Bool defaultPrevented;
} FormEvent;

typedef FormEvent JSXFormEvent;

/* Anything a component can render. */
ZX_ANY typedef zx_value ReactNode;

/* Every export re-exports one sibling value without running code, so a
   program links only the hooks, values and namespace it reads. */
static void zx_module_init(void) {
  zxv_type_source(
      "export type CSSProperties = { [name: string]: string | number | undefined };\n"
      "export interface KeyboardEvent { currentTarget: any; target: any; "
      "nativeEvent: any; type: string; preventDefault: () => void; stopPropagation: "
      "() => void; defaultPrevented: boolean; key: string; code: string; altKey: "
      "boolean; ctrlKey: boolean; metaKey: boolean; shiftKey: boolean; }\n"
      "export declare const createElement: (type: any, props?: any, ...children: "
      "any[]) => any;\n"
      "export declare const cloneElement: (element: any, props?: any, ...children: "
      "any[]) => any;\n"
      "export declare const isValidElement: (node: any) => boolean;\n"
      "export declare function createContext<T = any>(value: any): { Provider: "
      "(props: { value: T; children: (() => any)[] | {} | null }) => any; Consumer: "
      "(props: { "
      "children: (value: T) => any }) => any };\n"
      "export declare function forwardRef<T = any, P = any>(render: (props: P, ref: "
      "any) => any): FunctionComponent;\n"
      "export declare function memo<P = any>(render: (props: P) => any, compare?: "
      "(previous: P, next: P) => boolean): any;\n"
      "export declare const createRef: () => { current: any };\n"
      "export declare const useId: () => string;\n"
      "export declare function useContext<T>(context: { Provider: (props: { value: "
      "T; children: (() => any)[] | {} | null }) => any; Consumer: (props: { "
      "children: (value: "
      "T) => any }) => any }): T;\n"
      "export declare function useReducer(reducer: (state: any, action: any) => "
      "any, initial: any, init?: (value: any) => any): [any, (action?: any) => "
      "void];\n"
      "export declare function useTransition(): [boolean, (action: () => any) => "
      "void];\n"
      "export declare function useOptimistic(value: any, reduce?: (state: any, "
      "action: any) => any): [any, (action: any) => void];\n"
      "export declare function useActionState(action: (state: any, payload: any) => "
      "any, initial: any, permalink?: string): [any, (payload?: any) => void, "
      "boolean];\n"
      "export declare const use: (resource: any) => any;\n"
      "export declare const useEffectEvent: (handler: any) => any;\n"
      "export declare function useSyncExternalStore<T = any>(subscribe: (update: () "
      "=> void) => any, snapshot: () => any, serverSnapshot?: () => any): T;\n"
      "export declare const cache: (fn: any) => any;\n"
      "export declare const cacheSignal: () => any;\n"
      "export declare const startTransition: (action: () => any) => void;\n"
      "export declare const addTransitionType: (type: string) => void;\n");
  zxv_declared_public();
  zxv_export("createRoot", zxv_import("./react.c", "react_root"));
  zxv_export("component", zxv_import("./react.c", "react_component"));
  zxv_export("useState", zxv_import("./react.c", "react_state"));
  zxv_export("useReducer", zxv_import("./react.c", "react_reducer"));
  zxv_export("useMemo", zxv_import("./react.c", "react_memo"));
  zxv_export("useCallback", zxv_import("./react.c", "react_callback"));
  zxv_export("useRef", zxv_import("./react.c", "react_ref"));
  zxv_export("useId", zxv_import("./react.c", "react_id"));
  zxv_export("createRef", zxv_import("./react.c", "react_create_ref"));
  zxv_export("createElement", zxv_import("./binds.c", "createElement"));
  zxv_export("cloneElement", zxv_import("./binds.c", "cloneElement"));
  zxv_export("isValidElement", zxv_import("./react.c", "react_valid"));
  zxv_export("Fragment", zxv_import("./react.c", "react_fragment"));
  zxv_export("memo", zxv_import("./binds.c", "memo"));
  zxv_export("useEffect", zxv_import("./react.c", "react_effect"));
  zxv_export("useLayoutEffect", zxv_import("./react.c", "react_layout"));
  zxv_export("useInsertionEffect", zxv_import("./react.c", "react_insert"));
  zxv_export("useEffectEvent", zxv_import("./react.c", "react_effect_event"));
  zxv_export("useImperativeHandle", zxv_import("./react.c", "react_imperative"));
  zxv_export("useSyncExternalStore", zxv_import("./react.c", "react_store"));
  zxv_export("useDebugValue", zxv_import("./react.c", "react_debug"));
  zxv_export("cache", zxv_import("./react.c", "react_cache"));
  zxv_export("cacheSignal", zxv_import("./react.c", "react_cache_signal"));
  zxv_export("StrictMode", zxv_import("./react.c", "react_fragment"));
  zxv_export("Profiler", zxv_import("./react.c", "react_fragment"));
  zxv_export("Children", zxv_import("./values.c", "Children"));
  zxv_export("createContext", zxv_import("./react.c", "react_context"));
  zxv_export("useContext", zxv_import("./react.c", "react_read_context"));
  zxv_export("use", zxv_import("./react.c", "react_use"));
  zxv_export("forwardRef", zxv_import("./react.c", "react_forward"));
  zxv_export("Activity", zxv_import("./values.c", "Activity"));
  zxv_export("ViewTransition", zxv_import("./values.c", "ViewTransition"));
  zxv_export("startTransition", zxv_import("./react.c", "react_start_transition"));
  zxv_export("addTransitionType", zxv_import("./react.c", "react_add_transition_type"));
  zxv_export("useDeferredValue", zxv_import("./react.c", "react_deferred"));
  zxv_export("useActionState", zxv_import("./react.c", "react_action_state"));
  zxv_export("Component", zxv_import("./values.c", "Component"));
  zxv_export("PureComponent", zxv_import("./values.c", "PureComponent"));
  zxv_export("Suspense", zxv_import("./values.c", "Suspense"));
  zxv_export("lazy", zxv_import("./react.c", "react_lazy"));
  zxv_export("useTransition", zxv_import("./react.c", "react_transition"));
  zxv_export("useOptimistic", zxv_import("./react.c", "react_optimistic"));
  zxv_export("act", zxv_import("./react.c", "react_act"));
  zxv_export("__COMPILER_RUNTIME", zxv_import("./values.c", "__COMPILER_RUNTIME"));
  zxv_export("unstable_useCacheRefresh",
             zxv_import("./react.c", "react_cache_refresh"));
  zxv_export("version", zxv_import("./values.c", "version"));
  zxv_export("__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE",
             zxv_import("./internals.c", "internals"));
  zxv_export("default", zxv_import("./namespace.c", "default"));
}
