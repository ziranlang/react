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

export declare function useSafeAreaFrame(...args: any[]): any;

export declare function useSafeAreaInsets(...args: any[]): any;

export declare const SafeAreaView: any;
export declare const SafeAreaProvider: any;
export declare const initialWindowMetrics: any | any;
