// Generated from the ZX01 image descriptor table.
export interface Rect {
  x: number;
  y: number;
  width: number;
  height: number;
}

export interface EdgeInsets {
  top: number;
  right: number;
  bottom: number;
  left: number;
}

export interface SafeAreaProviderProps {
  initialMetrics?: any;
  style?: any;
  key?: any;
  children: SafeAreaChild[];
}

export type SafeAreaChild = () => any;

export declare function useSafeAreaFrame(): Rect;

export declare function useSafeAreaInsets(): EdgeInsets;

export declare const SafeAreaView: any;

export declare function SafeAreaProvider(arg0: SafeAreaProviderProps): any;

export declare const initialWindowMetrics: any | any;
