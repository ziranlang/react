// Generated from the ZX01 image descriptor table.
export interface NativeModuleRegistry {
  get: <T>(arg0: string) => T | null;
  getEnforcing: <T>(arg0: string) => T;
}

export interface ScaledSize {
  width: number;
  height: number;
  scale: number;
  fontScale: number;
}

export interface NativeEventSubscription {
  remove: () => void;
}

export type AppStateStatus =
  "active" | "background" | "inactive" | "unknown" | "extension";
export type ColorSchemeName = "light" | "dark";

export interface KeyboardMetrics {
  screenX: number;
  screenY: number;
  width: number;
  height: number;
}

export interface KeyboardEvent {
  endCoordinates: KeyboardMetrics;
  duration: number;
  easing: string;
}

export interface AlertButton {
  text?: string;
  onPress?: (arg0?: any) => any;
  style?: "default" | "cancel" | "destructive";
  isPreferred?: boolean;
}

export interface AlertOptions {
  cancelable?: boolean;
  userInterfaceStyle?: "unspecified" | "light" | "dark";
  onDismiss?: () => void;
}

export type Permission =
  | "android.permission.ACCEPT_HANDOVER"
  | "android.permission.ACCESS_BACKGROUND_LOCATION"
  | "android.permission.ACCESS_COARSE_LOCATION"
  | "android.permission.ACCESS_FINE_LOCATION"
  | "android.permission.ACCESS_LOCAL_NETWORK"
  | "android.permission.ACCESS_MEDIA_LOCATION"
  | "android.permission.ACTIVITY_RECOGNITION"
  | "android.permission.ANSWER_PHONE_CALLS"
  | "android.permission.BLUETOOTH_ADVERTISE"
  | "android.permission.BLUETOOTH_CONNECT"
  | "android.permission.BLUETOOTH_SCAN"
  | "android.permission.BODY_SENSORS"
  | "android.permission.BODY_SENSORS_BACKGROUND"
  | "android.permission.CALL_PHONE"
  | "android.permission.CAMERA"
  | "android.permission.GET_ACCOUNTS"
  | "android.permission.NEARBY_WIFI_DEVICES"
  | "android.permission.POST_NOTIFICATIONS"
  | "android.permission.PROCESS_OUTGOING_CALLS"
  | "android.permission.READ_CALENDAR"
  | "android.permission.READ_CALL_LOG"
  | "android.permission.READ_CONTACTS"
  | "android.permission.READ_EXTERNAL_STORAGE"
  | "android.permission.READ_MEDIA_AUDIO"
  | "android.permission.READ_MEDIA_IMAGES"
  | "android.permission.READ_MEDIA_VIDEO"
  | "android.permission.READ_MEDIA_VISUAL_USER_SELECTED"
  | "android.permission.READ_PHONE_NUMBERS"
  | "android.permission.READ_PHONE_STATE"
  | "android.permission.READ_SMS"
  | "android.permission.RECEIVE_MMS"
  | "android.permission.RECEIVE_SMS"
  | "android.permission.RECEIVE_WAP_PUSH"
  | "android.permission.RECORD_AUDIO"
  | "android.permission.SEND_SMS"
  | "android.permission.USE_SIP"
  | "android.permission.UWB_RANGING"
  | "android.permission.WRITE_CALENDAR"
  | "android.permission.WRITE_CALL_LOG"
  | "android.permission.WRITE_CONTACTS"
  | "android.permission.WRITE_EXTERNAL_STORAGE"
  | "com.android.voicemail.permission.ADD_VOICEMAIL"
  | "com.android.voicemail.permission.READ_VOICEMAIL"
  | "com.android.voicemail.permission.WRITE_VOICEMAIL";

export interface Rationale {
  title: string;
  message: string;
  buttonPositive?: string;
  buttonNegative?: string;
  buttonNeutral?: string;
}

export type PermissionStatus = "granted" | "denied" | "never_ask_again";

export interface ProgressBarAndroidProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  animating?: boolean;
  color?: ColorValue;
  indeterminate?: boolean;
  progress?: number;
  styleAttr?:
    | "Normal"
    | "Small"
    | "Large"
    | "Inverse"
    | "SmallInverse"
    | "LargeInverse"
    | "Horizontal";
}

export type GestureResponderEvent = NativeSyntheticEvent & {
  nativeEvent: {
    locationX: number;
    locationY: number;
    pageX: number;
    pageY: number;
    identifier: number;
    ctrlKey?: boolean;
    shiftKey?: boolean;
    timestamp: number;
    touches: NativeTouchEvent[];
    changedTouches: NativeTouchEvent[];
  };
  readonly touchHistory: {
    readonly touchBank: readonly {
      touchActive: boolean;
      startPageX: number;
      startPageY: number;
      startTimeStamp: number;
      currentPageX: number;
      currentPageY: number;
      currentTimeStamp: number;
      previousPageX: number;
      previousPageY: number;
      previousTimeStamp: number;
    }[];
    readonly numberActiveTouches: number;
    readonly indexOfSingleActiveTouch: number;
    readonly mostRecentTimeStamp: number;
  };
};

export interface NativeTouchEvent {
  locationX: number;
  locationY: number;
  pageX: number;
  pageY: number;
  identifier: number;
  timestamp: number;
}

export type LayoutChangeEvent = NativeSyntheticEvent<{
  readonly layout: LayoutRectangle;
  readonly target?: number;
}>;

export interface LayoutRectangle {
  readonly x: number;
  readonly y: number;
  readonly width: number;
  readonly height: number;
}

export type Insets =
  number | { top?: number; left?: number; bottom?: number; right?: number };
export type PointerEvent = NativeSyntheticEvent<NativePointerEvent>;

export interface NativePointerEvent {
  readonly detail: number;
  readonly screenX: number;
  readonly screenY: number;
  readonly pageX: number;
  readonly pageY: number;
  readonly clientX: number;
  readonly clientY: number;
  readonly x: number;
  readonly y: number;
  readonly ctrlKey: boolean;
  readonly shiftKey: boolean;
  readonly altKey: boolean;
  readonly metaKey: boolean;
  readonly button: number;
  readonly buttons: number;
  readonly relatedTarget: null | number | HostInstance;
  readonly offsetX: number;
  readonly offsetY: number;
  readonly pointerId: number;
  readonly width: number;
  readonly height: number;
  readonly pressure: number;
  readonly tangentialPressure: number;
  readonly tiltX: number;
  readonly tiltY: number;
  readonly twist: number;
  readonly pointerType: string;
  readonly isPrimary: boolean;
}

export interface ViewStyle {
  [name: string]: any;
  shadowColor?: ColorValue;
  shadowOffset?: { width?: number; height?: number };
  shadowOpacity?: number;
  shadowRadius?: number;
  transform?: string | readonly TransformItem[];
  transformOrigin?: string | readonly (string | number)[];
  backfaceVisibility?: string;
  backgroundColor?: ColorValue;
  borderColor?: ColorValue;
  borderCurve?: string;
  borderBottomColor?: ColorValue;
  borderEndColor?: ColorValue;
  borderLeftColor?: ColorValue;
  borderRightColor?: ColorValue;
  borderStartColor?: ColorValue;
  borderTopColor?: ColorValue;
  borderBlockColor?: ColorValue;
  borderBlockEndColor?: ColorValue;
  borderBlockStartColor?: ColorValue;
  borderRadius?: string | number;
  borderBottomEndRadius?: string | number;
  borderBottomLeftRadius?: string | number;
  borderBottomRightRadius?: string | number;
  borderBottomStartRadius?: string | number;
  borderEndEndRadius?: string | number;
  borderEndStartRadius?: string | number;
  borderStartEndRadius?: string | number;
  borderStartStartRadius?: string | number;
  borderTopEndRadius?: string | number;
  borderTopLeftRadius?: string | number;
  borderTopRightRadius?: string | number;
  borderTopStartRadius?: string | number;
  borderStyle?: string;
  borderWidth?: number;
  borderBottomWidth?: number;
  borderEndWidth?: number;
  borderLeftWidth?: number;
  borderRightWidth?: number;
  borderStartWidth?: number;
  borderTopWidth?: number;
  opacity?: number;
  outlineColor?: ColorValue;
  outlineOffset?: number;
  outlineStyle?: string;
  outlineWidth?: number;
  elevation?: number;
  pointerEvents?: string;
  cursor?: string;
  boxShadow?: string | readonly any[];
  filter?: string | readonly any[];
  mixBlendMode?: string;
  backgroundImage?: string | readonly any[];
  experimental_backgroundImage?: string | readonly any[];
  backgroundSize?: string | readonly any[];
  experimental_backgroundSize?: string | readonly any[];
  backgroundPosition?: string | readonly any[];
  experimental_backgroundPosition?: string | readonly any[];
  backgroundRepeat?: string | readonly any[];
  experimental_backgroundRepeat?: string | readonly any[];
  isolation?: string;
  display?: string;
  width?: number | string | null;
  height?: number | string | null;
  bottom?: number | string | null;
  end?: number | string | null;
  left?: number | string | null;
  right?: number | string | null;
  start?: number | string | null;
  top?: number | string | null;
  inset?: number | string | null;
  insetBlock?: number | string | null;
  insetBlockEnd?: number | string | null;
  insetBlockStart?: number | string | null;
  insetInline?: number | string | null;
  insetInlineEnd?: number | string | null;
  insetInlineStart?: number | string | null;
  minWidth?: number | string | null;
  maxWidth?: number | string | null;
  minHeight?: number | string | null;
  maxHeight?: number | string | null;
  margin?: number | string | null;
  marginBlock?: number | string | null;
  marginBlockEnd?: number | string | null;
  marginBlockStart?: number | string | null;
  marginBottom?: number | string | null;
  marginEnd?: number | string | null;
  marginHorizontal?: number | string | null;
  marginInline?: number | string | null;
  marginInlineEnd?: number | string | null;
  marginInlineStart?: number | string | null;
  marginLeft?: number | string | null;
  marginRight?: number | string | null;
  marginStart?: number | string | null;
  marginTop?: number | string | null;
  marginVertical?: number | string | null;
  padding?: number | string | null;
  paddingBlock?: number | string | null;
  paddingBlockEnd?: number | string | null;
  paddingBlockStart?: number | string | null;
  paddingBottom?: number | string | null;
  paddingEnd?: number | string | null;
  paddingHorizontal?: number | string | null;
  paddingInline?: number | string | null;
  paddingInlineEnd?: number | string | null;
  paddingInlineStart?: number | string | null;
  paddingLeft?: number | string | null;
  paddingRight?: number | string | null;
  paddingStart?: number | string | null;
  paddingTop?: number | string | null;
  paddingVertical?: number | string | null;
  position?: string;
  flexDirection?: string;
  flexWrap?: string;
  justifyContent?: string;
  alignItems?: string;
  alignSelf?: string;
  alignContent?: string;
  overflow?: string;
  flex?: number;
  flexGrow?: number;
  flexShrink?: number;
  flexBasis?: string | number;
  aspectRatio?: string | number;
  boxSizing?: string;
  zIndex?: number;
  direction?: string;
  rowGap?: string | number;
  columnGap?: string | number;
  gap?: string | number;
}

export type ColorValue = string | { dynamic: DynamicColorIOSTuple };

export interface DynamicColorIOSTuple {
  light: string;
  dark: string;
  highContrastLight?: string;
  highContrastDark?: string;
}

export interface TransformItem {
  perspective?: any;
  rotate?: any;
  rotateX?: any;
  rotateY?: any;
  rotateZ?: any;
  scale?: any;
  scaleX?: any;
  scaleY?: any;
  translate?: any;
  translateX?: any;
  translateY?: any;
  skewX?: any;
  skewY?: any;
  matrix?: any;
}

