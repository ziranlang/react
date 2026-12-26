// Run with ./ziran run modules/react/tests/benchmarks/list-scroll.ts in the SDK.
// Drive the mounted list directly so layout and display cadence do not affect timing.
import { createElement } from "../../index.c";
import { AppRegistry, FlatList, renderApplication, Text, View } from "../../native.c";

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

function collectRows(node: any, mounted: Set<number>) {
  if (typeof node === "string") {
    mounted.add(Number(node));
  } else if (Array.isArray(node)) {
    for (const child of node) {
      collectRows(child, mounted);
    }
  } else if (node?.children) {
    collectRows(node.children, mounted);
  }
}

// Fractional tile heights and occasional date headings shift boundaries away
// from the average stride. Jump in both directions, including the last page.
export function galleryProbe() {
  let height = 0;
  const rows = Array.from({ length: 5000 }, (_, index) => {
    const offset = height;
    const length = 112.5 + ((index * 13) % 31) + (index % 47 === 0 ? 40 : 0);
    height += length;
    return { id: String(index), index, offset, length };
  });
  let queries = 0;
  const gallery = {
    data: rows,
    initialNumToRender: 6,
    maxToRenderPerBatch: 2,
    windowSize: 11,
    onEndReachedThreshold: 9,
    getItemLayout: (_: unknown, index: number) => {
      queries++;
      return rows[index];
    },
    renderItem: ({ item }: any) =>
      createElement(Text, { style: { height: item.length } }, item.id)
  };
  AppRegistry.registerComponent(
    "Gallery",
    () => () => createElement(FlatList, gallery)
  );
  AppRegistry.runApplication("Gallery", { rootTag: 2 });
  const render = () => scrollport((renderApplication(2) as any).children[0]());
  const target = {
    scrollTop: 0,
    scrollLeft: 0,
    clientHeight: 780,
    clientWidth: 360,
    scrollHeight: height,
    scrollWidth: 360
  };
  const event = { currentTarget: target };
  let node = render();
  node.props.onScrollLayout(event);
  node = render();
  for (let step = 0; step < 101; step++) {
    const start = rows.length - Math.abs(50 - step) * 100;
    target.scrollTop =
      start === rows.length
        ? height - target.clientHeight
        : rows[start].offset + (step % 2);
    node.props.onScroll(event);
    node = render();
    const mounted = new Set<number>();
    collectRows(node.children, mounted);
    let first = start;
    while (
      first > 0 &&
      rows[first - 1].offset + rows[first - 1].length > target.scrollTop
    ) {
      first--;
    }
    for (
      let i = first;
      i < rows.length && rows[i].offset < target.scrollTop + target.clientHeight;
      i++
    ) {
      if (!mounted.has(i)) {
        throw new Error(`Missing visible row ${i} at step ${step}`);
      }
    }
  }
  AppRegistry.unmountApplicationComponentAtRootTag(2);
  // Repeating the full search on every missed prediction needed 1,791 calls.
  if (queries > 1250) {
    throw new Error(`Too many gallery layout queries: ${queries}`);
  }
  console.log("gallery layouts", queries);
}

// Keep a full window in motion, including a pinned group at the start. Count
// actual item reads so a skipped update cannot look like faster scrolling.
export function retainedProbe(separated = false) {
  let reads = 0;
  let renders = 0;
  const list = {
    ...props,
    ItemSeparatorComponent: separated ? () => createElement(View, {}) : undefined,
    windowSize: 11,
    onEndReachedThreshold: 12,
    onStartReachedThreshold: 12,
    keyExtractor: (item: (typeof data)[number]) => {
      reads++;
      return item.id;
    },
    renderItem: ({ item }: any) => {
      renders++;
      return createElement(Text, { style: { height: item.length } }, item.id);
    }
  };
  const name = separated ? "Separated" : "Retained";
  AppRegistry.registerComponent(name, () => () => createElement(FlatList, list));
  AppRegistry.runApplication(name, { rootTag: 3 });
  const render = () => scrollport((renderApplication(3) as any).children[0]());
  const target = {
    scrollTop: 0,
    scrollLeft: 0,
    clientHeight: 600,
    clientWidth: 360,
    scrollHeight: 500000,
    scrollWidth: 360
  };
  const event = { currentTarget: target };
  let node = render();
  node.props.onScrollLayout(event);
  node = render();
  const move = (delta: number) => {
    target.scrollTop += delta;
    node.props.onScroll(event);
    node = render();
  };
  for (let i = 0; i < 100; i++) {
    move(100);
  }
  for (let sample = 0; sample < 9; sample++) {
    reads = 0;
    renders = 0;
    const start = performance.now();
    for (let i = 0; i < 40; i++) {
      move(sample % 2 ? -100 : 100);
    }
    const elapsed = performance.now() - start;
    const mounted = new Set<number>();
    collectRows(node.children, mounted);
    const top = target.scrollTop / 100;
    for (let i = 0; i < 6; i++) {
      if (!mounted.has(i) || !mounted.has(top + i)) {
        throw new Error(`Missing pinned or visible cell ${i} at ${top}`);
      }
    }
    // Six pinned rows plus 11 six-row viewports and the leading boundary.
    // Render the incoming row and, only if present, the changed leading separator.
    if (
      mounted.size !== 73 ||
      reads !== 40 * 73 ||
      renders !== 40 * (separated ? 2 : 1)
    ) {
      throw new Error(
        `Unexpected turnover: ${mounted.size} rows, ${reads} reads, ${renders} renders`
      );
    }
    console.log(
      separated ? "separated" : "retained",
      Math.round(elapsed * 100) / 100,
      mounted.size,
      reads,
      renders
    );
  }
  AppRegistry.unmountApplicationComponentAtRootTag(3);
}
