// Generated from the ZX01 image descriptor table.
export interface ScaledSize {
  width: number;
  height: number;
  scale: number;
  fontScale: number;
}

export interface DimensionsAPI {
  get: (arg0: "window" | "screen") => ScaledSize;
  addEventListener: (
    arg0: "change",
    arg1: (arg0: DimensionSizes) => void
  ) => EmitterSubscription;
  set: (arg0: any) => void;
}

export interface EmitterSubscription {
  remove: () => void;
}

export interface DimensionSizes {
  window: ScaledSize;
  screen: ScaledSize;
}

export interface AlertStatic {
  alert: (
    arg0: string,
    arg1?: string,
    arg2?: AlertButton[],
    arg3?: AlertOptions
  ) => void;
}

export interface AlertOptions {
  cancelable?: boolean;
  onDismiss?: () => void;
}

export interface AlertButton {
  text?: string;
  style?: string;
  onPress?: () => void;
}

export interface BackHandlerAPI {
  addEventListener: (
    arg0: "hardwareBackPress",
    arg1: () => BackResult
  ) => BackSubscription;
  exitApp: () => void;
}

export interface BackSubscription {
  remove: () => void;
}

export type BackResult = boolean | null | undefined;

export interface AnimatedAPI {
  Value: AnimatedValueClass;
  ValueXY: AnimatedValueXYClass;
  Color: any;
  View: any;
  Text: any;
  Image: any;
  ScrollView: any;
  FlatList: any;
  SectionList: any;
  Event: any;
  Interpolation: any;
  Node: any;
  createAnimatedComponent: (arg0: any) => any;
  timing: (
    arg0: any,
    arg1: Animated.TimingAnimationConfig
  ) => Animated.CompositeAnimation;
  spring: (
    arg0: any,
    arg1: Animated.SpringAnimationConfig
  ) => Animated.CompositeAnimation;
  decay: (
    arg0: any,
    arg1: Animated.DecayAnimationConfig
  ) => Animated.CompositeAnimation;
  add: (arg0: any, arg1: any) => Animated.AnimatedInterpolation;
  subtract: (arg0: any, arg1: any) => Animated.AnimatedInterpolation;
  multiply: (arg0: any, arg1: any) => Animated.AnimatedInterpolation;
  divide: (arg0: any, arg1: any) => Animated.AnimatedInterpolation;
  modulo: (arg0: any, arg1: number) => Animated.AnimatedInterpolation;
  diffClamp: (arg0: any, arg1: number, arg2: number) => Animated.AnimatedInterpolation;
  delay: (arg0: number) => Animated.CompositeAnimation;
  sequence: (arg0: Animated.CompositeAnimation[]) => Animated.CompositeAnimation;
  parallel: (
    arg0: Animated.CompositeAnimation[],
    arg1?: AnimatedParallelConfig
  ) => Animated.CompositeAnimation;
  stagger: (
    arg0: number,
    arg1: Animated.CompositeAnimation[]
  ) => Animated.CompositeAnimation;
  loop: (
    arg0: Animated.CompositeAnimation,
    arg1?: Animated.LoopAnimationConfig
  ) => Animated.CompositeAnimation;
  event: (arg0: any[], arg1?: any) => any;
  forkEvent: (arg0: any, arg1: any) => any;
  unforkEvent: (arg0: any, arg1: any) => void;
}

export namespace Animated {
  export interface LoopAnimationConfig {
    iterations?: number;
    resetBeforeIteration?: boolean;
  }
}

export interface AnimatedParallelConfig {
  stopTogether?: boolean;
}

export namespace Animated {
  export interface AnimatedInterpolation {
    interpolate: (
      arg0: Animated.InterpolationConfigType
    ) => Animated.AnimatedInterpolation;
    addListener: (arg0: (arg0: AnimatedValueState) => void) => string;
    removeListener: (arg0: string) => void;
    removeAllListeners: () => void;
    hasListeners: () => boolean;
  }
}

export interface AnimatedValueState {
  value: number;
}