export type StyleProp<T> =
  | T
  | readonly (
      T | false | null | undefined | readonly (T | false | null | undefined)[]
    )[]
  | null
  | undefined
  | false
  | "";

export interface HostInstance {
  focus: () => void;
  blur: () => void;
  measure: (arg0: MeasureOnSuccessCallback) => void;
  measureInWindow: (arg0: MeasureInWindowOnSuccessCallback) => void;
  measureLayout: (
    arg0: HostInstance,
    arg1: MeasureInWindowOnSuccessCallback,
    arg2?: () => void
  ) => void;
  setNativeProps: (arg0: Record<string, unknown>) => void;
  parentNode: any;
  parentElement: HostInstance | null;
  ownerDocument: any;
  nextSibling: any;
  previousSibling: any;
  nextElementSibling: HostInstance | null;
  previousElementSibling: HostInstance | null;
  childNodes: any[];
  children: HostInstance[];
  childElementCount: number;
  firstChild: any;
  lastChild: any;
  firstElementChild: HostInstance | null;
  lastElementChild: HostInstance | null;
  id: string;
  nodeName: string;
  tagName: string;
  nodeType: number;
  nodeValue: string | null;
  textContent: string;
  isConnected: boolean;
  offsetWidth: number;
  offsetHeight: number;
  offsetLeft: number;
  offsetTop: number;
  offsetParent: HostInstance | null;
  clientLeft: number;
  clientTop: number;
  clientWidth: number;
  clientHeight: number;
  scrollLeft: number;
  scrollTop: number;
  scrollWidth: number;
  scrollHeight: number;
  getBoundingClientRect: () => DOMRectReadOnly;
  compareDocumentPosition: (arg0: any) => number;
  contains: (arg0: any) => boolean;
  getRootNode: () => any;
  hasChildNodes: () => boolean;
  hasPointerCapture: (arg0: number) => boolean;
  setPointerCapture: (arg0: number) => void;
  releasePointerCapture: (arg0: number) => void;
}

export interface DOMRectReadOnly {
  x: number;
  y: number;
  width: number;
  height: number;
  top: number;
  left: number;
  bottom: number;
  right: number;
}

export type MeasureInWindowOnSuccessCallback = (
  arg0: number,
  arg1: number,
  arg2: number,
  arg3: number
) => void;
export type MeasureOnSuccessCallback = (
  arg0: number,
  arg1: number,
  arg2: number,
  arg3: number,
  arg4: number,
  arg5: number
) => void;
export type NativeSyntheticEvent<T = any> = {
  nativeEvent: T;
  type: string;
  target: HostInstance;
  currentTarget: HostInstance;
  bubbles: boolean;
  cancelable: boolean;
  defaultPrevented: boolean;
  eventPhase: number;
  isTrusted: boolean;
  dispatchConfig: any;
  timeStamp: number;
  persist: () => void;
  preventDefault: () => void;
  stopPropagation: () => void;
  isDefaultPrevented: () => boolean;
  isPropagationStopped: () => boolean;
};

export interface ActivityIndicatorProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  animating?: boolean;
  size?: "small" | "large" | number;
  color?: ColorValue;
  hidesWhenStopped?: boolean;
}

export interface KeyboardAvoidingViewProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  enabled?: boolean;
  behavior?: "height" | "position" | "padding";
  keyboardVerticalOffset?: number;
  contentContainerStyle?: StyleProp<ViewStyle>;
}

export interface ViewProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
}

export interface ModalProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  visible?: boolean;
  transparent?: boolean;
  animationType?: "none" | "slide" | "fade";
  backdropColor?: ColorValue;
  hardwareAccelerated?: boolean;
  statusBarTranslucent?: boolean;
  navigationBarTranslucent?: boolean;
  presentationStyle?: "fullScreen" | "pageSheet" | "formSheet" | "overFullScreen";
  onShow?: (arg0: any) => any;
  onRequestClose?: (arg0: any) => any;
  onDismiss?: () => any;
}

export interface DrawerLayoutAndroidProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  drawerWidth?: number;
  drawerPosition?: "left" | "right";
  drawerBackgroundColor?: ColorValue;
  drawerLockMode?: "unlocked" | "locked-open" | "locked-closed";
  keyboardDismissMode?: "none" | "on-drag";
  statusBarBackgroundColor?: ColorValue;
  renderNavigationView: () => any;
  onDrawerSlide?: (arg0: { nativeEvent: { offset: number } }) => any;
  onDrawerOpen?: () => any;
  onDrawerClose?: () => any;
  onDrawerStateChanged?: (arg0: "Idle" | "Dragging" | "Settling") => any;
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

export interface InputAccessoryViewProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  backgroundColor?: ColorValue;
}

export interface PushNotificationIOSStatic {
  new (arg0: object): PushNotificationIOS;
  FetchResult: { NewData: string; NoData: string; ResultFailed: string };
  addEventListener: (
    arg0: PushNotificationEventName,
    arg1: (arg0: any) => void
  ) => void;
  removeEventListener: (arg0: PushNotificationEventName) => void;
  presentLocalNotification: (arg0: object) => void;
  scheduleLocalNotification: (arg0: object) => void;
  cancelAllLocalNotifications: () => void;
  removeAllDeliveredNotifications: () => void;
  getDeliveredNotifications: (arg0: (arg0: object[]) => void) => void;
  removeDeliveredNotifications: (arg0: string[]) => void;
  setApplicationIconBadgeNumber: (arg0: number) => void;
  getApplicationIconBadgeNumber: (arg0: (arg0: number) => void) => void;
  cancelLocalNotifications: (arg0: object) => void;
  getScheduledLocalNotifications: (arg0: (arg0: object[]) => void) => void;
  requestPermissions: (arg0?: {
    alert?: boolean;
    badge?: boolean;
    sound?: boolean;
  }) => Promise<PushNotificationPermissions>;
  abandonPermissions: () => void;
  checkPermissions: (arg0: (arg0: PushNotificationPermissions) => void) => void;
  getInitialNotification: () => Promise<PushNotificationIOS | null>;
  getAuthorizationStatus: (arg0: (arg0: number) => void) => void;
}

export interface PushNotificationIOS {
  getAlert: () => any;
  getMessage: () => any;
  getData: () => Record<string, any> | undefined;
  getSound: () => string | undefined;
  getBadgeCount: () => number | undefined;
  getCategory: () => string | undefined;
  getThreadID: () => string | undefined;
  getContentAvailable: () => number | undefined;
  finish: (arg0: string) => void;
}

export type PushNotificationEventName =
  "notification" | "localNotification" | "register" | "registrationError";

export interface PushNotificationPermissions {
  alert: boolean;
  badge: boolean;
  sound: boolean;
}

export interface ActionSheetIOSOptions {
  options: string[];
  cancelButtonIndex?: number;
  destructiveButtonIndex?: number | number[] | null;
  title?: string;
  message?: string;
  anchor?: number;
  tintColor?: string;
  cancelButtonTintColor?: string;
  disabledButtonTintColor?: string;
  disabledButtonIndices?: number[];
  userInterfaceStyle?: string;
}

export interface PlatformStatic {
  OS: string;
  Version: number | string;
  isTesting: boolean;
  isDisableAnimations: boolean;
  isTV: boolean;
  select: <T = any>(arg0: { [platform: string]: any }) => T;
  constants: {
    Version: number | string;
    isTesting: boolean;
    isDisableAnimations?: boolean;
    reactNativeVersion: {
      major: number;
      minor: number;
      patch: number;
      prerelease: string | null;
    };
  };
}

export interface StyleSheetStatic {
  readonly hairlineWidth: number;
  create: <T>(arg0: T) => T;
  flatten: (arg0: any) => any;
  compose: (arg0: any, arg1: any) => any;
  setStyleAttributePreprocessor: (arg0: string, arg1: (arg0: any) => any) => void;
  absoluteFill: ViewStyle;
  absoluteFillObject: ViewStyle;
}

export interface DeviceEventEmitterStatic {
  addListener: (
    arg0: string,
    arg1: (...arg0: any[]) => any,
    arg2?: any
  ) => { remove: () => void };
  emit: (arg0: string, ...arg1: any[]) => void;
  listenerCount: (arg0: string) => number;
  removeAllListeners: (arg0?: string | null) => void;
}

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
  poly: (arg0: number) => EasingFunction;
  back: (arg0?: number) => EasingFunction;
  elastic: (arg0?: number) => EasingFunction;
  bezier: (arg0: number, arg1: number, arg2: number, arg3: number) => EasingFunction;
  in: (arg0: EasingFunction) => EasingFunction;
  out: (arg0: EasingFunction) => EasingFunction;
  inOut: (arg0: EasingFunction) => EasingFunction;
}

export type EasingFunction = (arg0: number) => number;

export interface ImageBackgroundProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  source?: ImageSourcePropType;
  srcSet?: string;
  crossOrigin?: string;
  referrerPolicy?: string;
  src?: string;
  style?: StyleProp<ImageStyle>;
  ref?: any;
  width?: number;
  height?: number;
  alt?: string;
  blurRadius?: number;
  defaultSource?: any;
  fadeDuration?: number;
  resizeMode?: "cover" | "contain" | "stretch" | "repeat" | "center" | "none";
  tintColor?: ColorValue;
  onLoad?: (arg0: any) => any;
  onLoadStart?: () => any;
  onLoadEnd?: () => any;
  onError?: (arg0: any) => any;
  onProgress?: (arg0: any) => any;
  imageStyle?: StyleProp<ImageStyle>;
  imageRef?: any;
}

export type ImageSourcePropType =
  ImageRequireSource | ImageURISource | readonly ImageURISource[];
export type ImageRequireSource = number;

export interface ImageURISource {
  readonly uri?: string;
  readonly bundle?: string;
  readonly method?: string;
  readonly headers?: { [key: string]: string };
  readonly body?: string;
  readonly cache?: "default" | "reload" | "force-cache" | "only-if-cached";
  readonly width?: number;
  readonly height?: number;
  readonly scale?: number;
}

