// Mount eight new tiles per update, as two gallery rows come into view.
// Includes press and long-press handlers, without image decoding or layout.
import { exit } from "../../../process/process";
import { useState } from "../../index.c";
import { AppRegistry, Pressable, renderApplication, View } from "../../native.c";

const slots = Array.from({ length: 32 }, (_, i) => i);
const style = { width: 138, height: 82, borderRadius: 2, backgroundColor: "#8090a0" };
let move = (_: number) => {};
let opened = -1;
let held = -1;

function Gallery() {
  const [first, setFirst] = useState(0);
  move = setFirst;
  return (
    <View>
      {slots.map((slot) => {
        const id = first + slot;
        return (
          <Pressable
            key={id}
            style={style}
            accessibilityLabel={String(id)}
            accessibilityState={{ selected: id % 2 === 0 }}
            onPress={() => (opened = id)}
            onLongPress={() => (held = id)}
          >
            <View />
          </Pressable>
        );
      })}
    </View>
  );
}

const tiles: any[] = [];

function collect(node: any) {
  if (typeof node === "function") {
    collect(node());
  } else if (Array.isArray(node)) {
    node.forEach(collect);
  } else if (node?.props?.onPointerDown) {
    tiles.push(node.props);
  } else if (node?.children) {
    collect(node.children);
  }
}

function render(first: number) {
  tiles.length = 0;
  collect(renderApplication(1));
  if (tiles.length !== slots.length || tiles[0]["aria-label"] !== String(first)) {
    throw Error(`Expected ${slots.length} pressable tiles starting at ${first}`);
  }
}

AppRegistry.registerComponent("Gallery", () => Gallery);
AppRegistry.runApplication("Gallery", { rootTag: 1 });
render(0);
let first = 0;
for (let sample = 0; sample < 9; sample++) {
  const start = performance.now();
  for (let batch = 0; batch < 40; batch++) {
    first += 8;
    move(first);
    render(first);
  }
  const elapsed = performance.now() - start;
  tiles[0].onClick({});
  tiles[31].onContextMenu({});
  if (opened !== first || held !== first + 31) {
    throw Error("Stale tile handlers");
  }
  console.log(Math.round(elapsed * 100) / 100);
}
AppRegistry.unmountApplicationComponentAtRootTag(1);
exit(0);
