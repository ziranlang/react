// Generated from the ZX01 image descriptor table.
export type SharedValue<T = any> = {
  value: T;
  get: () => T;
  set: (arg0: any) => void;
  modify: (arg0: (arg0: T) => T) => void;
  addListener: (arg0: number, arg1: (arg0: T) => void) => void;
  removeListener: (arg0: number) => void;
};

export declare function useAnimatedStyle(...args: any[]): any;

export declare function cancelAnimation(arg0: SharedValue): void;

export declare function withSpring(
  arg0: any,
  arg1?: any,
  arg2?: (arg0: boolean, arg1: any) => any
): any;

export declare function withTiming(
  arg0: any,
  arg1?: any,
  arg2?: (arg0: boolean, arg1: any) => any
): any;

export declare function makeMutable(arg0: any): SharedValue;

export declare function useSharedValue(arg0: any): SharedValue;

declare const _kw_default: any;
export { _kw_default as default };
