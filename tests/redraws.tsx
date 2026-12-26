import {
  Component,
  cloneElement,
  component,
  createContext,
  createElement,
  memo,
  useContext,
  useEffect,
  useState
} from "../index.c";
import { AppRegistry, renderApplication, Text, View } from "../native.c";

const calls: Record<string, number> = {};
const setters: Record<string, (next: any) => void> = {};
let effects = 0;

function called(name: string) {
  calls[name] = (calls[name] ?? 0) + 1;
}

const Theme = createContext("light");

const Leaf = component((props: any) => {
  called(props.id);
  const [count, setCount] = useState(0);
  setters[props.id] = setCount;
  useEffect(() => {
    effects++;
  });
  return <Text>{props.id + count}</Text>;
});

const Reader = component(() => {
  called("reader");
  return <Text>{useContext(Theme)}</Text>;
});

/* Stands between the provider and the reader and never changes. */
const Middle = component(() => {
  called("middle");
  return (
    <View>
      <Leaf id="a" />
      <Reader />
    </View>
  );
});

const Group = component((props: any) => {
  called("group");
  const [title, setTitle] = useState("g");
  setters.group = setTitle;
  return (
    <View>
      <Text>{title}</Text>
      {props.children}
    </View>
  );
});

const Kept = memo((props: any) => {
  called("kept");
  return (
    <View>
      <Leaf id={props.name} />
    </View>
  );
});

class Counter extends Component<any, any> {
  state = { n: 0 };
  render() {
    called("counter");
    setters.counter = (n: number) => this.setState({ n });
    return (
      <View>
        <Text>{`n${this.state.n}`}</Text>
        <Leaf id="d" />
      </View>
    );
  }
}

const Provider = component((props: any) => {
  called("provider");
  const [theme, setTheme] = useState("light");
  setters.theme = setTheme;
  return <Theme.Provider value={theme}>{props.children}</Theme.Provider>;
});

function App() {
  called("app");
  return (
    <Provider>
      <Middle />
      <Group>
        <Leaf id="b" />
      </Group>
      <Kept name="c" />
      <Counter />
    </Provider>
  );
}

function text(node: any): string {
  if (Array.isArray(node)) {
    return node.map(text).join("");
  }
  if (typeof node === "function") {
    return text(node());
  }
  if (node && typeof node === "object") {
    return text(node.children);
  }
  return node === null || node === undefined || node === false ? "" : String(node);
}

function expect(actual: any, wanted: any, step: string) {
  if (actual !== wanted) {
    throw new Error(`${step}: expected ${wanted}, received ${actual}`);
  }
}

// Memo equality preserves the distinction between a missing prop and one
// explicitly set to undefined, even when the property count stays the same.
function optionalProps() {
  let renders = 0;
  let update = (_: number) => {};
  const Child = memo((props: any) => {
    renders++;
    return <Text>{Object.keys(props).includes("first") ? "first" : "last"}</Text>;
  });
  function Owner() {
    const [step, set] = useState(0);
    update = set;
    if (step === 0) {
      return createElement(Child, { first: undefined, other: undefined });
    }
    if (step === 1) {
      return createElement(Child, { other: undefined, first: undefined });
    }
    return createElement(Child, { other: undefined, last: undefined });
  }
  AppRegistry.registerComponent("optionalProps", () => Owner);
  AppRegistry.runApplication("optionalProps", { rootTag: 72 });
  expect(text(renderApplication(72)), "first", "initial undefined props");
  update(1);
  expect(text(renderApplication(72)), "first", "reordered undefined props");
  expect(renders, 1, "reordering keeps memo output");
  update(2);
  expect(text(renderApplication(72)), "last", "renamed undefined prop");
  expect(renders, 2, "renaming invalidates memo output");
  AppRegistry.unmountApplicationComponentAtRootTag(72);
}

function clonedTiles() {
  const input = { key: 0, id: "first", title: "kept" };
  const tile = createElement("button", input, "one", "two");
  input.id = "edited";
  const copy = cloneElement(tile, { id: "second" });
  const replacement = cloneElement(
    tile,
    { key: "$1:x", children: "overridden" },
    "three"
  );
  expect(tile.props.id, "first", "original props stay private");
  expect(tile.key, "0", "numeric key");
  expect(copy.key, tile.key, "inherited key");
  expect(copy.props.id, "second", "overridden prop");
  expect(copy.props.title, "kept", "inherited prop");
  expect(text(copy), "onetwo", "inherited children");
  expect(replacement.key, "$1:x", "replacement key");
  expect("key" in replacement.props, false, "key stays outside props");
  expect(text(replacement), "three", "explicit child wins");
}

/* React calls a component for its own state, a context it reads or new props, and
 * not because something below it changed. */
export function probe() {
  clonedTiles();
  optionalProps();
  AppRegistry.registerComponent("redraws", () => App);
  AppRegistry.runApplication("redraws", { rootTag: 71 });
  const step = (name: string, change: () => void, view: string, wanted: string) => {
    for (const key of Object.keys(calls)) {
      delete calls[key];
    }
    effects = 0;
    change();
    expect(text(renderApplication(71)), view, name);
    expect(Object.keys(calls).sort().join(" "), wanted, `${name}, components called`);
  };
  const all = "a app b c counter d group kept middle provider reader";
  step("first", () => {}, "a0lightgb0c0n0d0", all);
  step("state below others", () => setters.a(1), "a1lightgb0c0n0d0", "a");
  step("state inside a memo", () => setters.c(2), "a1lightgb0c2n0d0", "c");
  step(
    "a context past a component that stands",
    () => setters.theme("dark"),
    "a1darkgb0c2n0d0",
    "provider reader"
  );
  step("two at once", () => (setters.a(3), setters.b(4)), "a3darkgb4c2n0d0", "a b");
  step("a class", () => setters.counter(5), "a3darkgb4c2n5d0", "counter d");
  step("the group", () => setters.group("h"), "a3darkhb4c2n5d0", "group");
  expect(effects, 0, "effects run only for components that were called");
}
