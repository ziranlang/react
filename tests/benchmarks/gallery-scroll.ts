// Run with ./ziran run modules/react/tests/benchmarks/gallery-scroll.ts.
// Measure mounted list updates only. Image handles are synthetic. This does
// not include decoding, layout, drawing or waiting for a physical display.
import { createElement } from "../../index.c";
import { Image, Pressable, View } from "../../native.c";
import { mountList } from "./mount-list";

const columns = 4;
const rowHeight = 96;
const page = 6;
const windowSize = 15;
const stride = 4;
const data = Array.from({ length: 100000 / columns }, (_, index) => ({
  id: String(index),
  index,
  length: rowHeight,
  offset: index * rowHeight
}));
const tile = { width: 88, height: 94, borderRadius: 2 };
const row = { height: rowHeight, flexDirection: "row" };
let renders = 0;

function renderItem({ index }: { index: number }) {
  renders++;
  const tiles = [];
  for (let column = 0; column < columns; column++) {
    const id = index * columns + column;
    const source = { __ziranImage: id + 1, mime: "image/png" };
    tiles.push(
      createElement(
        Pressable,
        {
          key: id,
          style: tile,
          accessibilityLabel: String(id),
          accessibilityState: { selected: false },
          onPress: () => id,
          onLongPress: () => id
        },
        createElement(Image, { source, style: tile })
      )
    );
  }
  return createElement(View, { style: row, testID: `row${index}` }, tiles);
}

function collect(node: any, rows: Set<string>): number {
  if (Array.isArray(node)) {
    let images = 0;
    for (const child of node) {
      images += collect(child, rows);
    }
    return images;
  }
  if (node?.tag === "img") {
    return 1;
  }
  if (node?.props?.id) {
    rows.add(node.props.id);
  }
  return node?.children ? collect(node.children, rows) : 0;
}

function verify(children: any, first: number) {
  const rows = new Set<string>();
  const images = collect(children, rows);
  // One pinned page plus the moving window and its leading boundary.
  if (rows.size !== page * (windowSize + 1) + 1 || images !== columns * rows.size) {
    throw Error(`At row ${first} found ${rows.size} rows with ${images} images`);
  }
  for (let i = 0; i < page; i++) {
    if (!rows.has(`row${i}`) || !rows.has(`row${first + i}`)) {
      throw Error(`Missing pinned or visible row ${i} at ${first}`);
    }
  }
}

const list = {
  data,
  renderItem,
  windowSize,
  initialNumToRender: page,
  maxToRenderPerBatch: 8,
  // Request synchronous updates across the entire overscan region.
  onEndReachedThreshold: windowSize + 1,
  getItemLayout: (_: unknown, index: number) => data[index]
};
const { target, scrollTo, unmount } = mountList("Gallery", 1, list, {
  width: 360,
  height: page * rowHeight,
  contentHeight: data.length * rowHeight
});
const move = () => scrollTo(target.scrollTop + stride * rowHeight);
for (let i = 0; i < 16; i++) {
  move();
}
const times: number[] = [];
for (let i = 1; i <= 200; i++) {
  const before = renders;
  const start = performance.now();
  const children = move();
  times.push(performance.now() - start);
  if (renders - before !== stride) {
    throw Error(`Step ${i} rendered ${renders - before} rows`);
  }
  if (i % 20 === 0) {
    verify(children, target.scrollTop / rowHeight);
  }
}
unmount();
times.sort((a, b) => a - b);
const percentile = (p: number) =>
  Math.round(times[Math.ceil((p * times.length) / 100) - 1] * 100) / 100;
console.log(
  "updates",
  times.length,
  "over 16.67 ms",
  times.filter((ms) => ms > 1000 / 60).length
);
console.log(
  "ms p50 p95 p99 max",
  percentile(50),
  percentile(95),
  percentile(99),
  percentile(100)
);
