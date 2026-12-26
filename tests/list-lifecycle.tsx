import { component, useState } from "../index.c";
import {
  AppRegistry,
  FlatList,
  renderApplication,
  ScrollView,
  SectionList,
  Text,
  View,
  VirtualizedList,
  VirtualizedSectionList
} from "../native.c";

type Item = { id: string };
const items = ["a", "b"].map((id) => ({ id }));
const layout = (_: unknown, index: number) => ({
  length: 20,
  offset: 20 * index,
  index
});
const at = (data: Item[], index: number) => data[index];
const size = (data: Item[]) => data.length;

let update: (next: Record<string, unknown>) => void = () => {};
const counters: Record<string, (next: number) => void> = {};
const handles: Record<string, any> = {};

/* A row keeps its own state for as long as its list shows it. */
const Row = component((props: any) => {
  const [count, setCount] = useState(0);
  counters[props.id] = setCount;
  return <Text>{props.id + count}</Text>;
});

const row = (prefix: string) => (info: any) => (
  <Row key={prefix + info.item.id} id={prefix + info.item.id} />
);
const ref = (name: string) => (handle: any) => {
  handles[name] = handle;
};
const sections = [{ key: "s", data: items }];

const lists: Record<string, () => any> = {
  flat: () => (
    <FlatList
      ref={ref("flat")}
      data={items}
      getItemLayout={layout}
      renderItem={row("f")}
    />
  ),
  virtual: () => (
    <VirtualizedList
      ref={ref("virtual")}
      data={items}
      getItem={at}
      getItemCount={size}
      getItemLayout={layout}
      renderItem={row("v")}
    />
  ),
  section: () => (
    <SectionList
      ref={ref("section")}
      sections={sections}
      getItemLayout={layout}
      renderItem={row("s")}
    />
  ),
  virtualSection: () => (
    <VirtualizedSectionList
      ref={ref("virtualSection")}
      sections={sections}
      getItem={at}
      getItemCount={size}
      getItemLayout={layout}
      renderItem={row("w")}
    />
  )
};

function Screen() {
  const [show, setShow] = useState<Record<string, unknown>>({});
  update = setShow;
  return (
    <View>
      {Object.keys(lists).map((name) =>
        show[name] ? lists[name]() : <ScrollView key={name} />
      )}
    </View>
  );
}

function text(node: any): string {
  // The host calls the root component once its surface has a size.
  if (typeof node === "function") {
    return text(node());
  }
  if (Array.isArray(node)) {
    return node.map(text).join("");
  }
  if (node && typeof node === "object") {
    return text(node.children);
  }
  return typeof node === "string" ? node : "";
}

export function probe() {
  AppRegistry.registerComponent("Lists", () => Screen);
  AppRegistry.runApplication("Lists", { rootTag: 41 });
  const render = () => text(renderApplication(41));
  const expect = (actual: unknown, wanted: unknown, label: string) => {
    if (actual !== wanted) {
      throw new Error(`${label}: expected ${wanted}, received ${actual}`);
    }
  };
  expect(render(), "", "no list");
  const first: Record<string, string> = {
    flat: "f",
    virtual: "v",
    section: "s",
    virtualSection: "w"
  };
  // Each list replaces a ScrollView and gives way to it again.
  for (const name of Object.keys(lists)) {
    const mark = first[name];
    for (let pass = 0; pass < 2; pass++) {
      update({ [name]: true });
      expect(render(), `${mark}a0${mark}b0`, `${name} mounted`);
      const handle = handles[name];
      const methods = mark === "f" || mark === "v" ? "scrollToEnd" : "scrollToLocation";
      expect(typeof handle[methods], "function", `${name} ref`);
      counters[mark + "a"](3);
      expect(render(), `${mark}a3${mark}b0`, `${name} state`);
      update({});
      expect(render(), "", `${name} removed`);
      expect(handles[name], null, `${name} ref cleared`);
    }
  }
  // Lists beside each other keep their own rows.
  update({ flat: true, virtual: true });
  render();
  counters.fa(1);
  counters.vb(2);
  expect(render(), "fa1fb0va0vb2", "two lists");
  update({ virtual: true });
  expect(render(), "va0vb2", "the other list stays");
  handles.virtual.scrollToIndex({ index: 1 });
  handles.virtual.scrollToItem({ item: items[1] });
  handles.virtual.scrollToOffset({ offset: 0 });
  handles.virtual.scrollToEnd();
  probePlaces();
}

let place = 0;

/* Remembers the pass in which it mounted. */
const Mark = component((props: any) => {
  const [seen] = useState(() => props.id + place);
  return <Text>{seen}</Text>;
});
const Group = component((props: any) => <View>{props.children}</View>);

const tileKeys = [
  "",
  0,
  "0.",
  "$1:x",
  "a:b",
  "b:a",
  "📷",
  "x".repeat(63),
  "x".repeat(64)
];

function tiles(group: string, removeFirst: boolean) {
  const row = tileKeys.map((key, i) => <Mark key={key} id={group + i} />);
  if (place && removeFirst) {
    row.shift();
  }
  return place ? row.reverse() : row;
}

const places: Record<string, [() => any, string]> = {
  "empty slot": [
    () => (
      <View>
        {place ? <Mark id="x" /> : null}
        <Mark id="a" />
      </View>
    ),
    "x1a0"
  ],
  "host element": [
    () => (
      <View>
        {place ? <View /> : <Mark id="x" />}
        <Mark id="a" />
      </View>
    ),
    "a0"
  ],
  "passed children": [
    () => (
      <Group>
        {place ? <Mark id="x" /> : null}
        <Mark id="a" />
      </Group>
    ),
    "x1a0"
  ],
  "keyed views": [
    () => (
      <View>
        {(place ? ["b", "a"] : ["a", "b"]).map((id) => (
          <View key={id}>
            <Mark id={id} />
          </View>
        ))}
      </View>
    ),
    "b0a0"
  ],
  "equal keys in two groups": [
    () => (
      <View>
        <View>
          <Mark key="k" id="a" />
        </View>
        <View>
          <Mark key="k" id="b" />
        </View>
      </View>
    ),
    "a0b0"
  ],
  "reordered keys in independent groups": [
    () => (
      <div>
        {tiles("a", true)}
        {tiles("b", false)}
      </div>
    ),
    [8, 7, 6, 5, 4, 3, 2, 1].map((i) => `a${i}0`).join("") +
      [8, 7, 6, 5, 4, 3, 2, 1, 0].map((i) => `b${i}0`).join("")
  ],
  "longer group": [
    () => (
      <View>
        {(place ? ["a", "b"] : ["a"]).map((id) => (
          <Mark key={id} id={id} />
        ))}
        <Mark id="c" />
      </View>
    ),
    "a0b1c0"
  ]
};

/* State follows a component's place among its siblings, as in React. */
function probePlaces() {
  let tag = 50;
  for (const name of Object.keys(places)) {
    const [render, wanted] = places[name];
    const Screen = () => {
      update = useState<Record<string, unknown>>({})[1];
      return render();
    };
    place = 0;
    tag++;
    AppRegistry.registerComponent(name, () => Screen);
    AppRegistry.runApplication(name, { rootTag: tag });
    text(renderApplication(tag));
    place = 1;
    update({});
    const actual = text(renderApplication(tag));
    if (actual !== wanted) {
      throw new Error(`${name}: expected ${wanted}, received ${actual}`);
    }
  }
}
