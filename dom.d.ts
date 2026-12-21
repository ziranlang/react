// Generated from the ZX01 image descriptor table.
export type JSXNamespace = "React";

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
declare const _kw_default: any;
export { _kw_default as default };
export const useFormStatus: any;
export const requestFormReset: any;
export const preinitModule: any;
export const preinit: any;
export const preloadModule: any;
export const preload: any;
export const prefetchDNS: any;
export const preconnect: any;
export const browser: any;
export const useFormState: any;
export const flushSync: any;
export const createPortal: any;
