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

export declare const Gesture: { Pan: unknown; Tap: unknown; LongPress: unknown };
export declare const GestureDetector: any;
export declare const GestureHandlerRootView: any;
