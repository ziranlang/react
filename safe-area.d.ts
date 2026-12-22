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

export interface Metrics {
  insets: EdgeInsets;
  frame: Rect;
}

export type SafeAreaChild = () => any;

export interface SafeAreaProviderProps {
  initialMetrics?: any;
  style?: any;
  key?: any;
  children: SafeAreaChild[];
}

export declare function useSafeAreaFrame(): Rect;

export declare function useSafeAreaInsets(): EdgeInsets;

export declare function SafeAreaView(arg0: {
  edges?: any;
  mode?: "padding" | "margin";
  children?: any;
  style?: any;
  testID?: string;
}): any;

export declare function SafeAreaProvider(arg0: {
  initialMetrics?: Metrics | null;
  children?: any;
  style?: any;
}): any;

export declare const initialWindowMetrics: Metrics | null;
