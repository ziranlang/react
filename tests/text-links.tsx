import { exit } from "../../process/process";
import React from "../index.c";
import { AppRegistry, NativeModules, Text, View, renderApplication } from "../native.c";

/* The links that dataDetectorType finds and what a press on them opens. */
const texts: [any, string][] = [
  ["all", "See www.example.com, a.b@mail.example.org or +1 555 010 9999."],
  ["link", "(https://example.com/a_(b)?c=d#e) and example.com/x! not file.txt or 3.5"],
  ["link", "write to me@example.com"],
  ["email", "write to me@example.com; www.example.com"],
  ["phoneNumber", "Call (555) 010-9999 since 2026-12-30, 12345 or 555-0109."],
  ["all", "e.g. nothing... here (at all)"],
  ["none", "www.example.com"]
];
const wanted = [
  "See [www.example.com|http://www.example.com], [a.b@mail.example.org|mailto:a.b@mail.example.org] or [+1 555 010 9999|tel:+15550109999].",
  "([https://example.com/a_(b)?c=d#e|https://example.com/a_(b)?c=d#e]) and [example.com/x|http://example.com/x]! not file.txt or 3.5",
  "write to me@example.com",
  "write to [me@example.com|mailto:me@example.com]; www.example.com",
  "Call [(555) 010-9999|tel:5550109999] since 2026-12-30, 12345 or [555-0109|tel:5550109].",
  "e.g. nothing... here (at all)",
  "www.example.com"
];

const App = () => (
  <View>
    {texts.map(([kind, text], i) => (
      <Text key={i} testID={`text${i}`} dataDetectorType={kind}>
        {text.slice(0, 7)}
        {text.slice(7)}
      </Text>
    ))}
  </View>
);
AppRegistry.registerComponent("links", () => App);
AppRegistry.runApplication("links", { rootTag: 1 });

let opened = "";
NativeModules.IntentAndroid.openURL = (address: string) => {
  opened = address;
  return Promise.resolve(true);
};
/** The text below NODE, with the address of each link behind it. */
function read(node: any): string {
  if (typeof node === "function") {
    return read(node());
  }
  if (Array.isArray(node)) {
    return node.map(read).join("");
  }
  if (!node || typeof node !== "object") {
    return node == null ? "" : String(node);
  }
  const words = read(node.children);
  if (!node.props?.onClick) {
    return words;
  }
  opened = "";
  node.props.onClick({});
  return `[${words}|${opened}]`;
}

const tree = renderApplication(1);
const got = read(tree);
if (got !== wanted.join("")) {
  throw new Error("Other links than wanted: " + got);
}
console.log("PASS links in texts");
exit(0);
