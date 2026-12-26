// Run with ./ziran run modules/react/tests/benchmarks/list-scroll.ts in the SDK.
// Drive the mounted list directly so layout and display cadence do not affect timing.
import { createElement } from "../../index.c";
import { AppRegistry, FlatList, renderApplication, View } from "../../native.c";

function scrollport(node: any): any {
  if (node?.props?.onScrollLayout) {
    return node;
  }
  if (Array.isArray(node)) {
    for (const child of node) {
      const found = scrollport(child);
      if (found) {
        return found;
      }
    }
  } else if (node?.children) {
    return scrollport(node.children);
  }
  return null;
}

const data = Array.from({ length: 5000 }, (_, index) => ({
  id: String(index),
  index,
  offset: 100 * index,
  length: 100
}));
let last = -1;
let layouts = 0;
const props = {
  data,
  initialNumToRender: 6,
  maxToRenderPerBatch: 2,
  windowSize: 5,
  onEndReachedThreshold: 5,
  getItemLayout: (_: unknown, index: number) => {
    layouts++;
    return data[index];
  },
  renderItem: ({ index }: any) => {
    last = Math.max(last, index);
    return createElement(View, { style: { height: 100 } });
  }
};

export function probe() {
  AppRegistry.registerComponent("Scroll", () => () => createElement(FlatList, props));
  AppRegistry.runApplication("Scroll", { rootTag: 1 });
  const render = () => scrollport((renderApplication(1) as any).children[0]());
  const target = {
    scrollTop: 0,
    scrollLeft: 0,
    clientHeight: 500,
    clientWidth: 400,
    scrollHeight: 500000,
    scrollWidth: 400
  };
  const event = { currentTarget: target };
  let node = render();
  node.props.onScrollLayout(event);
  node = render();
  for (let sample = 0; sample < 9; sample++) {
    const start = performance.now();
    for (let step = 0; step < 40; step++) {
      target.scrollTop += 200;
      node.props.onScroll(event);
      node = render();
      if (last < target.scrollTop / 100 + 4) {
        throw new Error(`missing row after ${last}`);
      }
    }
    console.log(Math.round((performance.now() - start) * 100) / 100, last);
  }
  if (layouts > 4500 || last !== 725) {
    throw new Error(
      `Unexpected window cost or endpoint: ${layouts} layouts, row ${last}`
    );
  }
  console.log("layouts", layouts);
  AppRegistry.unmountApplicationComponentAtRootTag(1);
}
