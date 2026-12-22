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
    point: () => new Animated.ValueXY(),
    color: () => new Animated.Color(),
    event: () => Animated.event([null]),
    back: () => Easing.back()(0.5),
    elastic: () => Easing.elastic()(0.5),
    layout: () => LayoutAnimation.create(100),
    ripple: () => rn.TouchableNativeFeedback.Ripple("red", false),
    logs: () => LogBox.ignoreAllLogs() ?? true
  };
  const failed: string[] = [];
  for (const name of Object.keys(calls)) {
    try {
      if (!calls[name]()) failed.push(name + ": no result");
    } catch (error) {
      failed.push(name + ": " + (error as Error).message);
    }
  }
  // React Native 0.88.1 refuses a value without a number (AnimatedValue.js).
  let refused = "nothing";
  try {
    new Animated.Value();
  } catch (error) {
    refused = (error as Error).message;
  }
  if (refused !== "AnimatedValue: Attempting to set value to undefined") {
    failed.push("value: threw " + refused);
  }
  if (failed.length) throw new Error(failed.join("; "));
  LayoutAnimation.configureNext(LayoutAnimation.Presets.linear);
  if (Easing.back()(1) !== 1) throw new Error("Wrong default overshoot");
}
