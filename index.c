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

extern HookState useState(ZX_OPTIONAL HookInitial initial);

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
  zxv_declared_public();
  zx_value api = zxv_object();

  zxv_export("createRoot", zxv_import("./react.c", "react_root"));

  zxv_export("component", zxv_import("./react.c", "react_component"));

  zx_value useState = zxv_import("./react.c", "react_state");
  zxv_export("useState", useState);
  zxv_set(api, zxv_string("useState"), useState);

  zx_value useReducer = zxv_import("./react.c", "react_reducer");
  zxv_export("useReducer", useReducer);
  zxv_set(api, zxv_string("useReducer"), useReducer);

  zx_value useMemo = zxv_import("./react.c", "react_memo");
  zxv_export("useMemo", useMemo);
  zxv_set(api, zxv_string("useMemo"), useMemo);

  zx_value useCallback = zxv_import("./react.c", "react_callback");
  zxv_export("useCallback", useCallback);
  zxv_set(api, zxv_string("useCallback"), useCallback);

  zx_value useRef = zxv_import("./react.c", "react_ref");
  zxv_export("useRef", useRef);
  zxv_set(api, zxv_string("useRef"), useRef);

  zx_value useId = zxv_import("./react.c", "react_id");
  zxv_export("useId", useId);
  zxv_set(api, zxv_string("useId"), useId);

  zx_value createRef = zxv_import("./react.c", "react_create_ref");
  zxv_export("createRef", createRef);
  zxv_set(api, zxv_string("createRef"), createRef);

  zx_value createElement =
      zxv_bind(create_args, zxv_import("./react.c", "react_element"));
  zxv_export("createElement", createElement);
  zxv_set(api, zxv_string("createElement"), createElement);

  zx_value cloneElement = zxv_bind(clone_args, zxv_import("./react.c", "react_clone"));
  zxv_export("cloneElement", cloneElement);
  zxv_set(api, zxv_string("cloneElement"), cloneElement);

  zx_value isValidElement = zxv_import("./react.c", "react_valid");
  zxv_export("isValidElement", isValidElement);
  zxv_set(api, zxv_string("isValidElement"), isValidElement);

  zx_value Fragment = zxv_import("./react.c", "react_fragment");
  /* Export through the import call itself so the component's public type
     is the sibling function's, not the erased local variable's. */
  zxv_export("Fragment", zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("Fragment"), Fragment);

  zx_value memo = zxv_bind(memo_args, zxv_import("./react.c", "react_pure"));
  zxv_export("memo", memo);
  zxv_set(api, zxv_string("memo"), memo);

  zx_value useEffect = zxv_import("./react.c", "react_effect");
  zxv_export("useEffect", useEffect);
  zxv_set(api, zxv_string("useEffect"), useEffect);

  zx_value useLayoutEffect = zxv_import("./react.c", "react_layout");
  zxv_export("useLayoutEffect", useLayoutEffect);
  zxv_set(api, zxv_string("useLayoutEffect"), useLayoutEffect);

  zx_value useInsertionEffect = zxv_import("./react.c", "react_insert");
  zxv_export("useInsertionEffect", useInsertionEffect);
  zxv_set(api, zxv_string("useInsertionEffect"), useInsertionEffect);

  zx_value useEffectEvent = zxv_import("./react.c", "react_effect_event");
  zxv_export("useEffectEvent", useEffectEvent);
  zxv_set(api, zxv_string("useEffectEvent"), useEffectEvent);

  zx_value useImperativeHandle = zxv_import("./react.c", "react_imperative");
  zxv_export("useImperativeHandle", useImperativeHandle);
  zxv_set(api, zxv_string("useImperativeHandle"), useImperativeHandle);

  zx_value useSyncExternalStore = zxv_import("./react.c", "react_store");
  zxv_export("useSyncExternalStore", useSyncExternalStore);
  zxv_set(api, zxv_string("useSyncExternalStore"), useSyncExternalStore);

  zx_value useDebugValue = zxv_import("./react.c", "react_debug");
  zxv_export("useDebugValue", useDebugValue);
  zxv_set(api, zxv_string("useDebugValue"), useDebugValue);

  zx_value cache = zxv_import("./react.c", "react_cache");
  zxv_export("cache", cache);
  zxv_set(api, zxv_string("cache"), cache);

  zx_value cacheSignal = zxv_import("./react.c", "react_cache_signal");
  zxv_export("cacheSignal", cacheSignal);
  zxv_set(api, zxv_string("cacheSignal"), cacheSignal);

  zx_value StrictMode = zxv_import("./react.c", "react_fragment");
  zxv_export("StrictMode", zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("StrictMode"), StrictMode);

  zx_value Profiler = zxv_import("./react.c", "react_fragment");
  zxv_export("Profiler", zxv_import("./react.c", "react_fragment"));
  zxv_set(api, zxv_string("Profiler"), Profiler);

  zx_value Children = zxv_call0(zxv_import("./react.c", "react_children"));
  zxv_export("Children", Children);
  zxv_set(api, zxv_string("Children"), Children);

  zx_value createContext = zxv_import("./react.c", "react_context");
  zxv_export("createContext", createContext);
  zxv_set(api, zxv_string("createContext"), createContext);

  zx_value useContext = zxv_import("./react.c", "react_read_context");
  zxv_export("useContext", useContext);
  zxv_set(api, zxv_string("useContext"), useContext);

  zx_value use = zxv_import("./react.c", "react_use");
  zxv_export("use", use);
  zxv_set(api, zxv_string("use"), use);

  zx_value forwardRef = zxv_import("./react.c", "react_forward");
  zxv_export("forwardRef", forwardRef);
  zxv_set(api, zxv_string("forwardRef"), forwardRef);

  zx_value Activity = zxv_call0(zxv_import("./react.c", "react_activity"));
  zxv_export("Activity", Activity);
  zxv_set(api, zxv_string("Activity"), Activity);

  zx_value ViewTransition = zxv_call0(zxv_import("./react.c", "react_view_transition"));
  zxv_export("ViewTransition", ViewTransition);
  zxv_set(api, zxv_string("ViewTransition"), ViewTransition);

  zx_value startTransition = zxv_import("./react.c", "react_start_transition");
  zxv_export("startTransition", startTransition);
  zxv_set(api, zxv_string("startTransition"), startTransition);

  zx_value addTransitionType = zxv_import("./react.c", "react_add_transition_type");
  zxv_export("addTransitionType", addTransitionType);
  zxv_set(api, zxv_string("addTransitionType"), addTransitionType);

  zx_value useDeferredValue = zxv_import("./react.c", "react_deferred");
  zxv_export("useDeferredValue", useDeferredValue);
  zxv_set(api, zxv_string("useDeferredValue"), useDeferredValue);

  zx_value useActionState = zxv_import("./react.c", "react_action_state");
  zxv_export("useActionState", useActionState);
  zxv_set(api, zxv_string("useActionState"), useActionState);

  zx_value Component =
      zxv_call1(zxv_import("./react.c", "react_base_class"), zxv_boolean(0));
  zxv_export("Component", Component);
  zxv_set(api, zxv_string("Component"), Component);

  zx_value PureComponent =
      zxv_call1(zxv_import("./react.c", "react_base_class"), zxv_boolean(1));
  zxv_export("PureComponent", PureComponent);
  zxv_set(api, zxv_string("PureComponent"), PureComponent);

  zx_value Suspense = zxv_call0(zxv_import("./react.c", "react_suspense"));
  zxv_export("Suspense", Suspense);
  zxv_set(api, zxv_string("Suspense"), Suspense);

  zx_value lazy = zxv_import("./react.c", "react_lazy");
  zxv_export("lazy", lazy);
  zxv_set(api, zxv_string("lazy"), lazy);

  zx_value useTransition = zxv_import("./react.c", "react_transition");
  zxv_export("useTransition", useTransition);
  zxv_set(api, zxv_string("useTransition"), useTransition);

  zx_value useOptimistic = zxv_import("./react.c", "react_optimistic");
  zxv_export("useOptimistic", useOptimistic);
  zxv_set(api, zxv_string("useOptimistic"), useOptimistic);

  zx_value act = zxv_import("./react.c", "react_act");
  zxv_export("act", act);
  zxv_set(api, zxv_string("act"), act);

  zx_value memoCache = zxv_import("./react.c", "react_memo_cache");
  zx_value compiler = zxv_record("c", memoCache);
  zxv_export("__COMPILER_RUNTIME", compiler);
  zxv_set(api, zxv_string("__COMPILER_RUNTIME"), compiler);

  zx_value cacheRefresh = zxv_import("./react.c", "react_cache_refresh");
  zxv_export("unstable_useCacheRefresh", cacheRefresh);
  zxv_set(api, zxv_string("unstable_useCacheRefresh"), cacheRefresh);

  zx_value version = zxv_call0(zxv_import("./react.c", "react_dom_version"));
  zxv_export("version", version);
  zxv_set(api, zxv_string("version"), version);

  /* The object that React packages read as the current dispatcher. */
  const char *hooks[] = {
      "use",           "useActionState",       "useCallback",        "useContext",
      "useDebugValue", "useDeferredValue",     "useEffect",          "useEffectEvent",
      "useId",         "useImperativeHandle",  "useInsertionEffect", "useLayoutEffect",
      "useMemo",       "useOptimistic",        "useReducer",         "useRef",
      "useState",      "useSyncExternalStore", "useTransition"};
  zx_value dispatcher = zxv_object();
  for (unsigned i = 0; i < sizeof hooks / sizeof *hooks; i++) {
    zxv_set(dispatcher, zxv_string(hooks[i]), zxv_get(api, zxv_string(hooks[i])));
  }
  zxv_set(dispatcher, zxv_string("useMemoCache"), memoCache);
  zxv_set(dispatcher, zxv_string("useCacheRefresh"), cacheRefresh);
  zx_value internals =
      zxv_call1(zxv_import("./react.c", "react_internals"), dispatcher);
  zxv_export("__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE",
             internals);
  zxv_set(api,
          zxv_string("__CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE"),
          internals);

  zxv_export("default", api);
}