export interface ImageStyle {
  [name: string]: any;
  shadowColor?: ColorValue;
  shadowOffset?: { width?: number; height?: number };
  shadowOpacity?: number;
  shadowRadius?: number;
  transform?: string | readonly TransformItem[];
  transformOrigin?: string | readonly (string | number)[];
  backfaceVisibility?: string;
  backgroundColor?: ColorValue;
  borderColor?: ColorValue;
  borderCurve?: string;
  borderBottomColor?: ColorValue;
  borderEndColor?: ColorValue;
  borderLeftColor?: ColorValue;
  borderRightColor?: ColorValue;
  borderStartColor?: ColorValue;
  borderTopColor?: ColorValue;
  borderBlockColor?: ColorValue;
  borderBlockEndColor?: ColorValue;
  borderBlockStartColor?: ColorValue;
  borderRadius?: string | number;
  borderBottomEndRadius?: string | number;
  borderBottomLeftRadius?: string | number;
  borderBottomRightRadius?: string | number;
  borderBottomStartRadius?: string | number;
  borderEndEndRadius?: string | number;
  borderEndStartRadius?: string | number;
  borderStartEndRadius?: string | number;
  borderStartStartRadius?: string | number;
  borderTopEndRadius?: string | number;
  borderTopLeftRadius?: string | number;
  borderTopRightRadius?: string | number;
  borderTopStartRadius?: string | number;
  borderStyle?: string;
  borderWidth?: number;
  borderBottomWidth?: number;
  borderEndWidth?: number;
  borderLeftWidth?: number;
  borderRightWidth?: number;
  borderStartWidth?: number;
  borderTopWidth?: number;
  opacity?: number;
  outlineColor?: ColorValue;
  outlineOffset?: number;
  outlineStyle?: string;
  outlineWidth?: number;
  elevation?: number;
  pointerEvents?: string;
  cursor?: string;
  boxShadow?: string | readonly any[];
  filter?: string | readonly any[];
  mixBlendMode?: string;
  backgroundImage?: string | readonly any[];
  experimental_backgroundImage?: string | readonly any[];
  backgroundSize?: string | readonly any[];
  experimental_backgroundSize?: string | readonly any[];
  backgroundPosition?: string | readonly any[];
  experimental_backgroundPosition?: string | readonly any[];
  backgroundRepeat?: string | readonly any[];
  experimental_backgroundRepeat?: string | readonly any[];
  isolation?: string;
  display?: string;
  width?: number | string | null;
  height?: number | string | null;
  bottom?: number | string | null;
  end?: number | string | null;
  left?: number | string | null;
  right?: number | string | null;
  start?: number | string | null;
  top?: number | string | null;
  inset?: number | string | null;
  insetBlock?: number | string | null;
  insetBlockEnd?: number | string | null;
  insetBlockStart?: number | string | null;
  insetInline?: number | string | null;
  insetInlineEnd?: number | string | null;
  insetInlineStart?: number | string | null;
  minWidth?: number | string | null;
  maxWidth?: number | string | null;
  minHeight?: number | string | null;
  maxHeight?: number | string | null;
  margin?: number | string | null;
  marginBlock?: number | string | null;
  marginBlockEnd?: number | string | null;
  marginBlockStart?: number | string | null;
  marginBottom?: number | string | null;
  marginEnd?: number | string | null;
  marginHorizontal?: number | string | null;
  marginInline?: number | string | null;
  marginInlineEnd?: number | string | null;
  marginInlineStart?: number | string | null;
  marginLeft?: number | string | null;
  marginRight?: number | string | null;
  marginStart?: number | string | null;
  marginTop?: number | string | null;
  marginVertical?: number | string | null;
  padding?: number | string | null;
  paddingBlock?: number | string | null;
  paddingBlockEnd?: number | string | null;
  paddingBlockStart?: number | string | null;
  paddingBottom?: number | string | null;
  paddingEnd?: number | string | null;
  paddingHorizontal?: number | string | null;
  paddingInline?: number | string | null;
  paddingInlineEnd?: number | string | null;
  paddingInlineStart?: number | string | null;
  paddingLeft?: number | string | null;
  paddingRight?: number | string | null;
  paddingStart?: number | string | null;
  paddingTop?: number | string | null;
  paddingVertical?: number | string | null;
  position?: string;
  flexDirection?: string;
  flexWrap?: string;
  justifyContent?: string;
  alignItems?: string;
  alignSelf?: string;
  alignContent?: string;
  overflow?: string;
  flex?: number;
  flexGrow?: number;
  flexShrink?: number;
  flexBasis?: string | number;
  aspectRatio?: string | number;
  boxSizing?: string;
  zIndex?: number;
  direction?: string;
  rowGap?: string | number;
  columnGap?: string | number;
  gap?: string | number;
  resizeMode?: string;
  objectFit?: string;
  tintColor?: ColorValue;
  overlayColor?: ColorValue;
}

export type VirtualizedListProps<T = any> = ListProps<T> & {
  data?: any;
  getItemLayout?: (arg0: any, arg1: number) => ItemLayout;
  getItem: (arg0: any, arg1: number) => T;
  getItemCount: (arg0: any) => number;
};

export interface ItemLayout {
  length: number;
  offset: number;
  index: number;
}

export type ListProps<T = any> = ListBase<T> & {
  renderItem?: ((arg0: { item: T; index: number; separators: any }) => any) | null;
};
export type ListBase<T = any> = {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  refreshControl?: any;
  innerViewRef?:
    { current: ViewInstance | null } | ((arg0: ViewInstance | null) => void) | null;
  horizontal?: boolean | null;
  contentContainerStyle?: StyleProp<ViewStyle>;
  contentOffset?: { x: number; y: number };
  onScroll?: ScrollHandler;
  onScrollBeginDrag?: ScrollHandler;
  onScrollEndDrag?: ScrollHandler;
  onMomentumScrollBegin?: ScrollHandler;
  onMomentumScrollEnd?: ScrollHandler;
  onContentSizeChange?: (arg0: number, arg1: number) => any;
  scrollEnabled?: boolean;
  scrollEventThrottle?: number;
  pagingEnabled?: boolean;
  decelerationRate?: "fast" | "normal" | number;
  showsHorizontalScrollIndicator?: boolean;
  showsVerticalScrollIndicator?: boolean;
  keyboardDismissMode?: "none" | "on-drag" | "interactive";
  onKeyboardWillShow?: (arg0: KeyboardEvent) => void;
  onKeyboardWillHide?: (arg0: KeyboardEvent) => void;
  onKeyboardDidShow?: (arg0: KeyboardEvent) => void;
  onKeyboardDidHide?: (arg0: KeyboardEvent) => void;
  keyboardShouldPersistTaps?: "always" | "never" | "handled" | boolean;
  nestedScrollEnabled?: boolean;
  overScrollMode?: "auto" | "always" | "never";
  persistentScrollbar?: boolean;
  snapToAlignment?: "start" | "center" | "end";
  snapToInterval?: number;
  snapToOffsets?: readonly number[];
  snapToStart?: boolean;
  snapToEnd?: boolean;
  stickyHeaderIndices?: readonly number[];
  ref?: any;
  extraData?: any;
  onEndReached?: ((arg0: { distanceFromEnd: number }) => any) | null;
  onEndReachedThreshold?: number | null;
  onScrollToIndexFailed?: (arg0: {
    index: number;
    highestMeasuredFrameIndex: number;
    averageItemLength: number;
  }) => any;
  onViewableItemsChanged?:
    ((arg0: { viewableItems: ViewToken<T>[]; changed: ViewToken<T>[] }) => any) | null;
  viewabilityConfig?: any;
  onRefresh?: (() => any) | null;
  refreshing?: boolean | null;
  inverted?: boolean | null;
  keyExtractor?: ((arg0: T, arg1: number) => string) | null;
  ItemSeparatorComponent?: any;
  ListEmptyComponent?: any;
  ListHeaderComponent?: any;
  ListFooterComponent?: any;
  ListHeaderComponentStyle?: StyleProp<ViewStyle>;
  ListFooterComponentStyle?: StyleProp<ViewStyle>;
  initialNumToRender?: number;
  initialScrollIndex?: number | null;
  maxToRenderPerBatch?: number;
  updateCellsBatchingPeriod?: number;
  windowSize?: number;
};
export type ViewInstance = HostInstance;
export type ScrollHandler = (arg0: NativeSyntheticEvent<NativeScrollEvent>) => any;

export interface NativeScrollEvent {
  contentOffset: { x: number; y: number };
  contentSize: { width: number; height: number };
  layoutMeasurement: { width: number; height: number };
}

export type ViewToken<T = any> = {
  item: T;
  key: string;
  index: number | null;
  isViewable: boolean;
  section?: any;
};
export type FlatListProps<T = any> = ListProps<T> & {
  data: readonly T[] | null | undefined;
  ListItemComponent?: any;
  getItemLayout?: (arg0: any, arg1: number) => ItemLayout;
  numColumns?: number;
  columnWrapperStyle?: StyleProp<ViewStyle>;
};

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

export interface ScrollViewProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  refreshControl?: any;
  innerViewRef?:
    { current: ViewInstance | null } | ((arg0: ViewInstance | null) => void) | null;
  horizontal?: boolean | null;
  contentContainerStyle?: StyleProp<ViewStyle>;
  contentOffset?: { x: number; y: number };
  onScroll?: ScrollHandler;
  onScrollBeginDrag?: ScrollHandler;
  onScrollEndDrag?: ScrollHandler;
  onMomentumScrollBegin?: ScrollHandler;
  onMomentumScrollEnd?: ScrollHandler;
  onContentSizeChange?: (arg0: number, arg1: number) => any;
  scrollEnabled?: boolean;
  scrollEventThrottle?: number;
  pagingEnabled?: boolean;
  decelerationRate?: "fast" | "normal" | number;
  showsHorizontalScrollIndicator?: boolean;
  showsVerticalScrollIndicator?: boolean;
  keyboardDismissMode?: "none" | "on-drag" | "interactive";
  onKeyboardWillShow?: (arg0: KeyboardEvent) => void;
  onKeyboardWillHide?: (arg0: KeyboardEvent) => void;
  onKeyboardDidShow?: (arg0: KeyboardEvent) => void;
  onKeyboardDidHide?: (arg0: KeyboardEvent) => void;
  keyboardShouldPersistTaps?: "always" | "never" | "handled" | boolean;
  nestedScrollEnabled?: boolean;
  overScrollMode?: "auto" | "always" | "never";
  persistentScrollbar?: boolean;
  snapToAlignment?: "start" | "center" | "end";
  snapToInterval?: number;
  snapToOffsets?: readonly number[];
  snapToStart?: boolean;
  snapToEnd?: boolean;
  stickyHeaderIndices?: readonly number[];
}

export interface RefreshControlProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  refreshing: boolean;
  onRefresh?: () => any;
  colors?: readonly ColorValue[];
  enabled?: boolean;
  tintColor?: ColorValue;
  progressBackgroundColor?: ColorValue;
  progressViewOffset?: number;
  size?: "default" | "large";
  title?: string;
  titleColor?: ColorValue;
}

export interface SwitchProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<ViewStyle>;
  ref?: { current: any } | ((arg0: any) => any) | null;
  value?: boolean;
  disabled?: boolean;
  thumbColor?: ColorValue;
  trackColor?: { false?: ColorValue | null; true?: ColorValue | null };
  ios_backgroundColor?: ColorValue;
  onValueChange?: ((arg0: boolean) => any) | null;
  onChange?: ((arg0: { nativeEvent: { value: boolean } }) => any) | null;
}

export interface TextInputProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: StyleProp<TextStyle>;
  ref?: any;
  value?: string;
  defaultValue?: string;
  placeholder?: string;
  placeholderTextColor?: ColorValue;
  editable?: boolean;
  readOnly?: boolean;
  secureTextEntry?: boolean;
  multiline?: boolean;
  numberOfLines?: number;
  rows?: number;
  maxLength?: number;
  autoFocus?: boolean;
  autoCapitalize?: "none" | "sentences" | "words" | "characters";
  autoComplete?: string;
  autoCorrect?: boolean;
  keyboardType?: string;
  inputMode?: string;
  enterKeyHint?: string;
  returnKeyType?: string;
  returnKeyLabel?: string;
  blurOnSubmit?: boolean;
  submitBehavior?: "submit" | "blurAndSubmit" | "newline";
  selectTextOnFocus?: boolean;
  caretHidden?: boolean;
  allowFontScaling?: boolean;
  textAlign?: "start" | "center" | "end" | "left" | "right";
  textAlignVertical?: "auto" | "top" | "bottom" | "center";
  scrollEnabled?: boolean;
  showSoftInputOnFocus?: boolean;
  selection?: { start: number; end?: number };
  selectionColor?: ColorValue;
  cursorColor?: ColorValue | null;
  underlineColorAndroid?: ColorValue | null;
  onChange?: (arg0: { nativeEvent: { text: string } }) => any;
  onChangeText?: (arg0: string) => any;
  onSubmitEditing?: (arg0: { nativeEvent: { text: string } }) => any;
  onEndEditing?: (arg0: any) => any;
  onKeyPress?: (arg0: any) => any;
  onSelectionChange?: (arg0: any) => any;
  onContentSizeChange?: (arg0: any) => any;
}

