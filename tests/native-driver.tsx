import React from "../index.c";
import { Animated, AppRegistry, Easing, renderApplication } from "../native.c";

const moved = new Animated.Value(0);
const faded = new Animated.Value(1);
const alone = new Animated.Value(0);
const turned = new Animated.Value(0);

function Screen() {
  return (
    <Animated.View style={{ opacity: faded, transform: [{ translateX: moved }] }} />
  );
}

function Loop() {
  return <Animated.View style={{ transform: [{ translateX: turned }] }} />;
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

const move = (value: any, useNativeDriver: boolean): any =>
  Animated.timing(value, { toValue: 1, duration: 100_000, useNativeDriver });

function refused(value: any): boolean {
  try {
    move(value, false).start();
  } catch (error: any) {
    return error.message.startsWith("Attempting to run JS driven animation");
  }
  return false;
}

/* A native animation takes the other values of its view along. */
function ownership() {
  AppRegistry.registerComponent("Native", () => Screen);
  AppRegistry.runApplication("Native", { rootTag: 93 }, 1);
  animated(renderApplication(93));
  expect(refused(faded), false, "before a native animation");
  faded.stopAnimation();
  move(moved, true).start();
  expect(refused(moved), true, "the native value");
  expect(refused(faded), true, "a value of the same view");
  expect(refused(alone), false, "another value");
  move(moved, true).start();
  moved.stopAnimation();
  alone.stopAnimation();
}

/* A loop around one native animation is a single animation with several rounds. */
function rounds() {
  AppRegistry.registerComponent("Loop", () => Loop);
  AppRegistry.runApplication("Loop", { rootTag: 94 }, 1);
  const { props } = animated(renderApplication(94));
  const ends: boolean[] = [];
  Animated.loop(
    Animated.timing(turned, {
      toValue: 100,
      duration: 10_000,
      easing: Easing.linear,
      useNativeDriver: true
    }),
    { iterations: 3 }
  ).start(({ finished }: { finished: boolean }) => ends.push(finished));
  const at = (time: number): number => {
    props.onFrame(time);
    return Math.round((turned as any).__getValue());
  };
  expect(at(1000), 0, "start");
  expect(at(6000), 50, "first round");
  expect(at(13_500), 25, "second round, after a missed end");
  expect(at(28_500), 75, "last round");
  expect(ends.length, 0, "no end between rounds");
  expect(at(31_100), 100, "end");
  expect(ends.join(), "true", "one end");

  const pair = Animated.sequence([move(turned, true)]) as any;
  expect(pair._isUsingNativeDriver(), false, "a sequence needs the program");
  let message = "";
  try {
    pair._startNativeLoop();
  } catch (error: any) {
    message = error.message;
  }
  expect(message.endsWith("contain Animated.sequence animations"), true, "loop error");
}

export function probe() {
  ownership();
  rounds();
}
