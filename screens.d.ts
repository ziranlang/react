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

export declare const ScreenContainer: any;
export declare const Screen: any;

export declare function screensEnabled(...args: any[]): any;

export declare function enableScreens(...args: any[]): any;