export interface TextStyle {
  [name: string]: any;
  shadowColor?: ColorValue;
  shadowOffset?: { width?: number; height?: number };
  shadowOpacity?: number;
  shadowRadius?: number;
  transform?: string | readonly TransformItem[];
  transformOrigin?: string | readonly (string | number)[];
  backfaceVisibility?: string;
  backgroundColor?: ColorValue;
  borderColor?: ColorValue;
  borderCurve?: string;
  borderBottomColor?: ColorValue;
  borderEndColor?: ColorValue;
  borderLeftColor?: ColorValue;
  borderRightColor?: ColorValue;
  borderStartColor?: ColorValue;
  borderTopColor?: ColorValue;
  borderBlockColor?: ColorValue;
  borderBlockEndColor?: ColorValue;
  borderBlockStartColor?: ColorValue;
  borderRadius?: string | number;
  borderBottomEndRadius?: string | number;
  borderBottomLeftRadius?: string | number;
  borderBottomRightRadius?: string | number;
  borderBottomStartRadius?: string | number;
  borderEndEndRadius?: string | number;
  borderEndStartRadius?: string | number;
  borderStartEndRadius?: string | number;
  borderStartStartRadius?: string | number;
  borderTopEndRadius?: string | number;
  borderTopLeftRadius?: string | number;
  borderTopRightRadius?: string | number;
  borderTopStartRadius?: string | number;
  borderStyle?: string;
  borderWidth?: number;
  borderBottomWidth?: number;
  borderEndWidth?: number;
  borderLeftWidth?: number;
  borderRightWidth?: number;
  borderStartWidth?: number;
  borderTopWidth?: number;
  opacity?: number;
  outlineColor?: ColorValue;
  outlineOffset?: number;
  outlineStyle?: string;
  outlineWidth?: number;
  elevation?: number;
  pointerEvents?: string;
  cursor?: string;
  boxShadow?: string | readonly any[];
  filter?: string | readonly any[];
  mixBlendMode?: string;
  backgroundImage?: string | readonly any[];
  experimental_backgroundImage?: string | readonly any[];
  backgroundSize?: string | readonly any[];
  experimental_backgroundSize?: string | readonly any[];
  backgroundPosition?: string | readonly any[];
  experimental_backgroundPosition?: string | readonly any[];
  backgroundRepeat?: string | readonly any[];
  experimental_backgroundRepeat?: string | readonly any[];
  isolation?: string;
  display?: string;
  width?: number | string | null;
  height?: number | string | null;
  bottom?: number | string | null;
  end?: number | string | null;
  left?: number | string | null;
  right?: number | string | null;
  start?: number | string | null;
  top?: number | string | null;
  inset?: number | string | null;
  insetBlock?: number | string | null;
  insetBlockEnd?: number | string | null;
  insetBlockStart?: number | string | null;
  insetInline?: number | string | null;
  insetInlineEnd?: number | string | null;
  insetInlineStart?: number | string | null;
  minWidth?: number | string | null;
  maxWidth?: number | string | null;
  minHeight?: number | string | null;
  maxHeight?: number | string | null;
  margin?: number | string | null;
  marginBlock?: number | string | null;
  marginBlockEnd?: number | string | null;
  marginBlockStart?: number | string | null;
  marginBottom?: number | string | null;
  marginEnd?: number | string | null;
  marginHorizontal?: number | string | null;
  marginInline?: number | string | null;
  marginInlineEnd?: number | string | null;
  marginInlineStart?: number | string | null;
  marginLeft?: number | string | null;
  marginRight?: number | string | null;
  marginStart?: number | string | null;
  marginTop?: number | string | null;
  marginVertical?: number | string | null;
  padding?: number | string | null;
  paddingBlock?: number | string | null;
  paddingBlockEnd?: number | string | null;
  paddingBlockStart?: number | string | null;
  paddingBottom?: number | string | null;
  paddingEnd?: number | string | null;
  paddingHorizontal?: number | string | null;
  paddingInline?: number | string | null;
  paddingInlineEnd?: number | string | null;
  paddingInlineStart?: number | string | null;
  paddingLeft?: number | string | null;
  paddingRight?: number | string | null;
  paddingStart?: number | string | null;
  paddingTop?: number | string | null;
  paddingVertical?: number | string | null;
  position?: string;
  flexDirection?: string;
  flexWrap?: string;
  justifyContent?: string;
  alignItems?: string;
  alignSelf?: string;
  alignContent?: string;
  overflow?: string;
  flex?: number;
  flexGrow?: number;
  flexShrink?: number;
  flexBasis?: string | number;
  aspectRatio?: string | number;
  boxSizing?: string;
  zIndex?: number;
  direction?: string;
  rowGap?: string | number;
  columnGap?: string | number;
  gap?: string | number;
  color?: ColorValue;
  fontFamily?: string;
  fontSize?: number;
  fontStyle?: string;
  fontWeight?: string | number;
  fontVariant?: string | readonly string[];
  fontVariationSettings?: any;
  textShadowOffset?: { width: number; height: number };
  textShadowRadius?: number;
  textShadowColor?: ColorValue;
  letterSpacing?: number;
  lineHeight?: number;
  textAlign?: string;
  textAlignVertical?: string;
  includeFontPadding?: boolean;
  textDecorationLine?: string;
  textDecorationStyle?: string;
  textDecorationColor?: ColorValue;
  textTransform?: string;
  userSelect?: string;
  verticalAlign?: string;
  writingDirection?: string;
}

export type TextInputInstance = HostInstance;

export interface ButtonProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: any;
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
  title: string;
  color?: ColorValue;
  touchSoundDisabled?: boolean;
}

export interface PressableProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
  style?:
    StyleProp<ViewStyle> | ((arg0: PressableStateCallbackType) => StyleProp<ViewStyle>);
  children?: any;
}

export interface PressableStateCallbackType {
  readonly pressed: boolean;
}

export interface TouchableProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: any;
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
  activeOpacity?: number;
  underlayColor?: ColorValue | null;
  delayPressIn?: number | null;
  delayPressOut?: number | null;
  onShowUnderlay?: (() => any) | null;
  onHideUnderlay?: (() => any) | null;
}

export interface TextProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: any;
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
  numberOfLines?: number;
  ellipsizeMode?: "clip" | "head" | "middle" | "tail";
  allowFontScaling?: boolean;
  maxFontSizeMultiplier?: number | null;
  adjustsFontSizeToFit?: boolean;
  minimumFontScale?: number;
  selectable?: boolean;
  selectionColor?: ColorValue;
  textBreakStrategy?: "simple" | "highQuality" | "balanced";
  onTextLayout?: (arg0: any) => any;
}

export interface UIManagerStatic {
  measure: (arg0: number, arg1: MeasureOnSuccessCallback) => void;
  measureInWindow: (arg0: number, arg1: MeasureInWindowOnSuccessCallback) => void;
  measureLayout: (
    arg0: number,
    arg1: number,
    arg2: (arg0: any) => void,
    arg3: MeasureInWindowOnSuccessCallback
  ) => void;
  getViewManagerConfig: (arg0: string) => ViewManagerConfig | null;
  hasViewManagerConfig: (arg0: string) => boolean;
  dispatchViewManagerCommand: (
    arg0: any,
    arg1: string | number,
    arg2?: readonly any[]
  ) => void;
  measureLayoutRelativeToParent: (
    arg0: number,
    arg1: () => void,
    arg2: MeasureInWindowOnSuccessCallback
  ) => void;
  viewIsDescendantOf: (
    arg0: number,
    arg1: number,
    arg2: (arg0: boolean[]) => void
  ) => void;
  findSubviewIn: (
    arg0: number,
    arg1: readonly number[],
    arg2: (arg0: number, arg1: number, arg2: number, arg3: number, arg4: number) => void
  ) => void;
  sendAccessibilityEvent: (arg0: number, arg1: number) => void;
  setLayoutAnimationEnabledExperimental: (arg0: boolean) => void;
}

export interface ViewManagerConfig {
  uiViewClassName: string;
  Commands: Record<string, number | string>;
  validAttributes?: Record<string, unknown>;
}

export interface PressabilityConfig {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: any;
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
  blockNativeResponder?: boolean | null;
  delayPressIn?: number | null;
  delayPressOut?: number | null;
}

export interface PanResponderCallbacks {
  onStartShouldSetPanResponderCapture?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => boolean;
  onStartShouldSetPanResponder?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => boolean;
  onMoveShouldSetPanResponderCapture?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => boolean;
  onMoveShouldSetPanResponder?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => boolean;
  onPanResponderStart?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderMove?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderGrant?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderEnd?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderRelease?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderReject?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderTerminate?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => any;
  onPanResponderTerminationRequest?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => boolean;
  onShouldBlockNativeResponder?: (
    arg0: GestureResponderEvent,
    arg1: PanResponderGestureState
  ) => boolean;
}

export interface PanResponderGestureState {
  stateID: number;
  moveX: number;
  moveY: number;
  x0: number;
  y0: number;
  dx: number;
  dy: number;
  vx: number;
  vy: number;
  numberActiveTouches: number;
}

export interface PanResponderInstance {
  getInteractionHandle: () => number | undefined;
  panHandlers: GestureResponderHandlers;
}

export interface GestureResponderHandlers {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
}

export interface LayoutAnimationStatic {
  Types: {
    linear: "linear";
    easeIn: "easeIn";
    easeOut: "easeOut";
    easeInEaseOut: "easeInEaseOut";
    keyboard: "keyboard";
    spring: "spring";
  };
  Properties: {
    opacity: "opacity";
    scaleX: "scaleX";
    scaleY: "scaleY";
    scaleXY: "scaleXY";
  };
  Presets: {
    linear: LayoutAnimationConfig;
    spring: LayoutAnimationConfig;
    easeInEaseOut: LayoutAnimationConfig;
  };
  configureNext: (
    arg0: LayoutAnimationConfig,
    arg1?: () => void,
    arg2?: () => void
  ) => void;
  create: (
    arg0: number,
    arg1?: LayoutAnimationType,
    arg2?: LayoutAnimationProperty
  ) => LayoutAnimationConfig;
  linear: (arg0?: () => void) => void;
  easeInEaseOut: (arg0?: () => void) => void;
  spring: (arg0?: () => void) => void;
  setEnabled: (arg0: boolean) => void;
  checkConfig: (...arg0: any[]) => void;
}

export interface LayoutAnimationConfig {
  duration: number;
  create?: LayoutAnimationAnim;
  update?: LayoutAnimationAnim;
  delete?: LayoutAnimationAnim;
}

export interface LayoutAnimationAnim {
  type?: LayoutAnimationType;
  property?: LayoutAnimationProperty;
  duration?: number;
  delay?: number;
  springDamping?: number;
  initialVelocity?: number;
}

export type LayoutAnimationType =
  "linear" | "easeIn" | "easeOut" | "easeInEaseOut" | "keyboard" | "spring";
export type LayoutAnimationProperty = "opacity" | "scaleX" | "scaleY" | "scaleXY";

