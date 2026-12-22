import React from "../index.c";
import { Animated, AppRegistry, Easing, renderApplication } from "../native.c";

const scale = new Animated.Value(0);
const ends: boolean[] = [];

function Screen() {
  const size = scale.interpolate({ inputRange: [0, 1], outputRange: [0.5, 1] });
  return (
    <Animated.View
      style={{ width: 80, transform: [{ scale: size }, { translateX: 4 }] }}
    />
  );
}

function animated(node: any): any {
  if (typeof node === "function") return animated(node());
  if (Array.isArray(node)) {
    return node.map(animated).find(Boolean);
  }
  if (!node || typeof node !== "object") {
    return undefined;
  }
  return node.props?.onFrame ? node : animated(node.children);
}

function expect(actual: unknown, wanted: unknown, label: string): void {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
}

export function probe() {
  AppRegistry.registerComponent("Disc", () => Screen);
  AppRegistry.runApplication("Disc", { rootTag: 92 }, 1);
  const { props } = animated(renderApplication(92));
  const paint = (): string => props.style();
  expect(paint().includes("width:80px"), true, "static style");
  expect(
    paint().endsWith("transform:scale(0.5) translateX(4px);"),
    true,
    "initial transform"
  );
  // Nothing moves, so the view asks for no further frame.
  expect(props.onFrame(1000).nextFrame > 1e12, true, "idle view");
  scale.setValue(0.5);
  expect(props.onFrame(1016).transform, "scale(0.75) translateX(4px)", "changed value");
  expect(paint().includes("scale(0.75)"), true, "value after setValue");

  Animated.timing(scale, {
    toValue: 1,
    duration: 100_000,
    easing: Easing.linear,
    useNativeDriver: true
  }).start(({ finished }: { finished: boolean }) => ends.push(finished));
  // A mounted view follows the display clock from its first frame on.
  // Only the moment since start() has passed, so its value has barely moved.
  props.onFrame(2000);
  const first = Number(/.*scale\(([\d.]+)\)/.exec(paint())?.[1]);
  expect(first >= 0.75 && first < 0.751, true, "first frame");
  expect(typeof props.onFrame(52_000).transform, "string", "middle frame");
  // The animated declaration follows the static style and wins.
  const middle = Number(/.*scale\(([\d.]+)\)/.exec(paint())?.[1]);
  expect(Math.abs(middle - 0.875) < 0.001, true, "half way");
  expect(ends.length, 0, "still running");
  expect(props.onFrame(200_000).transform, "scale(1) translateX(4px)", "last frame");
  expect(ends.join(), "true", "finished once");
  expect(paint().includes("scale(1)"), true, "final value");
  expect(props.onFrame(200_016).nextFrame > 1e12, true, "idle after the end");

  // A motion between equal values, such as a held breath, sleeps until its end.
  Animated.timing(scale, {
    toValue: 1,
    duration: 4000,
    easing: Easing.linear,
    useNativeDriver: true
  }).start(({ finished }: { finished: boolean }) => ends.push(finished));
  const wake = props.onFrame(300_000).nextFrame;
  expect(wake > 303_900 && wake <= 304_000, true, "held value");
  props.onFrame(304_001);
  expect(ends.join(), "true,true", "end of the held value");

  AppRegistry.unmountApplicationComponentAtRootTag(92);
  return 43;
}
