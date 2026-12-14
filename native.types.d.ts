import type { Element, Resource } from "ziran";

export type StyleProp<T> =
  | T
  | readonly (
      T | false | null | undefined | readonly (T | false | null | undefined)[]
    )[]
  | null
  | undefined
  | false;

export interface ViewStyle {
  [name: string]: string | number | undefined;
}

export type TextStyle = ViewStyle;
export type ImageStyle = ViewStyle;

export interface ViewProps {
  key?: string | number;
  children?: unknown;
  style?: StyleProp<ViewStyle>;
  nativeID?: string;
  testID?: string;
  accessibilityLabel?: string;
  accessibilityRole?: string;
  className?: string;
}

export interface GestureResponderEvent {
  nativeEvent: { pageX: number; pageY: number; timestamp: number };
}

export interface PressableProps extends ViewProps {
  disabled?: boolean;
  onPress?: (event: GestureResponderEvent) => void;
  onPressIn?: (event: GestureResponderEvent) => void;
  onPressOut?: (event: GestureResponderEvent) => void;
}

export interface ButtonProps extends PressableProps {
  title: string;
  color?: string;
}

export interface TextInputProps extends ViewProps {
  value?: string;
  defaultValue?: string;
  placeholder?: string;
  editable?: boolean;
  secureTextEntry?: boolean;
  multiline?: boolean;
  onChange?: (event: { nativeEvent: { text: string } }) => void;
  onChangeText?: (value: string) => void;
  onSubmitEditing?: (event: { nativeEvent: { text: string } }) => void;
}

export interface ScrollViewProps extends ViewProps {
  horizontal?: boolean;
  contentContainerStyle?: StyleProp<ViewStyle>;
  onScroll?: (event: NativeSyntheticEvent<NativeScrollEvent>) => void;
}

export interface NativeSyntheticEvent<T> {
  nativeEvent: T;
}

export interface NativeScrollEvent {
  contentOffset: { x: number; y: number };
  contentSize: { width: number; height: number };
  layoutMeasurement: { width: number; height: number };
}

export interface ItemLayout {
  length: number;
  offset: number;
  index: number;
}

export interface SwitchProps extends ViewProps {
  value?: boolean;
  disabled?: boolean;
  onValueChange?: (value: boolean) => void;
  onChange?: (event: { nativeEvent: { value: boolean } }) => void;
}

export interface ImageProps extends ViewProps {
  source: Resource | { uri: string };
}

export interface ImageBackgroundProps extends ImageProps {
  imageStyle?: StyleProp<ImageStyle>;
}

export interface DeviceEventEmitterStatic {
  addListener: (
    type: string,
    listener: (...args: any[]) => void
  ) => { remove: () => void };
  emit: (type: string, ...args: any[]) => void;
  listenerCount: (type: string) => number;
  removeAllListeners: (type?: string | null) => void;
}

export interface ListProps<T> extends ScrollViewProps {
  keyExtractor?: (item: T, index: number) => string;
  renderItem: (info: { item: T; index: number }) => Element | null;
  ListEmptyComponent?: () => Element;
  initialNumToRender?: number;
}

export interface FlatListProps<T> extends ListProps<T> {
  data: readonly T[];
  getItemLayout?: (data: readonly T[], index: number) => ItemLayout;
}

export interface VirtualizedListProps<T> extends ListProps<T> {
  data: any;
  getItemLayout?: (data: any, index: number) => ItemLayout;
  getItem: (data: any, index: number) => T;
  getItemCount: (data: any) => number;
}

export interface StyleSheetStatic {
  readonly hairlineWidth: number;
  create: <T extends Record<string, ViewStyle>>(styles: T) => T;
  flatten: (
    styles: ViewStyle | readonly unknown[] | null | false | undefined
  ) => ViewStyle | undefined;
  compose: (a: StyleProp<ViewStyle>, b: StyleProp<ViewStyle>) => StyleProp<ViewStyle>;
  absoluteFill: ViewStyle;
  absoluteFillObject: ViewStyle;
}

export interface PlatformStatic {
  OS: string;
  Version: number | string;
  select: <T>(values: Record<string, T>) => T | undefined;
}

export interface ScaledSize {
  width: number;
  height: number;
  scale: number;
  fontScale: number;
}

export interface NativeModuleRegistry {
  get: <T>(name: string) => T | null;
  getEnforcing: <T>(name: string) => T;
}

export type ComponentProvider = () => (props: any) => Element | null;

export interface AppParameters {
  rootTag: number;
  initialProps?: Record<string, unknown>;
}

export interface Runnable {
  run: (parameters: AppParameters) => void;
  component?: ComponentProvider;
}

export interface AppConfig {
  appKey: string;
  component?: ComponentProvider;
  run?: (parameters: AppParameters) => void;
  section?: boolean;
}

export interface AppRegistryStatic {
  registerComponent: (
    key: string,
    provider: ComponentProvider,
    section?: boolean
  ) => string;
  registerSection: (key: string, provider: ComponentProvider) => string;
  registerRunnable: (key: string, run: (parameters: AppParameters) => void) => string;
  registerConfig: (items: AppConfig[]) => void;
  getAppKeys: () => string[];
  getRunnable: (key: string) => Runnable | undefined;
  getSectionKeys: () => string[];
  getSections: () => Record<string, Runnable>;
  runApplication: (key: string, parameters: AppParameters) => void;
  unmountApplicationComponentAtRootTag: (tag: number) => void;
}

export type EasingFunction = (time: number) => number;

export interface EasingStatic {
  step0: EasingFunction;
  step1: EasingFunction;
  linear: EasingFunction;
  ease: EasingFunction;
  quad: EasingFunction;
  cubic: EasingFunction;
  sin: EasingFunction;
  circle: EasingFunction;
  exp: EasingFunction;
  bounce: EasingFunction;
  poly: (power: number) => EasingFunction;
  back: (amount?: number) => EasingFunction;
  elastic: (bounciness?: number) => EasingFunction;
  bezier: (x1: number, y1: number, x2: number, y2: number) => EasingFunction;
  in: (fn: EasingFunction) => EasingFunction;
  out: (fn: EasingFunction) => EasingFunction;
  inOut: (fn: EasingFunction) => EasingFunction;
}