export interface AppRegistryStatic {
  registerComponent: (arg0: string, arg1: ComponentProvider, arg2?: boolean) => string;
  registerSection: (arg0: string, arg1: ComponentProvider) => any;
  registerRunnable: (arg0: string, arg1: Runnable) => string;
  registerConfig: (arg0: AppConfig[]) => void;
  getAppKeys: () => string[];
  getRunnable: (arg0: string) => Runnable | null | undefined;
  getSectionKeys: () => string[];
  getSections: () => Runnables;
  getRegistry: () => Registry;
  runApplication: (arg0: string, arg1: AppParameters, arg2?: number) => void;
  setSurfaceProps: (arg0: string, arg1: AppParameters, arg2?: number) => void;
  registerHeadlessTask: (arg0: string, arg1: TaskProvider) => void;
  registerCancellableHeadlessTask: (
    arg0: string,
    arg1: TaskProvider,
    arg2: () => () => void
  ) => void;
  startHeadlessTask: (arg0: number, arg1: string, arg2: any) => void;
  cancelHeadlessTask: (arg0: number, arg1: string) => void;
  unmountApplicationComponentAtRootTag: (arg0: any) => void;
  setWrapperComponentProvider: (arg0: unknown) => void;
  setRootViewStyleProvider: (arg0: unknown) => void;
  setComponentProviderInstrumentationHook: (arg0: unknown) => void;
}

export type ComponentProvider = () => any;
export type Runnable = (arg0: AppParameters, arg1: number) => any;

export interface AppParameters {
  rootTag: any;
  initialProps?: any;
  fabric?: boolean;
}

export interface AppConfig {
  appKey: string;
  component?: ComponentProvider;
  run?: Runnable;
  section?: boolean;
}

export type Runnables = Record<string, Runnable>;

export interface Registry {
  sections: readonly string[];
  runnables: Runnables;
}

export type TaskProvider = () => (arg0: any) => Promise<any>;
export type VirtualizedSectionListProps = SectionListProps & {
  getItem: (arg0: any, arg1: number) => any;
  getItemCount: (arg0: any) => number;
};
export type SectionListProps<T = any> = ListBase<T> & {
  sections: readonly any[];
  renderSectionHeader?: ((arg0: { section: any }) => any) | null;
  renderSectionFooter?: ((arg0: { section: any }) => any) | null;
  renderItem?:
    ((arg0: { item: T; index: number; section: any; separators: any }) => any) | null;
  getItemLayout?: (arg0: any, arg1: number) => ItemLayout;
  SectionSeparatorComponent?: any;
  stickySectionHeadersEnabled?: boolean;
};

export interface TargetedEvent {
  readonly target: number;
}

export type BlurEvent = NativeSyntheticEvent<TargetedEvent>;
export type FocusEvent = NativeSyntheticEvent<TargetedEvent>;

export interface KeyEvent {
  readonly key: string;
  readonly code: string;
  readonly altKey: boolean;
  readonly ctrlKey: boolean;
  readonly metaKey: boolean;
  readonly shiftKey: boolean;
  readonly repeat?: boolean;
  readonly isComposing?: boolean;
}

export type KeyDownEvent = NativeSyntheticEvent<KeyEvent>;
export type KeyUpEvent = NativeSyntheticEvent<KeyEvent>;
export type MouseEvent = NativeSyntheticEvent<{
  readonly clientX: number;
  readonly clientY: number;
  readonly pageX: number;
  readonly pageY: number;
  readonly timestamp: number;
}>;

export interface NativeUIEvent {
  readonly detail: number;
}

export interface NativeMouseEvent {
  readonly detail: number;
  readonly screenX: number;
  readonly screenY: number;
  readonly pageX: number;
  readonly pageY: number;
  readonly clientX: number;
  readonly clientY: number;
  readonly x: number;
  readonly y: number;
  readonly ctrlKey: boolean;
  readonly shiftKey: boolean;
  readonly altKey: boolean;
  readonly metaKey: boolean;
  readonly button: number;
  readonly buttons: number;
  readonly relatedTarget: null | number | HostInstance;
  readonly offsetX: number;
  readonly offsetY: number;
}

export type ScrollEvent = NativeSyntheticEvent<NativeScrollEvent>;
export type SwitchChangeEvent = NativeSyntheticEvent<{
  readonly target: number;
  readonly value: boolean;
}>;
export type DrawerSlideEvent = NativeSyntheticEvent<{ readonly offset: number }>;
export type ImageErrorEvent = NativeSyntheticEvent<{ readonly error: string }>;
export type ImageLoadEvent = NativeSyntheticEvent<{
  readonly source: { height: number; width: number; uri: string };
}>;
export type ImageProgressEventIOS = NativeSyntheticEvent<{
  readonly loaded: number;
  readonly total: number;
}>;
export type TextLayoutEvent = NativeSyntheticEvent<{
  readonly lines: {
    readonly x: number;
    readonly y: number;
    readonly width: number;
    readonly height: number;
    readonly ascender: number;
    readonly capHeight: number;
    readonly descender: number;
    readonly text: string;
    readonly xHeight: number;
  }[];
}>;
export type TextInputBlurEvent = BlurEvent;
export type TextInputFocusEvent = FocusEvent;
export type TextInputChangeEvent = NativeSyntheticEvent<{
  readonly eventCount: number;
  readonly target: number;
  readonly text: string;
  readonly selection?: { start: number; end: number };
}>;
export type TextInputContentSizeChangeEvent = NativeSyntheticEvent<{
  readonly target: number;
  readonly contentSize: { readonly width: number; readonly height: number };
}>;
export type TextInputEndEditingEvent = NativeSyntheticEvent<{
  readonly target: number;
  readonly eventCount: number;
  readonly text: string;
}>;
export type TextInputSubmitEditingEvent = NativeSyntheticEvent<{
  readonly target: number;
  readonly eventCount: number;
  readonly text: string;
}>;
export type TextInputKeyPressEvent = NativeSyntheticEvent<{
  readonly key: string;
  readonly target?: number;
  readonly eventCount: number;
}>;
export type TextInputSelectionChangeEvent = NativeSyntheticEvent<{
  readonly target: number;
  readonly selection: { start: number; end: number };
}>;
export type AccessibilityActionEvent = NativeSyntheticEvent<{
  readonly actionName: string;
}>;

export interface AccessibilityActionInfo {
  readonly name: string;
  readonly label?: string;
}

export type AccessibilityRole = string;

export interface AccessibilityState {
  disabled?: boolean;
  selected?: boolean;
  checked?: boolean | "mixed";
  busy?: boolean;
  expanded?: boolean;
}

export interface AccessibilityValue {
  readonly min?: number;
  readonly max?: number;
  readonly now?: number;
  readonly text?: string;
}

export type AlertType = "default" | "plain-text" | "secure-text" | "login-password";
export type AlertButtonStyle = "default" | "cancel" | "destructive";
export type AppStateEvent = "change" | "memoryWarning" | "blur" | "focus";
export type AssetDestPathResolver = "android" | "generic";
export type AutoCapitalize = "none" | "sentences" | "words" | "characters";
export type BackPressEventName = "backPress" | "hardwareBackPress";
export type SubmitBehavior = "submit" | "blurAndSubmit" | "newline";
export type InputModeOptions =
  "none" | "text" | "decimal" | "numeric" | "tel" | "search" | "email" | "url";
export type KeyboardTypeOptions =
  | "default"
  | "email-address"
  | "numeric"
  | "phone-pad"
  | "number-pad"
  | "decimal-pad"
  | "url"
  | "ascii-capable"
  | "numbers-and-punctuation"
  | "name-phone-pad"
  | "twitter"
  | "web-search"
  | "ascii-capable-number-pad"
  | "visible-password";
export type EnterKeyHintTypeOptions =
  "done" | "go" | "next" | "search" | "send" | "previous" | "enter";
export type ReturnKeyTypeOptions =
  | "done"
  | "go"
  | "next"
  | "search"
  | "send"
  | "default"
  | "emergency-call"
  | "google"
  | "join"
  | "route"
  | "yahoo"
  | "none"
  | "previous";
export type KeyboardEventEasing =
  "easeIn" | "easeInEaseOut" | "easeOut" | "linear" | "keyboard";
export type KeyboardEventName =
  | "keyboardWillShow"
  | "keyboardDidShow"
  | "keyboardWillHide"
  | "keyboardDidHide"
  | "keyboardWillChangeFrame"
  | "keyboardDidChangeFrame";
export type PlatformOSType = "ios" | "android" | "macos" | "windows" | "web" | "native";
export type StatusBarAnimation = "none" | "fade" | "slide";
export type ImageResizeMode =
  "center" | "contain" | "cover" | "repeat" | "stretch" | "none";
export type ImageSource =
  ImageRequireSource | ImageURISource | readonly ImageURISource[];

export interface ImageSize {
  width: number;
  height: number;
}

export interface ImageResolvedAssetSource {
  readonly height: number;
  readonly width: number;
  readonly scale: number;
  readonly uri: string;
}

export interface PressableAndroidRippleConfig {
  color?: ColorValue;
  borderless?: boolean;
  radius?: number;
  foreground?: boolean;
  alpha?: number;
}

export type DimensionValue = number | string | "auto" | null;
export type CursorValue = "auto" | "pointer";
export type ProcessedColorValue = number;

export interface EdgeInsetsValue {
  top: number;
  left: number;
  right: number;
  bottom: number;
}

export interface EdgeInsetsProp {
  top?: number;
  left?: number;
  right?: number;
  bottom?: number;
}

export interface PointValue {
  x: number;
  y: number;
}

export interface BoxShadowValue {
  offsetX: number | string;
  offsetY: number | string;
  color?: ColorValue;
  blurRadius?: number | string;
  spreadDistance?: number | string;
  inset?: boolean;
}

export interface DropShadowValue {
  offsetX: number | string;
  offsetY: number | string;
  standardDeviation?: number | string;
  color?: ColorValue;
}

export type FilterFunction =
  | { brightness: number | string }
  | { blur: number | string }
  | { contrast: number | string }
  | { grayscale: number | string }
  | { hueRotate: number | string }
  | { invert: number | string }
  | { opacity: number | string }
  | { saturate: number | string }
  | { sepia: number | string }
  | { dropShadow: DropShadowValue | string };

export interface DisplayMetrics {
  width: number;
  height: number;
  scale: number;
  fontScale: number;
}

export interface DisplayMetricsAndroid {
  width: number;
  height: number;
  scale: number;
  fontScale: number;
  densityDpi: number;
}

export interface DimensionsPayload {
  window?: DisplayMetrics;
  screen?: DisplayMetrics;
  windowPhysicalPixels?: DisplayMetricsAndroid;
  screenPhysicalPixels?: DisplayMetricsAndroid;
}

export interface ShareAction {
  action: "sharedAction" | "dismissedAction";
  activityType?: string | null;
}

export interface ShareOptions {
  dialogTitle?: string;
  excludedActivityTypes?: string[];
  tintColor?: ColorValue;
  subject?: string;
  anchor?: number;
}

export type ShareContent =
  | { title?: string; url: string; message?: string }
  | { title?: string; url?: string; message: string };

export interface Separators {
  highlight: () => void;
  unhighlight: () => void;
  updateProps: (arg0: "leading" | "trailing", arg1: any) => void;
}

export type ListRenderItemInfo<ItemT = any> = {
  item: ItemT;
  index: number;
  separators: Separators;
};
export type ListRenderItem<ItemT = any> = (arg0: ListRenderItemInfo<ItemT>) => any;

export interface ListViewToken {
  item: any;
  key: string;
  index?: number;
  isViewable: boolean;
  section?: any;
}

export type SectionBase<ItemT = any> = {
  data: readonly ItemT[];
  key?: string;
  renderItem?: (arg0: any) => any;
  ItemSeparatorComponent?: any;
  keyExtractor?: (arg0: ItemT, arg1: number) => string;
};
export type SectionListRenderItemInfo<ItemT = any, SectionT = any> = {
  item: ItemT;
  index: number;
  separators: Separators;
  section: SectionBase<ItemT> & SectionT;
};
export type SectionListRenderItem<ItemT = any, SectionT = any> = (
  arg0: SectionListRenderItemInfo<ItemT, SectionT>
) => any;
export type SectionListData<ItemT = any, SectionT = any> = SectionBase<ItemT> &
  SectionT;

