// Feed native pointer events through the same mounted control across updates.
import type { GestureResponderEvent } from "../native.c";
import { exit } from "../../process/process";
import { createElement, useState } from "../index.c";
import {
  AppRegistry,
  Pressable,
  TouchableHighlight,
  View,
  renderApplication,
  usePressability
} from "../native.c";

const events: string[] = [];
const finger = { clientX: 5, clientY: 5, offsetX: 5, offsetY: 5 };
let update = (_: number) => {};
let handlers: any;

function Screen() {
  const [revision, setRevision] = useState(0);
  update = setRevision;
  handlers = usePressability({
    onPress: () => events.push(`hook${revision}`),
    onPressIn: () => events.push("hook in"),
    onPressOut: () => events.push("hook out"),
    minPressDuration: 0
  });
  return createElement(Pressable, {
    testID: "tile",
    minPressDuration: 0,
    delayLongPress: 40,
    disabled: revision === 2,
    style:
      revision === 1
        ? ({ pressed }: any) => ({ width: pressed ? 20 : 10 })
        : { width: 10 },
    onPress: ({ nativeEvent }: GestureResponderEvent) => {
      if (nativeEvent.ctrlKey) {
        events.push("control");
      }
      if (nativeEvent.shiftKey) {
        events.push("shift");
      }
      events.push(`tap${revision}`);
    },
    onLongPress: () => events.push(`hold${revision}`),
    onPressIn: () => events.push(`in${revision}`),
    onPressOut: () => events.push(`out${revision}`)
  });
}

function find(node: any): any {
  if (typeof node === "function") {
    return find(node());
  }
  if (Array.isArray(node)) {
    for (const child of node) {
      const result = find(child);
      if (result) {
        return result;
      }
    }
  } else if (node?.props?.id === "tile") {
    return node.props;
  } else if (node?.children) {
    return find(node.children);
  }
}

function render() {
  const tile = find(renderApplication(1));
  if (!tile) {
    throw Error("Missing mounted tile");
  }
  return tile;
}

function expect(wanted: string) {
  const actual = events.splice(0, events.length).join();
  if (actual !== wanted) {
    throw Error(`Expected ${wanted}, got ${actual}`);
  }
}

AppRegistry.registerComponent("Capture", () => Screen);
AppRegistry.runApplication("Capture", { rootTag: 1 });
const initial = render();
const originalHandlers = handlers;
const modified = { ...finger, ctrlKey: true, shiftKey: true };
initial.onPointerDown(modified);
initial.onPointerUp(modified);
expect("in0,out0,control,shift,tap0");
initial.onClick({ ...finger, shiftKey: true });
expect("shift,tap0");
initial.onPointerDown(finger);
update(1);
const pressed = render();
if (
  initial.onPointerDown !== pressed.onPointerDown ||
  initial.onPointerMove !== pressed.onPointerMove ||
  initial.onPointerCancel !== pressed.onPointerCancel ||
  initial.onPointerUp !== pressed.onPointerUp
) {
  throw Error("Rebuilt pointer handlers during press");
}
if (!pressed.style.includes("width:20px")) {
  throw Error("Press lost on render");
}
initial.onPointerUp(finger);
expect("in0,out1,tap1");
pressed.onKeyDown({ key: "Enter" });
pressed.onKeyDown({ key: " " });
pressed.onContextMenu(finger);
expect("tap1,tap1,hold1");
if (!render().style.includes("width:10px")) {
  throw Error("Still pressed");
}
if (handlers !== originalHandlers || !handlers.onStartShouldSetResponder()) {
  throw Error("Public press handlers changed");
}
handlers.onResponderGrant({ nativeEvent: {} });
handlers.onResponderRelease({ nativeEvent: {} });
expect("hook in,hook out,hook1");
const boxed = { ...finger, box: { x: 0, y: 0, width: 10, height: 10 } };
pressed.onPointerDown(boxed);
pressed.onPointerMove({ ...finger, clientY: 30 });
pressed.onPointerUp({ ...finger, clientY: 30 });
expect("in1,out1,tap1");
pressed.onPointerDown(boxed);
pressed.onPointerMove({ ...finger, clientY: 41 });
pressed.onPointerUp({ ...finger, clientY: 41 });
expect("in1,out1");
pressed.onPointerDown(finger);
pressed.onPointerMove({ ...finger, clientX: 8 });
pressed.onPointerCancel(finger);
pressed.onPointerUp(finger);
expect("in1,out1");
pressed.onPointerDown(finger);
update(2);
const disabled = render();
if (
  disabled.onPointerDown ||
  disabled.onClick ||
  disabled.onContextMenu ||
  !disabled.disabled
) {
  throw Error("Disabled press captured");
}
pressed.onPointerUp(finger);
pressed.onPointerDown(finger);
update(1);
if (!render().style.includes("width:10px")) {
  throw Error("Disabled press survived reactivation");
}
expect("in1");
update(3);
const enabled = render();
enabled.onPointerDown(finger);
setTimeout(() => {
  enabled.onPointerUp(finger);
  expect("in3,hold3,out3");
  enabled.onPointerDown(finger);
  AppRegistry.unmountApplicationComponentAtRootTag(1);
  enabled.onPointerDown(finger);
  expect("in3");
  AppRegistry.registerComponent(
    "Highlight",
    () => () =>
      createElement(
        TouchableHighlight,
        {
          testID: "tile",
          minPressDuration: 0,
          delayPressOut: 40,
          onShowUnderlay: () => events.push("show"),
          onHideUnderlay: () => events.push("hide"),
          onPressIn: () => events.push("in"),
          onPressOut: () => events.push("out"),
          onPress: () => events.push("tap")
        },
        createElement(View, {})
      )
  );
  AppRegistry.runApplication("Highlight", { rootTag: 1 });
  const highlight = render();
  highlight.onPointerDown(finger);
  highlight.onPointerUp(finger);
  expect("show,in,tap");
  setTimeout(() => {
    expect("hide,out");
    AppRegistry.unmountApplicationComponentAtRootTag(1);
    console.log("PASS press capture, reconfiguration, long press and teardown");
    exit(0);
  }, 100);
}, 100);
