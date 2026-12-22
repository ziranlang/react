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

declare const _kw_default: { fetch: any; refresh: any; addEventListener: any };
export { _kw_default as default };

export declare function useNetInfo(...args: any[]): any;

export declare const addEventListener: any;
export declare const refresh: any;
export declare const fetch: any;
