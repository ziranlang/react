// Generated from the ZX01 image descriptor table.
export interface ScreenProps {
  key?: string | number | null;
  children?: any;
  style?: any;
  testID?: string;
  nativeID?: string;
  accessibilityLabel?: string;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  onLayout?: (arg0: any) => any;
  activityState?: 0 | 1 | 2;
  active?: number;
  enabled?: boolean;
  onAppear?: (arg0: any) => any;
  onDisappear?: (arg0: any) => any;
  onWillAppear?: (arg0: any) => any;
  onWillDisappear?: (arg0: any) => any;
}

export declare function ScreenContainer(arg0: {
  children?: any;
  style?: any;
  testID?: string;
}): any;

export declare function Screen(arg0: ScreenProps): any;

export declare function screensEnabled(): boolean;

export declare function enableScreens(arg0?: boolean): void;
