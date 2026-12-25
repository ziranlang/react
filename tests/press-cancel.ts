import { exit } from "../../process/process";
import React from "../index.c";
import { AppRegistry, Pressable, renderApplication } from "../native.c";

let pressed = 0,
  released = 0;
const App = () =>
  React.createElement(Pressable, {
    onPress: () => pressed++,
    onPressOut: () => released++
  });
AppRegistry.registerComponent("cancel", () => App);
AppRegistry.runApplication("cancel", { rootTag: 1 });
function find(node: any): any {
  if (typeof node === "function") return find(node());
  if (Array.isArray(node)) {
    for (const child of node) {
      const props = find(child);
      if (props) return props;
    }
  } else if (node && typeof node === "object") {
    if (node.props?.onPointerDown) return node.props;
    return find(node.children);
  }
}
const button = find(renderApplication(1));
const finger = { clientX: 5, clientY: 5, offsetX: 5, offsetY: 5 };
function contact(phase: string) {
  for (const capture of [true, false])
    button.onResponder({ ...finger, phase, capture, rank: 0 });
}
contact("start");
button.onPointerDown(finger);
contact("cancel");
button.onPointerCancel(finger);
setTimeout(() => {
  if (pressed || released !== 1)
    throw new Error("Scroll did not cancel the press exactly once");
  console.log("PASS scroll cancels press");
  exit(0);
}, 250);