export interface ScrollToLocationParamsType {
  animated?: boolean;
  itemIndex: number;
  sectionIndex: number;
  viewOffset?: number;
  viewPosition?: number;
}

export interface ScrollViewScrollToOptions {
  x?: number;
  y?: number;
  animated?: boolean;
}

export type MeasureLayoutOnSuccessCallback = (
  arg0: number,
  arg1: number,
  arg2: number,
  arg3: number
) => void;
export type RootTag = number;
export type ActivityIndicatorInstance = HostInstance;
export type ModalInstance = HostInstance;
export type ProgressBarAndroidInstance = HostInstance;

export interface ScrollViewImperativeMethods {
  scrollTo: (
    arg0?: ScrollViewScrollToOptions | number,
    arg1?: number,
    arg2?: boolean
  ) => void;
  scrollToEnd: (arg0?: ScrollViewScrollToOptions) => void;
  flashScrollIndicators: () => void;
  getScrollResponder: () => ScrollResponderType;
  getNativeScrollRef: () => ScrollViewInstance | null;
  getScrollableNode: () => number | null;
  getInnerViewRef: () => ViewInstance | null;
  getInnerViewNode: () => number | null;
}

export interface ScrollViewInstance {
  focus: () => void;
  blur: () => void;
  measure: (arg0: MeasureOnSuccessCallback) => void;
  measureInWindow: (arg0: MeasureInWindowOnSuccessCallback) => void;
  measureLayout: (
    arg0: HostInstance,
    arg1: MeasureInWindowOnSuccessCallback,
    arg2?: () => void
  ) => void;
  setNativeProps: (arg0: Record<string, unknown>) => void;
  parentNode: any;
  parentElement: HostInstance | null;
  ownerDocument: any;
  nextSibling: any;
  previousSibling: any;
  nextElementSibling: HostInstance | null;
  previousElementSibling: HostInstance | null;
  childNodes: any[];
  children: HostInstance[];
  childElementCount: number;
  firstChild: any;
  lastChild: any;
  firstElementChild: HostInstance | null;
  lastElementChild: HostInstance | null;
  id: string;
  nodeName: string;
  tagName: string;
  nodeType: number;
  nodeValue: string | null;
  textContent: string;
  isConnected: boolean;
  offsetWidth: number;
  offsetHeight: number;
  offsetLeft: number;
  offsetTop: number;
  offsetParent: HostInstance | null;
  clientLeft: number;
  clientTop: number;
  clientWidth: number;
  clientHeight: number;
  scrollLeft: number;
  scrollTop: number;
  scrollWidth: number;
  scrollHeight: number;
  getBoundingClientRect: () => DOMRectReadOnly;
  compareDocumentPosition: (arg0: any) => number;
  contains: (arg0: any) => boolean;
  getRootNode: () => any;
  hasChildNodes: () => boolean;
  hasPointerCapture: (arg0: number) => boolean;
  setPointerCapture: (arg0: number) => void;
  releasePointerCapture: (arg0: number) => void;
  scrollTo: (
    arg0?: ScrollViewScrollToOptions | number,
    arg1?: number,
    arg2?: boolean
  ) => void;
  scrollToEnd: (arg0?: ScrollViewScrollToOptions) => void;
  flashScrollIndicators: () => void;
  getScrollResponder: () => ScrollResponderType;
  getNativeScrollRef: () => ScrollViewInstance | null;
  getScrollableNode: () => number | null;
  getInnerViewRef: () => ViewInstance | null;
  getInnerViewNode: () => number | null;
}

export type ScrollResponderType = ScrollViewImperativeMethods;

export interface NativeMethods {
  focus: () => void;
  blur: () => void;
  measure: (arg0: MeasureOnSuccessCallback) => void;
  measureInWindow: (arg0: MeasureInWindowOnSuccessCallback) => void;
  measureLayout: (
    arg0: HostInstance,
    arg1: MeasureInWindowOnSuccessCallback,
    arg2?: () => void
  ) => void;
  setNativeProps: (arg0: Record<string, unknown>) => void;
}

export type FlatListInstance = FlatList;
export type FlatList<ItemT = any> = {
  scrollToEnd: (arg0?: { animated?: boolean | null } | null) => void;
  scrollToIndex: (arg0: {
    animated?: boolean | null;
    index: number;
    viewOffset?: number;
    viewPosition?: number;
  }) => void;
  scrollToItem: (arg0: {
    animated?: boolean | null;
    item: ItemT;
    viewOffset?: number;
    viewPosition?: number;
  }) => void;
  scrollToOffset: (arg0: { animated?: boolean | null; offset: number }) => void;
  getNativeScrollRef: () => any;
  getScrollResponder: () => ScrollResponderType | null;
  getScrollableNode: () => any;
  flashScrollIndicators: () => void;
  recordInteraction: () => void;
  setNativeProps: (arg0: any) => void;
};

export interface SectionListInstance {
  scrollToLocation: (arg0: ScrollToLocationParamsType) => void;
  getScrollResponder: () => ScrollResponderType | null;
  getScrollableNode: () => any;
  flashScrollIndicators: () => void;
  recordInteraction: () => void;
  setNativeProps: (arg0: any) => void;
}

export type AccessibilityProps = Pick<
  ViewProps,
  | "accessible"
  | "accessibilityLabel"
  | "accessibilityHint"
  | "accessibilityRole"
  | "accessibilityState"
  | "accessibilityValue"
  | "accessibilityActions"
  | "accessibilityLiveRegion"
  | "accessibilityViewIsModal"
  | "accessibilityElementsHidden"
>;
export type TransformsStyle = Pick<ViewStyle, "transform" | "transformOrigin">;

export interface NativeColorValue {
  dynamic: DynamicColorIOSTuple;
}

export type OpaqueColorValue = NativeColorValue;
export type SwitchInstance = HostInstance;
export type TouchableOpacityProps = TouchableProps;
export type TouchableHighlightProps = TouchableProps;
export type TouchableWithoutFeedbackProps = PressableProps;
export type PressableStyle =
  StyleRecord | any[] | ((arg0: PressableStateCallbackType) => any) | null | undefined;

export interface StyleRecord {
  [field: string]: any;
}

export type TextContentType =
  | "none"
  | "URL"
  | "addressCity"
  | "addressCityAndState"
  | "addressState"
  | "countryName"
  | "creditCardNumber"
  | "creditCardExpiration"
  | "creditCardExpirationMonth"
  | "creditCardExpirationYear"
  | "creditCardSecurityCode"
  | "creditCardType"
  | "creditCardName"
  | "creditCardGivenName"
  | "creditCardMiddleName"
  | "creditCardFamilyName"
  | "emailAddress"
  | "familyName"
  | "fullStreetAddress"
  | "givenName"
  | "jobTitle"
  | "location"
  | "middleName"
  | "name"
  | "namePrefix"
  | "nameSuffix"
  | "nickname"
  | "organizationName"
  | "postalCode"
  | "streetAddressLine1"
  | "streetAddressLine2"
  | "sublocality"
  | "telephoneNumber"
  | "username"
  | "password"
  | "newPassword"
  | "oneTimeCode"
  | "birthdate"
  | "birthdateDay"
  | "birthdateMonth"
  | "birthdateYear"
  | "cellularEID"
  | "cellularIMEI"
  | "dateTime"
  | "flightNumber"
  | "shipmentTrackingNumber";
export type Role =
  | "alert"
  | "alertdialog"
  | "application"
  | "article"
  | "banner"
  | "button"
  | "cell"
  | "checkbox"
  | "columnheader"
  | "combobox"
  | "complementary"
  | "contentinfo"
  | "definition"
  | "dialog"
  | "directory"
  | "document"
  | "feed"
  | "figure"
  | "form"
  | "grid"
  | "group"
  | "heading"
  | "img"
  | "link"
  | "list"
  | "listitem"
  | "log"
  | "main"
  | "marquee"
  | "math"
  | "menu"
  | "menubar"
  | "menuitem"
  | "meter"
  | "navigation"
  | "none"
  | "note"
  | "option"
  | "presentation"
  | "progressbar"
  | "radio"
  | "radiogroup"
  | "region"
  | "row"
  | "rowgroup"
  | "rowheader"
  | "scrollbar"
  | "searchbox"
  | "separator"
  | "slider"
  | "spinbutton"
  | "status"
  | "summary"
  | "switch"
  | "tab"
  | "table"
  | "tablist"
  | "tabpanel"
  | "term"
  | "timer"
  | "toolbar"
  | "tooltip"
  | "tree"
  | "treegrid"
  | "treeitem";
export type FontVariant =
  | "small-caps"
  | "oldstyle-nums"
  | "lining-nums"
  | "tabular-nums"
  | "common-ligatures"
  | "no-common-ligatures"
  | "discretionary-ligatures"
  | "no-discretionary-ligatures"
  | "historical-ligatures"
  | "no-historical-ligatures"
  | "contextual"
  | "no-contextual"
  | "proportional-nums"
  | "stylistic-one"
  | "stylistic-two"
  | "stylistic-three"
  | "stylistic-four"
  | "stylistic-five"
  | "stylistic-six"
  | "stylistic-seven"
  | "stylistic-eight"
  | "stylistic-nine"
  | "stylistic-ten"
  | "stylistic-eleven"
  | "stylistic-twelve"
  | "stylistic-thirteen"
  | "stylistic-fourteen"
  | "stylistic-fifteen"
  | "stylistic-sixteen"
  | "stylistic-seventeen"
  | "stylistic-eighteen"
  | "stylistic-nineteen"
  | "stylistic-twenty";
export type IgnoredView =
  | "experimental_accessibilityOrder"
  | "nativeBackgroundAndroid"
  | "nativeForegroundAndroid";

export interface JSXIgnored {
  View: IgnoredView;
  Text: "android_hyphenationFrequency" | "dataDetectorType" | "textBreakStrategy";
  Image: IgnoredView | "blurRadius";
  ImageBackground: IgnoredView | "blurRadius";
  TextInput:
    | "contextMenuHidden"
    | "disableFullscreenUI"
    | "experimental_acceptDragAndDropTypes"
    | "importantForAutofill"
    | "inlineImageLeft"
    | "inlineImagePadding"
    | "nativeBackgroundAndroid"
    | "nativeForegroundAndroid"
    | "returnKeyLabel"
    | "selectionHandleColor"
    | "textBreakStrategy";
  ScrollView:
    | "StickyHeaderComponent"
    | "fadingEdgeLength"
    | "nativeBackgroundAndroid"
    | "nativeForegroundAndroid"
    | "onResponderStart"
    | "persistentScrollbar"
    | "scrollsChildToFocus";
  FlatList:
    | "StickyHeaderComponent"
    | "fadingEdgeLength"
    | "nativeBackgroundAndroid"
    | "nativeForegroundAndroid"
    | "onResponderStart"
    | "persistentScrollbar"
    | "scrollsChildToFocus";
  VirtualizedList:
    | "StickyHeaderComponent"
    | "fadingEdgeLength"
    | "nativeBackgroundAndroid"
    | "nativeForegroundAndroid"
    | "onResponderStart"
    | "persistentScrollbar"
    | "scrollsChildToFocus";
  SectionList:
    | "StickyHeaderComponent"
    | "fadingEdgeLength"
    | "nativeBackgroundAndroid"
    | "nativeForegroundAndroid"
    | "onResponderStart"
    | "persistentScrollbar"
    | "scrollsChildToFocus";
  Pressable: IgnoredView | "android_disableSound";
  TouchableOpacity: "touchSoundDisabled";
  TouchableHighlight: "touchSoundDisabled";
  TouchableWithoutFeedback: "touchSoundDisabled";
  TouchableNativeFeedback: "touchSoundDisabled" | "useForeground";
  Button: "touchSoundDisabled";
  Switch: IgnoredView;
  ActivityIndicator: IgnoredView;
  ProgressBarAndroid: IgnoredView;
  Modal: "navigationBarTranslucent" | "statusBarTranslucent";
  RefreshControl: IgnoredView;
  KeyboardAvoidingView: IgnoredView;
  DrawerLayoutAndroid: IgnoredView | "statusBarBackgroundColor";
}

