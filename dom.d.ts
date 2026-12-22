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
export declare const __DOM_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE: any;
export declare const version: any;
export declare const unstable_batchedUpdates: any;
export declare const useFormStatus: any;
export declare const requestFormReset: any;
export declare const preinitModule: any;
export declare const preinit: any;
export declare const preloadModule: any;
export declare const preload: any;
export declare const prefetchDNS: any;
export declare const preconnect: any;
export declare const browser: any;
export declare const useFormState: any;
export declare const flushSync: any;
export declare const createPortal: any;