export namespace Animated {
  export interface InterpolationConfigType {
    inputRange: number[];
    outputRange: any[];
    easing?: (arg0: number) => number;
    extrapolate?: string;
    extrapolateLeft?: string;
    extrapolateRight?: string;
  }
}
export namespace Animated {
  export interface DecayAnimationConfig {
    velocity: any;
    useNativeDriver: boolean;
    deceleration?: number;
    isInteraction?: boolean;
  }
}
export namespace Animated {
  export interface SpringAnimationConfig {
    toValue: any;
    useNativeDriver: boolean;
    overshootClamping?: boolean;
    restDisplacementThreshold?: number;
    restSpeedThreshold?: number;
    velocity?: any;
    bounciness?: number;
    speed?: number;
    tension?: number;
    friction?: number;
    stiffness?: number;
    mass?: number;
    damping?: number;
    delay?: number;
    isInteraction?: boolean;
  }
}
export namespace Animated {
  export interface CompositeAnimation {
    start: (arg0?: (arg0: AnimatedEndResult) => void) => void;
    stop: () => void;
    reset: () => void;
  }
}

export interface AnimatedEndResult {
  finished: boolean;
}

export namespace Animated {
  export interface TimingAnimationConfig {
    toValue: any;
    useNativeDriver: boolean;
    easing?: (arg0: number) => number;
    duration?: number;
    delay?: number;
    isInteraction?: boolean;
  }
}

export interface AnimatedValueXYClass {
  new (arg0?: any, arg1?: AnimatedNativeConfig): Animated.ValueXY;
}

export namespace Animated {
  export interface ValueXY {
    x: Animated.Value;
    y: Animated.Value;
    setValue: (arg0: AnimatedPoint) => void;
    setOffset: (arg0: AnimatedPoint) => void;
    flattenOffset: () => void;
    extractOffset: () => void;
    addListener: (arg0: (arg0: AnimatedPoint) => void) => string;
    removeListener: (arg0: string) => void;
    removeAllListeners: () => void;
    stopAnimation: (arg0?: (arg0: AnimatedPoint) => void) => void;
    resetAnimation: (arg0?: (arg0: AnimatedPoint) => void) => void;
    getLayout: () => any;
    getTranslateTransform: () => any;
  }
}

export interface AnimatedPoint {
  x: number;
  y: number;
}

export namespace Animated {
  export interface Value {
    setValue: (arg0: number) => void;
    setOffset: (arg0: number) => void;
    flattenOffset: () => void;
    extractOffset: () => void;
    addListener: (arg0: (arg0: AnimatedValueState) => void) => string;
    removeListener: (arg0: string) => void;
    removeAllListeners: () => void;
    hasListeners: () => boolean;
    stopAnimation: (arg0?: (arg0: number) => void) => void;
    resetAnimation: (arg0?: (arg0: number) => void) => void;
    interpolate: (
      arg0: Animated.InterpolationConfigType
    ) => Animated.AnimatedInterpolation;
  }
}

export interface AnimatedNativeConfig {
  useNativeDriver: boolean;
}

export interface AnimatedValueClass {
  new (arg0: number, arg1?: AnimatedNativeConfig): Animated.Value;
}

export interface SwitchProps {
  value?: boolean;
  onValueChange?: (arg0: boolean) => void;
  [prop: string]: any;
}

export interface PressableProps {
  style?: PressableStyle;
  onPress?: (arg0: any) => void;
  [prop: string]: any;
}

export type PressableStyle =
  StyleRecord | any[] | ((arg0: PressableStateCallbackType) => any) | null | undefined;

export interface PressableStateCallbackType {
  pressed: boolean;
}

export interface StyleRecord {
  [field: string]: any;
}

export type JSXRoot = "AppRegistry";

export declare function react_resource(arg0: any): any;

export declare function react_android_sync(arg0: any, arg1: any): any;

export declare const TurboModuleRegistry: any;
export declare const NativeModules: any;
export declare const DeviceInfo: any;
export declare const PixelRatio: any;

export declare function useWindowDimensions(): ScaledSize;

export declare const Dimensions: DimensionsAPI;

export declare function PlatformColor(...args: any[]): any;

export declare function processColor(...args: any[]): any;

export declare const I18nManager: any;
export declare const AppState: any;
export declare const AccessibilityInfo: any;