export type StatusBarStyle = "default" | "auto" | "dark-content" | "light-content";

export interface StatusBarProps {
  hidden?: boolean;
  barStyle?: StatusBarStyle | null;
  animated?: boolean;
  showHideTransition?: "fade" | "slide" | "none" | null;
}

export interface BlobData {
  blobId: string;
  offset: number;
  size: number;
  type?: string;
}

export interface NetworkPart {
  headers: readonly (readonly string[])[];
  string?: string;
  uri?: string;
  blob?: BlobData;
  base64?: string;
}

export type TextInstance = HostInstance;
export type ImageInstance = HostInstance;
export type PressableInstance = HostInstance;
export type TouchableOpacityInstance = HostInstance;
export type TouchableHighlightInstance = HostInstance;
export type SafeAreaViewInstance = HostInstance;
export type HostComponent<P = any> = (arg0: P) => any;

export interface ViewBase {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
}

export interface DrawerLayoutAndroid {
  openDrawer: () => void;
  closeDrawer: () => void;
}

export interface PressProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: any;
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
}

export interface RippleBackground {
  type: "RippleAndroid" | "ThemeAttrAndroid";
  borderless?: boolean;
  color?: any;
  rippleRadius?: number | null;
  attribute?: string;
}

export interface TouchableNativeFeedbackProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  style?: any;
  ref?: any;
  disabled?: boolean | null;
  cancelable?: boolean;
  delayLongPress?: number | null;
  delayHoverIn?: number | null;
  delayHoverOut?: number | null;
  onPress?: ((arg0: GestureResponderEvent) => any) | null;
  onLongPress?: ((arg0: GestureResponderEvent) => any) | null;
  onPressIn?: ((arg0: GestureResponderEvent) => any) | null;
  onPressOut?: ((arg0: GestureResponderEvent) => any) | null;
  onPressMove?: ((arg0: GestureResponderEvent) => any) | null;
  onHoverIn?: ((arg0: any) => any) | null;
  onHoverOut?: ((arg0: any) => any) | null;
  pressRetentionOffset?: Insets | null;
  android_disableSound?: boolean | null;
  android_ripple?: {
    color?: ColorValue;
    borderless?: boolean;
    radius?: number;
    foreground?: boolean;
  } | null;
  unstable_pressDelay?: number | null;
  activeOpacity?: number;
  underlayColor?: ColorValue | null;
  delayPressIn?: number | null;
  delayPressOut?: number | null;
  onShowUnderlay?: (() => any) | null;
  onHideUnderlay?: (() => any) | null;
  background?: RippleBackground;
  useForeground?: boolean;
}

export interface ImageProps {
  onStartShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onStartShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponderCapture?: (arg0: GestureResponderEvent) => boolean;
  onMoveShouldSetResponder?: (arg0: GestureResponderEvent) => boolean;
  onResponderStart?: (arg0: GestureResponderEvent) => void;
  onResponderMove?: (arg0: GestureResponderEvent) => void;
  onResponderGrant?: (arg0: GestureResponderEvent) => any;
  onResponderEnd?: (arg0: GestureResponderEvent) => void;
  onResponderRelease?: (arg0: GestureResponderEvent) => void;
  onResponderReject?: (arg0: GestureResponderEvent) => void;
  onResponderTerminate?: (arg0: GestureResponderEvent) => void;
  onResponderTerminationRequest?: (arg0: GestureResponderEvent) => boolean;
  onShouldBlockNativeResponder?: (arg0: GestureResponderEvent) => boolean;
  [name: string]: any;
  key?: string | number | null;
  children?: any;
  id?: string;
  nativeID?: string;
  testID?: string;
  className?: string;
  onLayout?: (arg0: LayoutChangeEvent) => any;
  hitSlop?: Insets | null;
  pointerEvents?: "auto" | "none" | "box-none" | "box-only";
  collapsable?: boolean;
  removeClippedSubviews?: boolean;
  nextFocusLeft?: number | null;
  nextFocusRight?: number | null;
  nextFocusUp?: number | null;
  nextFocusDown?: number | null;
  nextFocusForward?: number | null;
  focusable?: boolean;
  tabIndex?: number;
  onFocus?: ((arg0: any) => void) | null;
  onBlur?: ((arg0: any) => void) | null;
  onFocusCapture?: ((arg0: any) => void) | null;
  onBlurCapture?: ((arg0: any) => void) | null;
  onClick?: ((arg0: any) => void) | null;
  onPointerDownCapture?: (arg0: PointerEvent) => void;
  onPointerDown?: (arg0: PointerEvent) => void;
  onPointerUpCapture?: (arg0: PointerEvent) => void;
  onPointerUp?: (arg0: PointerEvent) => void;
  onPointerCancelCapture?: (arg0: PointerEvent) => void;
  onPointerCancel?: (arg0: PointerEvent) => void;
  onPointerEnterCapture?: (arg0: PointerEvent) => void;
  onPointerEnter?: (arg0: PointerEvent) => void;
  onPointerOverCapture?: (arg0: PointerEvent) => void;
  onPointerOver?: (arg0: PointerEvent) => void;
  onPointerMoveCapture?: (arg0: PointerEvent) => void;
  onPointerMove?: (arg0: PointerEvent) => void;
  onPointerOutCapture?: (arg0: PointerEvent) => void;
  onPointerOut?: (arg0: PointerEvent) => void;
  onPointerLeaveCapture?: (arg0: PointerEvent) => void;
  onPointerLeave?: (arg0: PointerEvent) => void;
  onClickCapture?: ((arg0: any) => void) | null;
  onTouchStart?: (arg0: GestureResponderEvent) => void;
  onTouchMove?: (arg0: GestureResponderEvent) => void;
  onTouchEnd?: (arg0: GestureResponderEvent) => void;
  onTouchCancel?: (arg0: GestureResponderEvent) => void;
  accessible?: boolean;
  accessibilityLabel?: string;
  accessibilityHint?: string;
  accessibilityRole?: string;
  role?: string;
  accessibilityState?: {
    disabled?: boolean;
    selected?: boolean;
    checked?: boolean | "mixed";
    busy?: boolean;
    expanded?: boolean;
  };
  accessibilityValue?: { min?: number; max?: number; now?: number; text?: string };
  accessibilityActions?: readonly { name: string; label?: string }[];
  onAccessibilityAction?: (arg0: any) => any;
  accessibilityLiveRegion?: "none" | "polite" | "assertive";
  accessibilityViewIsModal?: boolean;
  screenReaderFocusable?: boolean;
  accessibilityElementsHidden?: boolean;
  importantForAccessibility?: "auto" | "yes" | "no" | "no-hide-descendants";
  source?: ImageSourcePropType;
  srcSet?: string;
  crossOrigin?: string;
  referrerPolicy?: string;
  src?: string;
  style?: StyleProp<ImageStyle>;
  ref?: any;
  width?: number;
  height?: number;
  alt?: string;
  blurRadius?: number;
  defaultSource?: any;
  fadeDuration?: number;
  resizeMode?: "cover" | "contain" | "stretch" | "repeat" | "center" | "none";
  tintColor?: ColorValue;
  onLoad?: (arg0: any) => any;
  onLoadStart?: () => any;
  onLoadEnd?: () => any;
  onError?: (arg0: any) => any;
  onProgress?: (arg0: any) => any;
}

export interface FlatListHandle {
  scrollToIndex: (arg0: {
    index: number;
    viewOffset?: number;
    viewPosition?: number;
    animated?: boolean | null;
  }) => void;
  scrollToOffset: (arg0: { offset: number; animated?: boolean | null }) => void;
  scrollToEnd: (arg0?: { animated?: boolean | null } | null) => void;
  scrollToItem: (arg0: {
    item: any;
    animated?: boolean | null;
    viewOffset?: number;
    viewPosition?: number;
  }) => void;
}

export type Section<T = any> = {
  key?: string;
  title?: string;
  data: readonly T[];
  keyExtractor?: ((arg0: T, arg1: number) => string) | null;
  renderItem?:
    ((arg0: { item: T; index: number; section: any; separators: any }) => any) | null;
  ItemSeparatorComponent?: any;
};
export type JSXRoot = "AppRegistry";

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

export interface AlertStatic {
  alert: (
    arg0: string,
    arg1?: string,
    arg2?: AlertButton[],
    arg3?: AlertOptions
  ) => void;
}

export type WrapperComponentProvider = unknown;
export type RootViewStyleProvider = unknown;
export type ComponentProviderInstrumentationHook = unknown;

export declare function react_resource(arg0: any): any;

export declare function react_android_sync(arg0: any, arg1: any): any;

export declare const TurboModuleRegistry: NativeModuleRegistry;
export declare const NativeModules: Record<string, any>;
export declare const DeviceInfo: {
  getConstants: () => { Dimensions: { window: ScaledSize; screen: ScaledSize } };
};
export declare const PixelRatio: {
  get: () => number;
  getFontScale: () => number;
  getPixelSizeForLayoutSize: (arg0: number) => number;
  roundToNearestPixel: (arg0: number) => number;
  startDetecting: () => void;
};

export declare function useWindowDimensions(): ScaledSize;

export declare const Dimensions: {
  get: (arg0: "window" | "screen") => ScaledSize;
  set: (arg0: any) => void;
  addEventListener: (
    arg0: "change",
    arg1: (arg0: { window: ScaledSize; screen: ScaledSize }) => any
  ) => NativeEventSubscription;
};

export declare function PlatformColor(...arg0: string[]): string;

export declare function processColor(arg0: any): any;

export declare const I18nManager: {
  readonly isRTL: boolean;
  readonly doLeftAndRightSwapInRTL: boolean;
  allowRTL: (arg0: boolean) => void;
  forceRTL: (arg0: boolean) => void;
  swapLeftAndRightInRTL: (arg0: boolean) => void;
  getConstants: () => {
    isRTL: boolean;
    doLeftAndRightSwapInRTL: boolean;
    localeIdentifier?: string | null;
  };
};
export declare const AppState: {
  readonly currentState: AppStateStatus;
  isAvailable: boolean;
  addEventListener: (
    arg0: "change" | "memoryWarning" | "blur" | "focus",
    arg1: (arg0: any) => any
  ) => NativeEventSubscription;
};
export declare const AccessibilityInfo: {
  isScreenReaderEnabled: () => Promise<boolean>;
  isAccessibilityServiceEnabled: () => Promise<boolean>;
  isReduceMotionEnabled: () => Promise<boolean>;
  isGrayscaleEnabled: () => Promise<boolean>;
  isInvertColorsEnabled: () => Promise<boolean>;
  isHighTextContrastEnabled: () => Promise<boolean>;
  isBoldTextEnabled: () => Promise<boolean>;
  isReduceTransparencyEnabled: () => Promise<boolean>;
  isDarkerSystemColorsEnabled: () => Promise<boolean>;
  prefersCrossFadeTransitions: () => Promise<boolean>;
  getRecommendedTimeoutMillis: (arg0: number) => Promise<number>;
  announceForAccessibility: (arg0: string) => void;
  announceForAccessibilityWithOptions: (
    arg0: string,
    arg1: { queue?: boolean; priority?: "low" | "default" | "high" }
  ) => void;
  setAccessibilityFocus: (arg0: number) => void;
  sendAccessibilityEvent: (arg0: any, arg1: string) => void;
  addEventListener: (arg0: string, arg1: (arg0: any) => any) => NativeEventSubscription;
};

