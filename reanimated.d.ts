// Generated from the ZX01 image descriptor table.
export type BackResult = boolean | null | undefined;

export interface BackSubscription {
  remove: () => void;
}

export interface BackHandlerAPI {
  addEventListener: (
    arg0: "hardwareBackPress",
    arg1: () => BackResult
  ) => BackSubscription;
  exitApp: () => void;
}

export declare function useAnimatedStyle(...args: any[]): any;

export declare function cancelAnimation(...args: any[]): any;

export declare function withSpring(...args: any[]): any;

export declare function withTiming(...args: any[]): any;

export declare function makeMutable(...args: any[]): any;

export declare function useSharedValue(...args: any[]): any;

declare const _kw_default: any;
export { _kw_default as default };
