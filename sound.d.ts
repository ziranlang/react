// Generated from the ZX01 image descriptor table.
export interface SoundProps {
  duration?: number;
  numberOfChannels?: number;
}

interface _kw_default {
  isLoaded: () => boolean;
  play: (arg0?: (arg0: boolean) => void) => _kw_default;
  pause: (arg0?: () => void) => _kw_default;
  stop: (arg0?: () => void) => _kw_default;
  reset: () => _kw_default;
  release: () => _kw_default;
  getFilename: () => string;
  getDuration: () => number;
  getNumberOfChannels: () => number;
  getVolume: () => number;
  getSpeed: () => number;
  getPitch: () => number;
  getPan: () => number;
  getNumberOfLoops: () => number;
  setVolume: (arg0: number) => _kw_default;
  setPan: (arg0: number) => _kw_default;
  setNumberOfLoops: (arg0: number) => _kw_default;
  setSpeed: (arg0: number) => _kw_default;
  setPitch: (arg0: number) => _kw_default;
  getCurrentTime: (arg0: (arg0: number, arg1: boolean) => void) => void;
  setCurrentTime: (arg0: number) => _kw_default;
  isPlaying: () => boolean;
}

export type SoundBase = string | ((arg0: any, arg1: SoundProps) => void);

export interface SoundClass {
  new (
    arg0: string,
    arg1?: SoundBase,
    arg2?: (arg0: any, arg1: SoundProps) => void,
    arg3?: any
  ): _kw_default;
  setCategory: (arg0: string, arg1?: boolean) => void;
  enableInSilenceMode: (arg0: boolean) => void;
  setActive: (arg0: boolean) => void;
  setMode: (arg0: string) => void;
  enable: (arg0: boolean) => void;
  setSpeakerPhone: (arg0: boolean) => void;
  MAIN_BUNDLE: string;
  DOCUMENT: string;
  LIBRARY: string;
  CACHES: string;
}

export type JSXRoot = "AppRegistry";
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
  alert: (
    arg0: string,
    arg1?: string,
    arg2?: AlertButton[],
    arg3?: AlertOptions
  ) => void;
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

export interface AnimatedEndResult {
  finished: boolean;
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

export interface AnimatedPoint {
  x: number;
  y: number;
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
export namespace Animated {
  export interface CompositeAnimation {
    start: (arg0?: (arg0: AnimatedEndResult) => void) => void;
    stop: () => void;
    reset: () => void;
  }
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
  export interface DecayAnimationConfig {
    velocity: any;
    useNativeDriver: boolean;
    deceleration?: number;
    isInteraction?: boolean;
  }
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

export interface AnimatedNativeConfig {
  useNativeDriver: boolean;
}

export interface AnimatedValueClass {
  new (arg0: number, arg1?: AnimatedNativeConfig): Animated.Value;
}

export interface AnimatedValueXYClass {
  new (arg0?: any, arg1?: AnimatedNativeConfig): Animated.ValueXY;
}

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

declare const _kw_default: SoundClass;
export { _kw_default as default };
