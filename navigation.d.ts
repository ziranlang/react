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

export declare function createNativeStackNavigator(...args: any[]): any;

export declare function useRoute(...args: any[]): any;

export declare function useNavigation(...args: any[]): any;

export declare const NavigationContainer: any;
