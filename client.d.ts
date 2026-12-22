// Generated from the ZX01 image descriptor table.
export type Root = { render: (arg0: any) => void; unmount: () => void };
export type JSXRuntime = "preserve";
export type JSXEvent = {
  target: any;
  currentTarget: any;
  nativeEvent: any;
  type: string;
  defaultPrevented: boolean;
  preventDefault: () => void;
  stopPropagation: () => void;
  key: string;
  code: string;
  altKey: boolean;
  ctrlKey: boolean;
  metaKey: boolean;
  shiftKey: boolean;
  pointerType: string;
  button: number;
  clientX: number;
  clientY: number;
  dataTransfer: any;
};
declare const _kw_default: any;
export { _kw_default as default };
export declare const version: any;

export declare function hydrateRoot(arg0: any, arg1: any, arg2?: any): Root;

export declare function createRoot(arg0: any, arg1?: any): Root;
