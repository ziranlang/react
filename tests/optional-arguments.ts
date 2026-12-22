import * as native from "../native.c";
import sound from "../sound.c";

/* Calls that React Native and react-native-sound allow without their optional
 * arguments. The declared types already mark these arguments as dynamic. */
export function probe() {
  const rn = native as any;
  const Sound = sound as any;
  const { Animated, Easing, LayoutAnimation, LogBox } = rn;
  const calls: Record<string, () => unknown> = {
    sound: () => new Sound("missing.wav"),
    soundFolder: () => new Sound("missing.wav", ""),
    soundCallback: () => new Sound("missing.wav", () => {}),
    soundCategory: () => Sound.setCategory("Playback", true) ?? true,
    value: () => new Animated.Value(0),
    point: () => new Animated.ValueXY(),
    color: () => new Animated.Color(),
    event: () => Animated.event([null]),
    back: () => Easing.back()(0.5),
    elastic: () => Easing.elastic()(0.5),
    layout: () => LayoutAnimation.create(100),
    ripple: () => rn.TouchableNativeFeedback.Ripple("red", false),
    logs: () => LogBox.ignoreAllLogs() ?? true
  };
  for (const name of Object.keys(calls)) {
    if (!calls[name]()) throw new Error("Missing result: " + name);
  }
  LayoutAnimation.configureNext(LayoutAnimation.Presets.linear);
  if (Easing.back()(1) !== 1) throw new Error("Wrong default overshoot");
}
