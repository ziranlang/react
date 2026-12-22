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

export interface ScaledSize {
  width: number;
  height: number;
  scale: number;
  fontScale: number;
}

export interface DimensionSizes {
  window: ScaledSize;
  screen: ScaledSize;
}

export interface EmitterSubscription {
  remove: () => void;
}

export interface DimensionsAPI {
  get: (arg0: "window" | "screen") => ScaledSize;
  addEventListener: (
    arg0: "change",
    arg1: (arg0: DimensionSizes) => void
  ) => EmitterSubscription;
  set: (arg0: any) => void;
}

export interface AlertButton {
  text?: string;
  style?: string;
  onPress?: () => void;
}

export interface AlertOptions {
  cancelable?: boolean;
  onDismiss?: () => void;
}

export interface AlertStatic {
  alert: (arg0: string, arg1?: string, arg2?: any[], arg3?: AlertOptions) => void;
}

export interface PressableStateCallbackType {
  pressed: boolean;
}

export interface StyleRecord {
  [field: string]: any;
}

export type PressableStyle =
  StyleRecord | any[] | ((arg0: PressableStateCallbackType) => any) | null | undefined;

export interface PressableProps {
  style?: PressableStyle;
  onPress?: (arg0: any) => void;
  [prop: string]: any;
}

export interface SwitchProps {
  value?: boolean;
  onValueChange?: (arg0: boolean) => void;
  [prop: string]: any;
}

export declare function useAnimatedStyle(...args: any[]): any;

export declare function cancelAnimation(...args: any[]): any;

export declare function withSpring(...args: any[]): any;

export declare function withTiming(...args: any[]): any;

export declare function makeMutable(...args: any[]): any;

export declare function useSharedValue(...args: any[]): any;

declare const _kw_default: any;
export { _kw_default as default };
