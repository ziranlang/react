// Generated from the ZX01 image descriptor table.
export type FunctionComponent = (arg0: any) => any;

export interface SuspenseProps {
  key?: any;
  fallback?: any;
  children: ContextChild[];
}

export type ContextChild = () => any;

export interface ActivityProps {
  key?: any;
  mode?: string;
  children: ContextChild[];
}

export interface Context {
  Provider: (arg0: ContextProviderProps) => any;
  Consumer: (arg0: any) => any;
}

export interface ContextProviderProps {
  value: any;
  children: ContextChild[];
}

export interface ChildrenAPI {
  count: (arg0: any) => number;
  only: (arg0: any) => any;
  toArray: (arg0: any) => any[];
  forEach: (arg0: any, arg1: (arg0: any, arg1: number) => void) => void;
  map: (arg0: any, arg1: (arg0: any, arg1: number) => any) => ChildrenMap;
}

export type ChildrenMap = any[] | null | undefined;

export interface FragmentProps {
  key?: any;
  children: ContextChild[];
}

export type JSXNamespace = "React";

export interface FormEvent {
  currentTarget: any;
  target: any;
  nativeEvent: any;
  type: string;
  preventDefault: () => void;
  stopPropagation: () => void;
  submitted: () => void;
  defaultPrevented: boolean;
}

export type JSXFormEvent = FormEvent;
export type ReactNode = any;
declare const _kw_default: any;
export { _kw_default as default };
export declare const __CLIENT_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE: any;
export declare const version: any;

export declare function unstable_useCacheRefresh(): any;

export declare const __COMPILER_RUNTIME: { c: (arg0: any) => any };

export declare function act(arg0: any): any;

export declare function useOptimistic(arg0: any, arg1: any): any;

export declare function useTransition(): any;

export declare function lazy(arg0: any): FunctionComponent;

export declare function Suspense(arg0: SuspenseProps): any;

export declare const PureComponent: any;
export declare const Component: any;

export declare function useActionState(arg0: any, arg1: any): any;

export declare function useDeferredValue(arg0: any, arg1?: any): any;

export declare function addTransitionType(arg0: any): unknown;

export declare function startTransition(arg0: any): unknown;

export declare const ViewTransition: any;

export declare function Activity(arg0: ActivityProps): any;

export declare function forwardRef(arg0: any): FunctionComponent;

export declare function use(arg0: any): any;

export declare function useContext(arg0: any): any;

export declare function createContext(arg0: any): Context;

export declare const Children: ChildrenAPI;

export declare function Profiler(arg0: any): any;

export declare function StrictMode(arg0: FragmentProps): any;

export declare function cacheSignal(): any;

export declare function cache(arg0: any): any;

export declare function useDebugValue(arg0: any, arg1?: any): void;

export declare function useSyncExternalStore(arg0: any, arg1: any): any;

export declare function useImperativeHandle(arg0: any, arg1: any, arg2?: any): void;

export declare function useEffectEvent(arg0: any): any;

export declare function useInsertionEffect(arg0: any, arg1?: any): void;

export declare function useLayoutEffect(arg0: any, arg1?: any): void;

export declare function useEffect(arg0: any, arg1?: any): void;

export declare function memo(...args: any[]): any;

export declare function Fragment(arg0: FragmentProps): any;

export declare function isValidElement(arg0: any): any;

export declare function cloneElement(...args: any[]): any;

export declare function createElement(...args: any[]): any;

export declare function createRef(): any;

export declare function useId(): any;

export declare const useRef: (<HookValue>(arg0: HookValue) => { current: HookValue }) &
  (<HookValue>(arg0: HookValue | null) => { current: HookValue | null }) &
  (<HookValue>(arg0: HookValue | undefined) => { current: HookValue | undefined });
export declare const useCallback: <HookValue>(
  arg0: HookValue,
  arg1?: any[]
) => HookValue;
export declare const useMemo: <HookValue>(
  arg0: () => HookValue,
  arg1?: any[]
) => HookValue;

export declare function useReducer(arg0: any, arg1: any, arg2?: any): any;

export declare const useState: (<HookValue>(
  arg0: HookValue | (() => HookValue)
) => [HookValue, (arg0: HookValue | ((arg0: HookValue) => HookValue)) => void]) &
  (<HookValue>() => [
    HookValue | undefined,
    (
      arg0:
        HookValue | undefined | ((arg0: HookValue | undefined) => HookValue | undefined)
    ) => void
  ]);

export declare function component(arg0: any): FunctionComponent;

export declare function createRoot(arg0: any): any;
