/* Which element gets the properties of a component, and what a press tells a Text. */
import React from "../index.c";
import * as Native from "../native.c";

const native: any = Native;
const { AppRegistry, renderApplication } = native;
const told: string[] = [];
const tell = (name: string) => () => {
  told.push(name);
  return true;
};

const plain = (node: any): any =>
  typeof node === "function"
    ? plain(node())
    : Array.isArray(node)
      ? node.map(plain)
      : !node || typeof node !== "object"
        ? node
        : {
            tag: node.tag,
            props: node.props ?? {},
            children: plain(node.children)
          };

const all = (node: any): any[] =>
  Array.isArray(node)
    ? node.flatMap(all)
    : node && typeof node === "object"
      ? [node, ...all(node.children)]
      : [];

let root = 0;

function elements(name: string, props: any, child?: string): any[] {
  const app = "App" + ++root;
  AppRegistry.registerComponent(
    app,
    () => () => React.createElement(native[name], props, child)
  );
  AppRegistry.runApplication(app, { rootTag: root });
  return all(plain(renderApplication(root)).children);
}

const names = ["id", "tabIndex", "role", "aria-label", "aria-valuenow", "src"];

function show(name: string, props: any) {
  const found = elements(name, props)
    .map((node) =>
      [
        node.tag,
        ...names
          .filter((key) => node.props[key] !== undefined)
          // The module names an element by itself when it keeps a reference to it.
          .filter((key) => !/^rn-/.test(node.props[key]))
          .map((key) => key + "=" + node.props[key])
      ].join(" ")
    )
    .filter((line) => line.includes("="));
  console.log(name + " " + Object.keys(props).join() + ": " + found.join(" > "));
}

const source = { uri: "a.png" };
show("View", { id: "one" });
show("View", { nativeID: "old", id: "one" });
show("View", { tabIndex: 0 });
show("View", { tabIndex: -1, focusable: true });
show("View", { focusable: true });
show("Image", { source });
show("Image", { source, src: "b.png" });
show("ImageBackground", { source, id: "hill", alt: "Hill" });
show("ActivityIndicator", { id: "busy", accessibilityLabel: "Loading" });
show("ProgressBarAndroid", {
  styleAttr: "Horizontal",
  indeterminate: false,
  progress: 0.25,
  id: "bar"
});
show("Text", { onPress: tell("press") });
show("Text", { onPress: tell("press"), role: "button" });

const finger = { clientX: 5, clientY: 5, offsetX: 5, offsetY: 5 };

/* The child of a touchable without a view of its own: an element or a component. */
const { TouchableNativeFeedback, TouchableWithoutFeedback, View } = native;
for (const [name, touchable] of [
  ["without feedback", TouchableWithoutFeedback],
  ["native feedback", TouchableNativeFeedback]
] as [string, any][]) {
  native.Around = () =>
    React.createElement(
      touchable,
      { onPress: tell("press"), testID: "outer" },
      React.createElement(View, { testID: "own" })
    );
  const { props } = elements("Around", {})[0]!;
  console.log(name + ": " + props.id + " " + typeof props.onResponder);
}

const wait = (time: number) => new Promise<void>((done) => setTimeout(done, time));

async function touch(name: string, props: any, time: number) {
  told.length = 0;
  const text = elements("Text", props, "word").find(
    (node) => node.tag === "span"
  )!.props;
  const contact = (phase: string) =>
    [true, false].forEach((capture) =>
      text.onResponder?.({ ...finger, phase, capture, rank: 0 })
    );
  contact("start");
  text.onPointerDown?.(finger);
  await wait(time);
  contact("end");
  text.onPointerUp?.(finger);
  await wait(200);
  console.log(name + ": " + told.join(" "));
}

async function touches() {
  const onPress = tell("press"),
    onLongPress = tell("long");
  await touch("tap", { onPress, onLongPress }, 20);
  await touch("hold", { onPress, onLongPress }, 800);
  await touch("disabled", { onPress, onLongPress, disabled: true }, 20);
  await touch(
    "in and out",
    { onPress, onPressIn: tell("in"), onPressOut: tell("out") },
    20
  );
  await touch("without a press", { onPressIn: tell("in") }, 20);
  await touch(
    "responder",
    {
      onStartShouldSetResponder: tell("asked"),
      onResponderGrant: tell("grant"),
      onResponderRelease: tell("release")
    },
    20
  );
  await touch(
    "refused",
    {
      onStartShouldSetResponder: () => false,
      onLongPress,
      onResponderGrant: tell("grant")
    },
    800
  );
  console.log("done");
}

touches();
