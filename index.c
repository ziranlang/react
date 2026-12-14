#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source(
      "import type { Element } from \"ziran\";",
      "export type JSXNamespace = \"React\";",
      "export type ReactNode =\n"
      "  Element | string | number | boolean | null | undefined | readonly "
      "ReactNode[];",
      "export type CSSProperties = { [name: string]: string | number | undefined };",
      "export type FormEvent<T = any> = {\n"
      "  currentTarget: T;\n"
      "  target: any;\n"
      "  nativeEvent: any;\n"
      "  type: string;\n"
      "  preventDefault: () => void;\n"
      "  stopPropagation: () => void;\n"
      "  defaultPrevented: boolean;\n"
      "};",
      "export type JSXFormEvent = FormEvent;",
      "export type KeyboardEvent<T = any> = FormEvent<T> & {\n"
      "  key: string;\n"
      "  code: string;\n"
      "  altKey: boolean;\n"
      "  ctrlKey: boolean;\n"
      "  metaKey: boolean;\n"
      "  shiftKey: boolean;\n"
      "};",
      "type Dispatch = (action: any) => void;", "type State = [any, Dispatch];",
      "type Component = (props: any) => Element;",
      "type StateResult<T> = [T, (action: T | ((previous: T) => T)) => void];",
      "type Effect = (setup: () => void | (() => void), deps?: readonly unknown[]) => "
      "void;",
      "interface Context {\n"
      "  Provider: (props: { value: any; children: (() => Element)[] }) => Element;\n"
      "  Consumer: (props: { children: (value: any) => Element }) => Element;\n"
      "}",
      "interface ClassAdapter {\n"
      "  extend: (initialize: (instance: any) => void) => Component;\n"
      "}");
  zx_value api = zxv_object();

  zxv_export("createRoot", zxv_import("./react.c", "react_root"),
             "(render: () => Element) => () => Element");

  zxv_export("component", zxv_import("./react.c", "react_component"),
             "(render: Component) => Component");

  zx_value useState = zxv_import("./react.c", "react_state");
  zxv_export("useState", useState,
             "{ <T = any>(initial: T | (() => T)): StateResult<T>; <T = undefined>(): "
             "StateResult<T | undefined>; }");
  zxv_set(api, zxv_string("useState"), useState);

  zx_value useReducer = zxv_import("./react.c", "react_reducer");
  zxv_export("useReducer", useReducer,
             "( reducer: (state: any, action: any) => any, initial: any, init?: "
             "(value: any) => any ) => State");
  zxv_set(api, zxv_string("useReducer"), useReducer);

  zx_value useMemo = zxv_import("./react.c", "react_memo");
  zxv_export("useMemo", useMemo,
             "<T = any>( compute: () => T, deps: readonly unknown[] ) => T");
  zxv_set(api, zxv_string("useMemo"), useMemo);

  zx_value useCallback = zxv_import("./react.c", "react_callback");
  zxv_export("useCallback", useCallback,
             "<T = any>( callback: T, deps: readonly unknown[] ) => T");
  zxv_set(api, zxv_string("useCallback"), useCallback);

  zx_value useRef = zxv_import("./react.c", "react_ref");
  zxv_export("useRef", useRef, "<T = any>(initial: T | null) => { current: T }");
  zxv_set(api, zxv_string("useRef"), useRef);

  zx_value useId = zxv_import("./react.c", "react_id");
  zxv_export("useId", useId, "() => string");
  zxv_set(api, zxv_string("useId"), useId);

  zx_value createRef = zxv_import("./react.c", "react_create_ref");
  zxv_export("createRef", createRef, "() => { current: any }");
  zxv_set(api, zxv_string("createRef"), createRef);

  zx_value createElement = zxv_import("./react.c", "react_element");
  zxv_export("createElement", createElement,
             "( tag: string | Component, props: any, children?: unknown ) => Element");
  zxv_set(api, zxv_string("createElement"), createElement);

  zx_value cloneElement = zxv_import("./react.c", "react_clone");
  zxv_export("cloneElement", cloneElement,
             "( element: Element, props: any, children?: unknown ) => Element");
  zxv_set(api, zxv_string("cloneElement"), cloneElement);

  zx_value isValidElement = zxv_import("./react.c", "react_valid");
  zxv_export("isValidElement", isValidElement, "(node: unknown) => boolean");
  zxv_set(api, zxv_string("isValidElement"), isValidElement);

  zx_value Fragment = zxv_import("./react.c", "react_fragment");
  zxv_export("Fragment", Fragment,
             "(props: { key?: string | number | null; children: (() => Element)[]; }) "
             "=> Element");
  zxv_set(api, zxv_string("Fragment"), Fragment);

  zx_value memo = zxv_import("./react.c", "react_pure");
  zxv_export("memo", memo,
             "( render: Component, compare?: (previous: any, next: any) => boolean ) "
             "=> Component");
  zxv_set(api, zxv_string("memo"), memo);

  zx_value useEffect = zxv_import("./react.c", "react_effect");
  zxv_export("useEffect", useEffect, "Effect");
  zxv_set(api, zxv_string("useEffect"), useEffect);

  zx_value useLayoutEffect = zxv_import("./react.c", "react_layout");
  zxv_export("useLayoutEffect", useLayoutEffect, "Effect");
  zxv_set(api, zxv_string("useLayoutEffect"), useLayoutEffect);

  zx_value useInsertionEffect = zxv_import("./react.c", "react_insert");
  zxv_export("useInsertionEffect", useInsertionEffect, "Effect");
  zxv_set(api, zxv_string("useInsertionEffect"), useInsertionEffect);

  zx_value useEffectEvent = zxv_import("./react.c", "react_effect_event");
  zxv_export("useEffectEvent", useEffectEvent, "(handler: any) => any");
  zxv_set(api, zxv_string("useEffectEvent"), useEffectEvent);

  zx_value useImperativeHandle = zxv_import("./react.c", "react_imperative");
  zxv_export("useImperativeHandle", useImperativeHandle,
             "( ref: any, create: () => any, deps?: readonly unknown[] ) => void");
  zxv_set(api, zxv_string("useImperativeHandle"), useImperativeHandle);

  zx_value useSyncExternalStore = zxv_import("./react.c", "react_store");
  zxv_export(
      "useSyncExternalStore", useSyncExternalStore,
      "( subscribe: (update: () => void) => () => void, snapshot: () => any ) => any");
  zxv_set(api, zxv_string("useSyncExternalStore"), useSyncExternalStore);

  zx_value useDebugValue = zxv_import("./react.c", "react_debug");
  zxv_export("useDebugValue", useDebugValue,
             "( value: any, format?: (value: any) => unknown ) => void");
  zxv_set(api, zxv_string("useDebugValue"), useDebugValue);

  zx_value cache = zxv_import("./react.c", "react_cache");
  zxv_export("cache", cache, "(fn: any) => any");
  zxv_set(api, zxv_string("cache"), cache);

  zx_value cacheSignal = zxv_import("./react.c", "react_cache_signal");
  zxv_export("cacheSignal", cacheSignal, "() => null");
  zxv_set(api, zxv_string("cacheSignal"), cacheSignal);

  zx_value StrictMode = zxv_import("./react.c", "react_fragment");
  zxv_export("StrictMode", StrictMode, "(props: { children?: unknown }) => Element");
  zxv_set(api, zxv_string("StrictMode"), StrictMode);

  zx_value Profiler = zxv_import("./react.c", "react_fragment");
  zxv_export("Profiler", Profiler,
             "(props: { id: string; onRender: (...args: any[]) => void; children?: "
             "unknown; }) => Element");
  zxv_set(api, zxv_string("Profiler"), Profiler);

  zx_value Children = zxv_call0(zxv_import("./react.c", "react_children"));
  zxv_export(
      "Children", Children,
      "{ count: (children: unknown) => number; only: (child: unknown) => Element; "
      "toArray: (children: unknown) => any[]; forEach: (children: unknown, fn: (child: "
      "any, index: number) => void) => void; map: ( children: unknown, fn: (child: "
      "any, index: number) => any ) => any[] | null | undefined; }");
  zxv_set(api, zxv_string("Children"), Children);

  zx_value createContext = zxv_import("./react.c", "react_context");
  zxv_export("createContext", createContext, "(initial: any) => Context");
  zxv_set(api, zxv_string("createContext"), createContext);

  zx_value useContext = zxv_import("./react.c", "react_read_context");
  zxv_export("useContext", useContext, "(context: Context) => any");
  zxv_set(api, zxv_string("useContext"), useContext);

  zx_value use = zxv_import("./react.c", "react_use");
  zxv_export("use", use, "(resource: Context | Promise<any>) => any");
  zxv_set(api, zxv_string("use"), use);

  zx_value forwardRef = zxv_import("./react.c", "react_forward");
  zxv_export("forwardRef", forwardRef,
             "( render: (props: any, ref: any) => Element ) => Component");
  zxv_set(api, zxv_string("forwardRef"), forwardRef);

  zx_value Activity = zxv_call0(zxv_import("./react.c", "react_activity"));
  zxv_export("Activity", Activity,
             "(props: { mode?: \"hidden\" | \"visible\"; children: (() => Element)[]; "
             "}) => Element");
  zxv_set(api, zxv_string("Activity"), Activity);

  zx_value ViewTransition = zxv_call0(zxv_import("./react.c", "react_view_transition"));
  zxv_export("ViewTransition", ViewTransition,
             "(props: { name?: string; onUpdate?: (view: any, types: string[]) => "
             "void; children: (() => Element)[]; }) => Element");
  zxv_set(api, zxv_string("ViewTransition"), ViewTransition);

  zx_value startTransition = zxv_import("./react.c", "react_start_transition");
  zxv_export("startTransition", startTransition, "(action: () => void) => void");
  zxv_set(api, zxv_string("startTransition"), startTransition);

  zx_value addTransitionType = zxv_import("./react.c", "react_add_transition_type");
  zxv_export("addTransitionType", addTransitionType, "(name: string) => void");
  zxv_set(api, zxv_string("addTransitionType"), addTransitionType);

  zx_value useDeferredValue = zxv_import("./react.c", "react_deferred");
  zxv_export("useDeferredValue", useDeferredValue,
             "(value: any, initial?: any) => any");
  zxv_set(api, zxv_string("useDeferredValue"), useDeferredValue);

  zx_value useActionState = zxv_import("./react.c", "react_action_state");
  zxv_export("useActionState", useActionState,
             "( action: (previous: any, payload: any) => any, initial: any ) => [any, "
             "Dispatch, boolean]");
  zxv_set(api, zxv_string("useActionState"), useActionState);

  zx_value Component =
      zxv_call1(zxv_import("./react.c", "react_base_class"), zxv_boolean(0));
  zxv_export("Component", Component, "ClassAdapter");
  zxv_set(api, zxv_string("Component"), Component);

  zx_value PureComponent =
      zxv_call1(zxv_import("./react.c", "react_base_class"), zxv_boolean(1));
  zxv_export("PureComponent", PureComponent, "ClassAdapter");
  zxv_set(api, zxv_string("PureComponent"), PureComponent);

  zx_value Suspense = zxv_call0(zxv_import("./react.c", "react_suspense"));
  zxv_export(
      "Suspense", Suspense,
      "(props: { fallback?: unknown; children: (() => Element)[]; }) => Element");
  zxv_set(api, zxv_string("Suspense"), Suspense);

  zx_value lazy = zxv_import("./react.c", "react_lazy");
  zxv_export("lazy", lazy,
             "( loader: () => Promise<{ default: Component }> ) => Component");
  zxv_set(api, zxv_string("lazy"), lazy);

  zx_value useTransition = zxv_import("./react.c", "react_transition");
  zxv_export("useTransition", useTransition,
             "() => [ boolean, (action: () => void) => void ]");
  zxv_set(api, zxv_string("useTransition"), useTransition);

  zx_value useOptimistic = zxv_import("./react.c", "react_optimistic");
  zxv_export("useOptimistic", useOptimistic,
             "( initial: any, reducer?: (state: any, action: any) => any ) => State");
  zxv_set(api, zxv_string("useOptimistic"), useOptimistic);

  zxv_export("default", api,
             "{"
             "useState: typeof useState; "
             "useReducer: typeof useReducer; "
             "useMemo: typeof useMemo; "
             "useCallback: typeof useCallback; "
             "useRef: typeof useRef; "
             "useId: typeof useId; "
             "createRef: typeof createRef; "
             "createElement: typeof createElement; "
             "cloneElement: typeof cloneElement; "
             "isValidElement: typeof isValidElement; "
             "Fragment: typeof Fragment; "
             "memo: typeof memo; "
             "useEffect: typeof useEffect; "
             "useLayoutEffect: typeof useLayoutEffect; "
             "useInsertionEffect: typeof useInsertionEffect; "
             "useEffectEvent: typeof useEffectEvent; "
             "useImperativeHandle: typeof useImperativeHandle; "
             "useSyncExternalStore: typeof useSyncExternalStore; "
             "useDebugValue: typeof useDebugValue; "
             "cache: typeof cache; "
             "cacheSignal: typeof cacheSignal; "
             "StrictMode: typeof StrictMode; "
             "Profiler: typeof Profiler; "
             "Children: typeof Children; "
             "createContext: typeof createContext; "
             "useContext: typeof useContext; "
             "use: typeof use; "
             "forwardRef: typeof forwardRef; "
             "Activity: typeof Activity; "
             "ViewTransition: typeof ViewTransition; "
             "startTransition: typeof startTransition; "
             "addTransitionType: typeof addTransitionType; "
             "useDeferredValue: typeof useDeferredValue; "
             "useActionState: typeof useActionState; "
             "Component: typeof Component; "
             "PureComponent: typeof PureComponent; "
             "Suspense: typeof Suspense; "
             "lazy: typeof lazy; "
             "useTransition: typeof useTransition; "
             "useOptimistic: typeof useOptimistic; "
             "}");
}
