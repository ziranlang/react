import { createContext, useContext, useState } from "../index.c";
import { AppRegistry, Text, View, renderApplication } from "../native.c";

const Name = createContext("outside");
const setters: Record<string, (value: number) => void> = {};

/* An ordinary function keeps its own hooks wherever a component tag puts it. */
function Counter(props: { id: string }) {
  const [count, setCount] = useState(0);
  setters[props.id] = setCount;
  return (
    <Text>
      {props.id}={count}
    </Text>
  );
}
function Reader() {
  return <Text>{useContext(Name)}</Text>;
}
function Provide(props: { children?: any }) {
  return (
    <Name.Provider value="inside">
      <View>{props.children}</View>
    </Name.Provider>
  );
}
let shown = false;
let redraw: (value: number) => void = () => {};
function Screen() {
  redraw = useState(0)[1];
  return (
    <View>
      {shown ? <Counter id="late" /> : null}
      <Provide>
        <Reader />
        {["a", "b"].map((id) => (
          <Counter key={id} id={id} />
        ))}
      </Provide>
    </View>
  );
}
function text(node: any): string {
  if (Array.isArray(node)) return node.map(text).join("");
  if (typeof node === "function") return text(node());
  if (node && typeof node === "object") return text(node.children);
  return node === null || node === undefined || node === false ? "" : String(node);
}
function same(actual: string, expected: string) {
  if (actual !== expected) throw new Error(actual + " is not " + expected);
}
export function probe() {
  AppRegistry.registerComponent("Components", () => Screen);
  AppRegistry.runApplication("Components", { rootTag: 92 }, 1);
  same(text(renderApplication(92)), "insidea=0b=0");
  setters.b(4);
  same(text(renderApplication(92)), "insidea=0b=4");
  shown = true;
  redraw(1);
  same(text(renderApplication(92)), "late=0insidea=0b=4");
  AppRegistry.unmountApplicationComponentAtRootTag(92);

  /* The root view fills its surface, so a bare Text is a valid app. */
  AppRegistry.registerComponent("Bare", () => () => <Text>Bare</Text>);
  AppRegistry.runApplication("Bare", { rootTag: 93 }, 1);
  const root = renderApplication(93) as any;
  same(root.tag + ":" + text(root), "div:Bare");
  AppRegistry.unmountApplicationComponentAtRootTag(93);
  return 44;
}
