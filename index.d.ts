// Generated from the ZX01 image descriptor table.
export type JSXNamespace = "React";
export type ContextChild = () => any;

export interface ContextProviderProps {
  value: any;
  children: ContextChild[];
}

export interface Context {
  Provider: (arg0: ContextProviderProps) => any;
  Consumer: (arg0: any) => any;
}

export type FunctionComponent = (arg0: any) => any;

export interface FragmentProps {
  key?: any;
  children: ContextChild[];
}

export interface ActivityProps {
  key?: any;
  mode?: string;
  children: ContextChild[];
}

export interface SuspenseProps {
  key?: any;
  fallback?: any;
  children: ContextChild[];
}

export type ChildrenMap = any[] | null | undefined;

export interface ChildrenAPI {
  count: (arg0: any) => number;
  only: (arg0: any) => any;
  toArray: (arg0: any) => any[];
  forEach: (arg0: any, arg1: (arg0: any, arg1: number) => void) => void;
  map: (arg0: any, arg1: (arg0: any, arg1: number) => any) => ChildrenMap;
}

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
export declare const unstable_useCacheRefresh: any;
export declare const __COMPILER_RUNTIME: any;
export declare const act: any;
export declare const useOptimistic: any;
export declare const useTransition: any;

export declare function lazy(arg0: any): FunctionComponent;

export declare function Suspense(arg0: SuspenseProps): any;

export declare const PureComponent: any;
export declare const Component: any;
export declare const useActionState: any;

export declare function useDeferredValue(arg0: any, arg1?: any): any;

export declare const addTransitionType: any;
export declare const startTransition: any;
export declare const ViewTransition: any;

export declare function Activity(arg0: ActivityProps): any;

export declare function forwardRef(arg0: any): FunctionComponent;

export declare const use: any;
export declare const useContext: any;

export declare function createContext(arg0: any): Context;

export declare const Children: ChildrenAPI;

export declare function Profiler(arg0: any): any;

export declare function StrictMode(arg0: FragmentProps): any;

export declare const cacheSignal: any;
export declare const cache: any;

export declare function useDebugValue(arg0: any, arg1?: any): void;

export declare const useSyncExternalStore: any;

export declare function useImperativeHandle(arg0: any, arg1: any, arg2?: any): void;

export declare const useEffectEvent: any;

export declare function useInsertionEffect(arg0: any, arg1?: any): void;

export declare function useLayoutEffect(arg0: any, arg1?: any): void;

export declare function useEffect(arg0: any, arg1?: any): void;

export declare const memo: any;

export declare function Fragment(arg0: FragmentProps): any;

export declare const isValidElement: any;
export declare const cloneElement: any;
export declare const createElement: any;
export declare const createRef: any;
export declare const useId: any;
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

export declare const useState: <HookValue>(
  arg0?: HookValue | (() => HookValue)
) => [HookValue, (arg0: HookValue | ((arg0: HookValue) => HookValue)) => void];

export declare function component(arg0: any): FunctionComponent;

export declare function createRoot(arg0: any): any;
