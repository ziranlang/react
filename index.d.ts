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

export interface FormEvent {
  currentTarget: any;
  target: any;
  nativeEvent: any;
  type: string;
  preventDefault: () => void;
  stopPropagation: () => void;
  defaultPrevented: boolean;
}

export type JSXFormEvent = FormEvent;
declare const _kw_default: any;
export { _kw_default as default };
export declare const useOptimistic: any;
export declare const useTransition: any;
export declare const lazy: any;
export declare const Suspense: any;
export declare const PureComponent: any;
export declare const Component: any;
export declare const useActionState: any;
export declare const useDeferredValue: any;
export declare const addTransitionType: any;
export declare const startTransition: any;
export declare const ViewTransition: any;
export declare const Activity: any;
export declare const forwardRef: any;
export declare const use: any;
export declare const useContext: any;

export declare function createContext(arg0: any): Context;

export declare const Children: any;

export declare function Profiler(arg0: any): any;

export declare function StrictMode(arg0: any): any;

export declare const cacheSignal: any;
export declare const cache: any;
export declare const useDebugValue: any;
export declare const useSyncExternalStore: any;
export declare const useImperativeHandle: any;
export declare const useEffectEvent: any;
export declare const useInsertionEffect: any;
export declare const useLayoutEffect: any;
export declare const useEffect: any;
export declare const memo: any;

export declare function Fragment(arg0: any): any;

export declare const isValidElement: any;
export declare const cloneElement: any;
export declare const createElement: any;
export declare const createRef: any;
export declare const useId: any;
export declare const useRef: any;
export declare const useCallback: any;
export declare const useMemo: any;
export declare const useReducer: any;
export declare const useState: any;

export declare function component(arg0: any): any;

export declare function createRoot(arg0: any): any;
