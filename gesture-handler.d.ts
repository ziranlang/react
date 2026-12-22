// Generated from the ZX01 image descriptor table.
export interface GestureBuilder {
  onBegin: (arg0: (arg0: GestureEvent) => any) => GestureBuilder;
  onStart: (arg0: (arg0: GestureEvent) => any) => GestureBuilder;
  onUpdate: (arg0: (arg0: GestureEvent) => any) => GestureBuilder;
  onEnd: (arg0: (arg0: GestureEvent, arg1: boolean) => any) => GestureBuilder;
  onFinalize: (arg0: (arg0: GestureEvent, arg1: boolean) => any) => GestureBuilder;
  enabled: (arg0: boolean) => GestureBuilder;
  minDistance: (arg0: number) => GestureBuilder;
  maxDistance: (arg0: number) => GestureBuilder;
  minDuration: (arg0: number) => GestureBuilder;
  maxDuration: (arg0: number) => GestureBuilder;
}

export interface GestureEvent {
  x: number;
  y: number;
  absoluteX: number;
  absoluteY: number;
  translationX: number;
  translationY: number;
  velocityX: number;
  velocityY: number;
  duration: number;
  numberOfPointers: number;
}

export declare const Gesture: {
  Pan: () => GestureBuilder;
  Tap: () => GestureBuilder;
  LongPress: () => GestureBuilder;
};

export declare function GestureDetector(arg0: {
  gesture: GestureBuilder;
  children?: any;
}): any;

export declare function GestureHandlerRootView(arg0: {
  children?: any;
  style?: any;
  testID?: string;
}): any;
