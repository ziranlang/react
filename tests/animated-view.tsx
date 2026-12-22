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
  expect(props.onFrame(1016).bindings, true, "changed value");
  expect(paint().includes("scale(0.75)"), true, "value after setValue");

  Animated.timing(scale, {
    toValue: 1,
    duration: 100_000,
    easing: Easing.linear,
    useNativeDriver: true
  }).start(({ finished }: { finished: boolean }) => ends.push(finished));
  // A mounted view follows the display clock from its first frame on.
  expect(props.onFrame(2000).bindings, true, "first frame");
  paint();
  expect(props.onFrame(52_000).bindings, true, "middle frame");
  // The animated declaration follows the static style and wins.
  const middle = Number(/.*scale\(([\d.]+)\)/.exec(paint())?.[1]);
  expect(Math.abs(middle - 0.875) < 0.001, true, "half way");
  expect(ends.length, 0, "still running");
  expect(props.onFrame(200_000).bindings, true, "last frame");
  expect(ends.join(), "true", "finished once");
  expect(paint().includes("scale(1)"), true, "final value");
  expect(props.onFrame(200_016).nextFrame > 1e12, true, "idle after the end");

  AppRegistry.unmountApplicationComponentAtRootTag(92);
  return 43;
}
