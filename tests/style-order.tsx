import React from "../index.c";
import { Animated, AppRegistry, renderApplication, View } from "../native.c";

/** The value a side ends up with once CSS has applied TEXT in order. */
function side(text: string, names: string[]): string {
  let found = "";
  for (const entry of text.split(";")) {
    const at = entry.indexOf(":");
    if (at > 0 && names.includes(entry.slice(0, at))) {
      found = entry.slice(at + 1);
    }
  }
  return found;
}

function expect(actual: unknown, wanted: unknown, label: string): void {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
}

function reversed(style: any): any {
  const out: any = {};
  for (const key of Object.keys(style).reverse()) {
    out[key] = style[key];
  }
  return out;
}

// Each style, the CSS names that reach one side, and what React Native 0.88.1 uses.
const cases: [any, string[], string][] = [
  [{ margin: 1, marginTop: 2 }, ["margin", "margin-top"], "2px"],
  [{ margin: 1, marginVertical: 4 }, ["margin", "margin-top"], "4px"],
  [{ marginVertical: 4, marginTop: 2, margin: 1 }, ["margin", "margin-top"], "2px"],
  [{ marginHorizontal: 4, marginInline: 6 }, ["margin-left"], "6px"],
  [{ marginTop: 2, marginBlockStart: 8 }, ["margin-top"], "2px"],
  [{ marginLeft: 3, marginStart: 6 }, ["margin-left", "margin-inline-start"], "6px"],
  [
    { padding: 1, paddingLeft: 9, paddingHorizontal: 5 },
    ["padding", "padding-left"],
    "9px"
  ],
  [{ inset: 0, top: 5, insetBlock: 3 }, ["inset", "top"], "5px"],
  [{ left: 1, start: 7 }, ["left"], "7px"],
  [{ borderWidth: 1, borderTopWidth: 4 }, ["border-width", "border-top-width"], "4px"],
  [
    { borderLeftColor: "blue", borderStartColor: "green", borderColor: "red" },
    ["border-color", "border-inline-start-color", "border-left-color"],
    "blue"
  ],
  [
    { borderTopLeftRadius: 9, borderTopStartRadius: 3, borderRadius: 1 },
    ["border-radius", "border-start-start-radius", "border-top-left-radius"],
    "9px"
  ],
  [{ rowGap: 2, gap: 1 }, ["gap", "row-gap"], "2px"],
  [{ flexGrow: 3, flex: 1 }, ["flex", "flex-grow"], "3"],
  [{ marginTop: undefined, margin: 1 }, ["margin", "margin-top"], "1px"]
];

const moving = new Animated.Value(5);

function Screen() {
  return <Animated.View style={{ marginTop: 60, margin: moving }} />;
}

function animated(node: any): any {
  if (typeof node === "function") {
    return animated(node());
  }
  if (Array.isArray(node)) {
    return node.map(animated).find(Boolean);
  }
  if (!node || typeof node !== "object") {
    return undefined;
  }
  return node.props?.onFrame ? node : animated(node.children);
}

export function probe() {
  const plain = View({
    style: {
      width: 0,
      height: 20,
      opacity: 0.5,
      color: false,
      top: null,
      left: undefined
    } as any
  });
  expect(plain.props.style, "width:0;height:20px;opacity:0.5;", "ordered style values");
  const tile = View({
    style: {
      width: 120,
      top: null,
      borderRadius: 2,
      opacity: 0,
      overflow: "hidden",
      left: undefined,
      border: "none",
      height: 80
    } as any
  });
  expect(
    tile.props.style,
    "border:none;border-radius:2px;overflow:hidden;width:120px;opacity:0;height:80px;",
    "stable order across three ranks without aliases"
  );
  const inset = View({ style: { marginTop: 8, marginVertical: 5, margin: 1 } });
  expect(
    inset.props.style,
    "margin:1px;margin-top:8px;margin-bottom:5px;",
    "expanded and explicit sides share one declaration"
  );
  // A user-defined name stays plain even if a prototype has a numeric field
  // by that name. Exercise both ends of the native property table as well.
  const prototype = Object.prototype as any;
  const name = "--tile-slot";
  prototype[name] = 0;
  try {
    const view = View({
      style: { [name]: 3, borderBottomEndRadius: 7, border: "none" } as any
    });
    expect(
      view.props.style,
      "border:none;border-end-end-radius:7px;--tile-slot:3;",
      "ranked and custom names"
    );
  } finally {
    delete prototype[name];
  }
  for (const [style, names, wanted] of cases) {
    for (const written of [style, reversed(style)]) {
      const view: any = View({ style: written });
      expect(side(view.props.style, names), wanted, Object.keys(written).join());
    }
  }

  // An animated general property leaves the side that a style sets on its own.
  AppRegistry.registerComponent("Order", () => Screen);
  AppRegistry.runApplication("Order", { rootTag: 93 }, 1);
  const { props } = animated(renderApplication(93));
  const text: string = props.style();
  expect(side(text, ["margin"]), "5px", "moving margin");
  expect(side(text, ["margin", "margin-top"]), "60px", "side beside a moving margin");
  AppRegistry.unmountApplicationComponentAtRootTag(93);
  return 44;
}
