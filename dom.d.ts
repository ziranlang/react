// Generated from the ZX01 image descriptor table.
export type FormStatus =
  | { pending: false; data: null; method: null; action: null }
  | { pending: true; data: FormData; method: string; action: any };

export interface FormData {
  get: (arg0: string) => any;
  getAll: (arg0: string) => any[];
  has: (arg0: string) => boolean;
  append: (arg0: string, arg1: any) => void;
  set: (arg0: string, arg1: any) => void;
  delete: (arg0: string) => void;
}

export interface ResourceOptions {
  as?: string;
  crossOrigin?: string;
  integrity?: string;
  nonce?: string;
  fetchPriority?: string;
  precedence?: string;
  type?: string;
  media?: string;
  referrerPolicy?: string;
  imageSrcSet?: string;
  imageSizes?: string;
}

declare const _kw_default: any;
export { _kw_default as default };
export declare const __DOM_INTERNALS_DO_NOT_USE_OR_WARN_USERS_THEY_CANNOT_UPGRADE: any;
export declare const version: any;
export declare const unstable_batchedUpdates: any;

export declare function useFormStatus(): FormStatus;

export declare function requestFormReset(arg0: any): void;

export declare function preinitModule(arg0: string, arg1?: ResourceOptions): void;

export declare function preinit(arg0: string, arg1: ResourceOptions): void;

export declare function preloadModule(arg0: string, arg1?: ResourceOptions): void;

export declare function preload(arg0: string, arg1: ResourceOptions): void;

export declare function prefetchDNS(arg0: string): void;

export declare function preconnect(arg0: string, arg1?: { crossOrigin?: string }): void;

export declare function browser(arg0?: any): any;

export declare const useFormState: any;

export declare function flushSync(arg0: () => any): any;

export declare function createPortal(
  arg0: any,
  arg1: any,
  arg2?: string | number | null
): any;
