import React from "../index.c";
import {
  Animated,
  AppRegistry,
  Image,
  renderApplication,
  StyleSheet,
  View
} from "../native.c";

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

let checks = 0;

function expect(actual: unknown, wanted: unknown, label: string): void {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
  checks++;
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

function unstyledViews() {
  const attrs = (props: any) => View(props).props;
  const column = "display:flex;flex-direction:column;flex-shrink:0;";
  const sticky = "position:sticky;top:0;z-index:10;";
  expect(attrs({}).style, undefined, "plain view");
  expect(attrs({ style: null }).style, undefined, "null style");
  expect(attrs({ className: "row" }).style, column, "column without declarations");
  expect(attrs({ stuck: 1 }).style, sticky, "plain sticky header");
  const header = attrs({ className: "row", color: "red", stuck: 2 });
  expect(header.stickyPushed, 2, "inverted sticky header");
  expect(header.style, column + "background-color:red;" + sticky, "header order");
  const box = attrs({ pointerEvents: "box-none" });
  expect(box.className, "rn-view rn-box-none", "touches pass through wrapper");
  expect(box.style, undefined, "box mode needs no pointer CSS");
  expect(attrs({ pointerEvents: "none" }).style, "pointer-events:none;", "touch prop");
  const mode = (pointerEvents: unknown) => attrs({ style: { pointerEvents } });
  expect(mode(undefined).style, undefined, "empty touch declaration");
  expect(mode(null).style, undefined, "null touch declaration");
  expect(mode("box-only").className, "rn-view rn-box-only", "style touch mode");
  expect(mode("auto").style, "pointer-events:auto;", "style touch declaration");
  const style = { pointerEvents: "none", backgroundColor: "blue" };
  const view = attrs({ style, pointerEvents: "box-only", color: "red" });
  expect(view.className, "rn-view rn-box-only", "touch prop beats style");
  expect(view.style, "background-color:red;", "color beats style");
  expect(style.pointerEvents, "none", "source touch mode preserved");
  expect(style.backgroundColor, "blue", "source color preserved");
  let reads = "";
  attrs({
    style: () => {
      reads += "s";
    },
    pointerEvents: () => {
      reads += "p";
    },
    color: () => {
      reads += "c";
      return "red";
    }
  });
  expect(reads, "spc", "evaluate reactive properties once in order");
}

function repeatedStyles() {
  const css = (style: any) => View({ style }).props.style;
  expect(
    css({ width: 2, borderRadius: 1, height: 3 }),
    "border-radius:1px;width:2px;height:3px;",
    "initial tile"
  );
  expect(
    css({ width: 0, borderRadius: null, height: 8 }),
    "width:0;height:8px;",
    "changed values with identical keys"
  );
  expect(
    css({ width: 4, borderRadius: 2, height: undefined }),
    "border-radius:2px;width:4px;",
    "absent value with identical keys"
  );
  expect(
    css({ width: 4, borderRadius: 2, opacity: 1 }),
    "border-radius:2px;width:4px;opacity:1;",
    "changed final key"
  );
  expect(
    css({ opacity: 1, borderRadius: 2, width: 4 }),
    "border-radius:2px;opacity:1;width:4px;",
    "reordered keys of equal rank"
  );
  expect(
    css({ marginTop: 7, marginVertical: 2 }),
    "margin-top:7px;margin-bottom:2px;",
    "explicit side wins"
  );
  expect(
    css({ marginTop: null, marginVertical: 3 }),
    "margin-top:3px;margin-bottom:3px;",
    "missing side keeps axis value"
  );
}

function numericDeclarations() {
  const css = (style: any) => View({ style }).props.style;
  const tile = { width: 120.5, opacity: 0.5, "--gap": 4 };
  const expected = "width:120.5px;opacity:0.5;--gap:4;";
  expect(css(tile), expected, "fractional tile");
  expect(css({ ...tile }), expected, "matching values on the next tile");
  expect(css({ width: "120.5" }), "width:120.5;", "numeric string has no unit");
  expect(css({ width: -0 }), "width:0;", "negative zero");
  expect(css({ width: 0 }), "width:0;", "zero");
  expect(css({ width: 120.5 }), "width:120.5px;", "restore units after zero");
  const prototype = Object.prototype as any;
  const name = "--tile-gap";
  prototype[name] = ["other:", "px;"];
  try {
    expect(css({ [name]: 6 }), "--tile-gap:6;", "ignore inherited style parts");
    expect(prototype[name].length, 2, "inherited array untouched");
  } finally {
    delete prototype[name];
  }
}

function imageStyles() {
  const fixed = { width: 120, height: 82, borderRadius: 2 };
  const image = (id: number, resizeMode: "cover" | "contain") =>
    Image({ source: { __ziranImage: id }, style: fixed, resizeMode }).props;
  const first = image(17, "cover");
  const next = image(18, "cover");
  expect(next.style, first.style, "equal image dimensions");
  expect(next.src.__ziranImage, 18, "a new source with the same style");
  fixed.width = 64;
  const changed = image(19, "contain");
  expect(side(changed.style, ["width"]), "64px", "changed image width");
  expect(side(changed.style, ["object-fit"]), "contain", "changed image fit");
  expect(side(first.style, ["width"]), "120px", "previous image kept its width");
  expect(side(image(20, "cover").style, ["object-fit"]), "cover", "fit alone changed");
}

function processedStyles() {
  let tick = 0;
  StyleSheet.setStyleAttributePreprocessor("--tick", () => ++tick);
  const style = { width: 16, borderRadius: 2, "--tick": 1 };
  const css = () => View({ style }).props.style;
  expect(side(css(), ["--tick"]), "1", "first processed value");
  expect(side(css(), ["--tick"]), "2", "processor runs again for identical input");
  const token = ["first"];
  const varied = (width: number, value: unknown) =>
    View({ style: { width, borderRadius: 2, "--token": value } as any }).props.style;
  const before = varied(40, "blue");
  expect(side(varied(80, token), ["--token"]), "first", "object after scalar");
  token[0] = "second";
  expect(side(varied(80, token), ["--token"]), "second", "mutated style value");
  expect(side(varied(80, "blue"), ["width"]), "80px", "scalar after object");
  expect(varied(40, "blue"), before, "restored dimensions");
}

function processorSnapshot() {
  const style = { "--first": 3, "--second": 4 } as any;
  StyleSheet.setStyleAttributePreprocessor("--first", (value) => {
    StyleSheet.setStyleAttributePreprocessor("--second", (v) => v * 3);
    return value + 1;
  });
  expect(
    View({ style }).props.style,
    "--first:4;--second:4;",
    "processor registered during render"
  );
  expect(
    View({ style }).props.style,
    "--first:4;--second:12;",
    "processor used on next render"
  );
}

export function probe() {
  checks = 0;
  repeatedStyles();
  numericDeclarations();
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
  moving.setValue(0);
  expect(
    side(props.style(), ["margin"]),
    "0",
    "animated margin loses its unit at zero"
  );
  moving.setValue(5);
  expect(side(props.style(), ["margin"]), "5px", "animated margin restores its unit");
  AppRegistry.unmountApplicationComponentAtRootTag(93);
  unstyledViews();
  imageStyles();
  processedStyles();
  processorSnapshot();
  return checks;
}