export declare function useColorScheme(): ColorSchemeName | null;

export declare const Appearance: {
  setColorScheme: (
    arg0: "light" | "dark" | "auto" | "unspecified" | null | undefined
  ) => void;
  getColorScheme: () => ColorSchemeName | null;
  addChangeListener: (
    arg0: (arg0: { colorScheme: ColorSchemeName }) => any
  ) => NativeEventSubscription;
};
export declare const Keyboard: {
  dismiss: () => void;
  isVisible: () => boolean;
  metrics: () => KeyboardMetrics | null | undefined;
  addListener: (
    arg0: string,
    arg1: (arg0: KeyboardEvent) => any,
    arg2?: any
  ) => NativeEventSubscription;
  removeAllListeners: (arg0?: string | null) => void;
  scheduleLayoutAnimation: (arg0: KeyboardEvent) => void;
};
export declare const Share: {
  sharedAction: "sharedAction";
  dismissedAction: "dismissedAction";
  share: (
    arg0: { title?: string; message?: string; url?: string },
    arg1?: {
      dialogTitle?: string;
      subject?: string;
      tintColor?: string;
      excludedActivityTypes?: string[];
      anchor?: number;
    }
  ) => Promise<{ action: string; activityType?: string | null }>;
};
export declare const Linking: {
  getInitialURL: () => Promise<string | null>;
  canOpenURL: (arg0: string) => Promise<boolean>;
  openURL: (arg0: string) => Promise<any>;
  openSettings: () => Promise<void>;
  sendIntent: (
    arg0: string,
    arg1?: { key: string; value: string | number | boolean }[]
  ) => Promise<void>;
  addEventListener: (
    arg0: "url",
    arg1: (arg0: { url: string }) => any
  ) => NativeEventSubscription;
  addListener: (
    arg0: "url",
    arg1: (arg0: { url: string }) => any,
    arg2?: any
  ) => NativeEventSubscription;
  emit: (arg0: "url", ...arg1: any[]) => void;
  listenerCount: (arg0: "url") => number;
  removeAllListeners: (arg0?: "url" | null) => void;
};
export declare const Clipboard: {
  getString: () => Promise<string>;
  setString: (arg0: string) => void;
};
export declare const Vibration: {
  vibrate: (arg0?: number | number[], arg1?: boolean) => void;
  cancel: () => void;
};
export declare const ToastAndroid: {
  SHORT: number;
  LONG: number;
  TOP: number;
  BOTTOM: number;
  CENTER: number;
  show: (arg0: string, arg1: number) => void;
  showWithGravity: (arg0: string, arg1: number, arg2: number) => void;
  showWithGravityAndOffset: (
    arg0: string,
    arg1: number,
    arg2: number,
    arg3: number,
    arg4: number
  ) => void;
};
export declare const Alert: {
  alert: (
    arg0: string | null | undefined,
    arg1?: string | null,
    arg2?: AlertButton[],
    arg3?: AlertOptions
  ) => void;
  prompt: (
    arg0: string | null | undefined,
    arg1?: string | null,
    arg2?: AlertButton[] | ((arg0: string) => void) | null,
    arg3?: string | null,
    arg4?: string,
    arg5?: string,
    arg6?: AlertOptions
  ) => void;
};
export declare const PermissionsAndroid: {
  PERMISSIONS: Record<string, Permission>;
  RESULTS: { GRANTED: "granted"; DENIED: "denied"; NEVER_ASK_AGAIN: "never_ask_again" };
  check: (arg0: Permission) => Promise<boolean>;
  checkPermission: (arg0: Permission) => Promise<boolean>;
  requestPermission: (arg0: Permission, arg1?: Rationale) => Promise<boolean>;
  request: (arg0: Permission, arg1?: Rationale) => Promise<PermissionStatus>;
  requestMultiple: (
    arg0: Permission[]
  ) => Promise<Record<Permission, PermissionStatus>>;
};
export declare const Networking: {
  addListener: (
    arg0: string,
    arg1: (arg0: any) => void,
    arg2?: any
  ) => NativeEventSubscription;
  sendRequest: (
    arg0: string,
    arg1: string | undefined,
    arg2: string,
    arg3: any,
    arg4: any,
    arg5: "text" | "base64" | "blob",
    arg6: boolean,
    arg7: number,
    arg8: (arg0: number) => void,
    arg9: boolean
  ) => void;
  abortRequest: (arg0: number) => void;
  clearCookies: (arg0: (arg0: boolean) => void) => void;
};

export declare function ProgressBarAndroid(arg0: ProgressBarAndroidProps): any;

export declare function ActivityIndicator(arg0: ActivityIndicatorProps): any;

export declare function KeyboardAvoidingView(arg0: KeyboardAvoidingViewProps): any;

export declare function SafeAreaView(arg0: ViewProps): any;

export declare function Modal(arg0: ModalProps): any;

export declare function DrawerLayoutAndroid(arg0: DrawerLayoutAndroidProps): any;

export declare const BackHandler: BackHandlerAPI;
export declare const Systrace: {
  isEnabled: () => boolean;
  setEnabled: (arg0: boolean) => void;
  trace: <T>(arg0: string | (() => string), arg1: () => T, arg2?: any) => T;
  beginEvent: (arg0: string | (() => string), arg1?: any) => void;
  endEvent: (arg0?: any) => void;
  beginAsyncEvent: (arg0: string | (() => string), arg1?: any) => number;
  endAsyncEvent: (arg0: string | (() => string), arg1: number, arg2?: any) => void;
  counterEvent: (arg0: string | (() => string), arg1: number) => void;
};
export declare const StatusBar: any;
export declare const DevMenu: { show: () => void };
export declare const DevSettings: {
  reload: (arg0?: string) => void;
  addMenuItem: (arg0: string, arg1: () => any) => void;
};

export declare function DynamicColorIOS(arg0: DynamicColorIOSTuple): {
  dynamic: DynamicColorIOSTuple;
};

export declare function InputAccessoryView(arg0: InputAccessoryViewProps): any;

export declare const PushNotificationIOS: PushNotificationIOSStatic;
export declare const ActionSheetIOS: {
  showActionSheetWithOptions: (
    arg0: ActionSheetIOSOptions,
    arg1: (arg0: number) => void
  ) => void;
  showShareActionSheetWithOptions: (
    arg0: {
      message?: string;
      url?: string;
      subject?: string;
      anchor?: number;
      tintColor?: string;
      excludedActivityTypes?: string[];
    },
    arg1: (arg0: any) => void,
    arg2: (arg0: boolean, arg1?: string | null) => void
  ) => void;
  dismissActionSheet: () => void;
};
export declare const Settings: {
  get: (arg0: string) => any;
  set: (arg0: object) => void;
  watchKeys: (arg0: string | string[], arg1: () => void) => number;
  clearWatch: (arg0: number) => void;
};
export declare const LogBox: {
  install: () => void;
  uninstall: () => void;
  isInstalled: () => boolean;
  ignoreLogs: (arg0: readonly any[]) => void;
  ignoreAllLogs: (arg0?: boolean) => void;
  clearAllLogs: () => void;
  addLog: (arg0: any) => void;
  addConsoleLog: (arg0: "warn" | "error", ...arg1: any[]) => void;
  addException: (arg0: any) => void;
};
export declare const Platform: PlatformStatic;
export declare const StyleSheet: StyleSheetStatic;
export declare const NativeAppEventEmitter: DeviceEventEmitterStatic;
export declare const DeviceEventEmitter: DeviceEventEmitterStatic;
export declare const NativeEventEmitter: { new (arg0?: any): DeviceEventEmitterStatic };
export declare const EventEmitter: { new (): DeviceEventEmitterStatic };
export declare const Easing: EasingStatic;

export declare function ImageBackground(arg0: ImageBackgroundProps): any;

export declare function VirtualizedList(arg0: VirtualizedListProps): any;

export declare const FlatList: <ItemT = any>(arg0: FlatListProps<ItemT>) => any;
export declare const Animated: AnimatedAPI;

export declare function ScrollView(arg0: ScrollViewProps): any;

export declare const TouchableNativeFeedback: any;

export declare function RefreshControl(arg0: RefreshControlProps): any;

export declare const Image: any;
export declare const AssetRegistry: {
  registerAsset: (arg0: any) => number;
  getAssetByID: (arg0: number) => any;
};

export declare function Switch(arg0: SwitchProps): any;

export declare const TextInput: ((arg0: TextInputProps) => any) & {
  State: {
    currentlyFocusedInput: () => TextInputInstance | null;
    currentlyFocusedField: () => number | null;
    focusTextInput: (arg0: TextInputInstance | null) => void;
    blurTextInput: (arg0: TextInputInstance | null) => void;
  };
};

export declare function Button(arg0: ButtonProps): any;

export declare function Pressable(arg0: PressableProps): any;

export declare function TouchableWithoutFeedback(arg0: PressableProps): any;

export declare function TouchableHighlight(arg0: TouchableProps): any;

export declare function TouchableOpacity(arg0: TouchableProps): any;

export declare function Text(arg0: TextProps): any;

export declare function View(arg0: ViewProps): any;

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

export declare function registerCallableModule(arg0: string, arg1: any): void;

export declare const UIManager: UIManagerStatic;
export declare const NativeComponentRegistry: {
  get: (arg0: string, arg1: () => any) => (arg0: any) => any;
  unstable_hasStaticViewConfig: (arg0: string) => boolean;
};

export declare function codegenNativeCommands(arg0: {
  supportedCommands: readonly string[];
}): any;

export declare function codegenNativeComponent(
  arg0: string,
  arg1?: {
    paperComponentName?: string;
    interfaceOnly?: boolean;
    excludedPlatforms?: string[];
  }
): (arg0: any) => any;

export declare function requireNativeComponent(arg0: string): (arg0: any) => any;

export declare function findNodeHandle(arg0: any): number | null;

export declare function usePressability(arg0: PressabilityConfig | null): any;

export declare const PanResponder: {
  create: (arg0: PanResponderCallbacks) => PanResponderInstance;
};

export declare function useAnimatedColor(...args: any[]): any;

export declare function useAnimatedValueXY(...args: any[]): any;

export declare function useAnimatedValue(arg0: number): Animated.Value;

export declare const LayoutAnimation: LayoutAnimationStatic;

export declare function zx_view_AppRegistry(): import("ziran").Element;

export declare function renderApplication(arg0: any): any;

export declare const AppRegistry: AppRegistryStatic;

export declare function VirtualizedSectionList(arg0: VirtualizedSectionListProps): any;

export declare function SectionList(arg0: SectionListProps): any;

export declare const VirtualViewMode: { Visible: 0; Prerender: 1; Hidden: 2 };
export declare const UTFSequence: Record<string, string>;
export declare const ReactNativeVersion: {
  major: number;
  minor: number;
  patch: number;
  prerelease: string | null;
  getVersionString: () => string;
};
export declare const RootTagContext: {
  Provider: (arg0: { value: any; children?: any }) => any;
  Consumer: (arg0: { children: (arg0: any) => any }) => any;
};