export declare function useColorScheme(...args: any[]): any;

export declare const Appearance: any;
export declare const Keyboard: any;
export declare const Share: {
  share: unknown;
  sharedAction: unknown;
  dismissedAction: unknown;
};
export declare const Linking: any;
export declare const Clipboard: any;
export declare const Vibration: { vibrate: unknown; cancel: unknown };
export declare const ToastAndroid: any;
export declare const Alert: AlertStatic;
export declare const PermissionsAndroid: any;
export declare const Networking: any;
export declare const ProgressBarAndroid: any;
export declare const ActivityIndicator: any;
export declare const KeyboardAvoidingView: any;
export declare const SafeAreaView: any;
export declare const Modal: any;
export declare const DrawerLayoutAndroid: any;
export declare const BackHandler: BackHandlerAPI;
export declare const Systrace: any;
export declare const StatusBar: any;
export declare const DevMenu: { show: unknown };
export declare const DevSettings: { reload: unknown; addMenuItem: unknown };

export declare function DynamicColorIOS(...args: any[]): any;

export declare function InputAccessoryView(...args: any[]): any;

export declare const PushNotificationIOS: any;
export declare const ActionSheetIOS: any;
export declare const Settings: any;
export declare const LogBox: any;
export declare const Platform: any;
export declare const StyleSheet: any;
export declare const NativeAppEventEmitter: any;
export declare const DeviceEventEmitter: any;

export declare function NativeEventEmitter(...args: any[]): any;

export declare function EventEmitter(...args: any[]): any;

export declare const Easing: any;

export declare function ImageBackground(...args: any[]): any;

export declare const VirtualizedList: any;
export declare const FlatList: any;
export declare const Animated: AnimatedAPI;
export declare const ScrollView: any;
export declare const TouchableNativeFeedback: any;

export declare function RefreshControl(...args: any[]): any;

export declare const Image: any;
export declare const AssetRegistry: any;

export declare function Switch(arg0: SwitchProps): any;

export declare const TextInput: any;

export declare function Button(...args: any[]): any;

export declare function Pressable(arg0: PressableProps): any;

export declare function TouchableWithoutFeedback(...args: any[]): any;

export declare const TouchableHighlight: any;
export declare const TouchableOpacity: any;
export declare const Text: any;
export declare const View: any;

export declare function experimental_LayoutConformance(...args: any[]): any;

export declare const unstable_DEFAULT_INITIAL_NUM_TO_RENDER: number;

export declare function unstable_getScrollParent(...args: any[]): any;

export declare const unstable_VirtualRow: any;
export declare const unstable_VirtualColumnGenerator: any;
export declare const unstable_VirtualColumn: any;

export declare function unstable_createVirtualCollectionView(...args: any[]): any;

export declare function unstable_VirtualArray(...args: any[]): any;

export declare const unstable_VirtualView: any;
export declare const unstable_TextAncestorContext: any;
export declare const unstable_NativeText: any;
export declare const unstable_NativeView: any;

export declare function callRegisteredModule(...args: any[]): any;

export declare function registerCallableModule(...args: any[]): any;

export declare const UIManager: any;
export declare const NativeComponentRegistry: {
  get: unknown;
  unstable_hasStaticViewConfig: unknown;
};

export declare function codegenNativeCommands(...args: any[]): any;

export declare function codegenNativeComponent(...args: any[]): any;

export declare function requireNativeComponent(...args: any[]): any;

export declare function findNodeHandle(...args: any[]): any;

export declare function usePressability(...args: any[]): any;

export declare const PanResponder: { create: unknown };

export declare function useAnimatedColor(...args: any[]): any;

export declare function useAnimatedValueXY(...args: any[]): any;

export declare function useAnimatedValue(arg0: number): Animated.Value;

export declare const LayoutAnimation: any;

export declare function renderApplication(...args: any[]): any;

export declare const AppRegistry: any;
export declare const VirtualizedSectionList: any;
export declare const SectionList: any;
export declare const VirtualViewMode: any;
export declare const UTFSequence: any;
export declare const ReactNativeVersion: any;
export declare const RootTagContext: any;
