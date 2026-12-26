import {
  AppRegistry,
  FlatList,
  VirtualizedList,
  Text,
  renderApplication
} from "../native.c";
import { createElement } from "../index.c";

function expect(actual: unknown, wanted: unknown, label: string) {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
}

function verticalGaps(node: any): number {
  if (!node || typeof node !== "object") {
    return 0;
  }
  if (Array.isArray(node)) {
    let count = 0;
    for (const child of node) {
      count += verticalGaps(child);
    }
    return count;
  }
  if (node.props?.["data-ziran-virtual-gap"]) {
    return 1;
  }
  return verticalGaps(node.children);
}

function scrollport(node: any): any {
  if (typeof node === "function") {
    return scrollport(node());
  }
  if (!node || typeof node !== "object") {
    return null;
  }
  if (node.props && typeof node.props.onScrollLayout === "function") {
    return node;
  }
  if (Array.isArray(node)) {
    for (const child of node) {
      const found = scrollport(child);
      if (found) {
        return found;
      }
    }
  } else {
    return scrollport(node.children);
  }
  return null;
}

/* Alternating 20/80 point rows, with 5000 opaque records. The window at 50000
 * must contain indices near 1000, not indices near 2500 from a uniform guess. React
 * Native takes one viewport of rows on each side here, and keeps the first rows. */
function check(opaque: boolean, horizontal: boolean, tag: number, separated = false) {
  const count = 5000;
  const records = opaque
    ? { count }
    : Array.from({ length: count }, (_, id) => ({ id }));
  const drawn: number[] = [];
  let reads = 0,
    frames = 0,
    ends = 0,
    visible = "";
  const layout = (_data: unknown, index: number) => {
    frames++;
    return {
      index,
      offset: Math.floor(index / 2) * 100 + (index % 2) * 20,
      length: index % 2 ? 80 : 20
    };
  };
  const props = {
    data: records,
    horizontal,
    initialNumToRender: 4,
    windowSize: 3,
    ItemSeparatorComponent: separated ? () => createElement(Text, {}, "-") : undefined,
    getItemLayout: layout,
    keyExtractor: (item: any) => String(item.id),
    renderItem: ({ item }: any) => {
      drawn.push(item.id);
      return createElement(
        Text,
        { style: { height: item.id % 2 ? 80 : 20 } },
        String(item.id)
      );
    },
    onViewableItemsChanged: ({ viewableItems }: any) => {
      visible = viewableItems.map((token: any) => token.index).join(",");
    },
    onEndReached: () => ends++,
    onEndReachedThreshold: 0
  };
  // React Native's FlatList refuses these two.
  const accessors = {
    getItem: (_data: unknown, index: number) => {
      reads++;
      return { id: index };
    },
    getItemCount: () => count
  };
  AppRegistry.registerComponent(
    String(tag),
    () => () =>
      opaque
        ? createElement(VirtualizedList, { ...props, ...accessors })
        : createElement(FlatList, props)
  );
  AppRegistry.runApplication(String(tag), { rootTag: tag });
  let tree: any = (renderApplication(tag) as any).children[0]();
  expect(drawn.join(","), "0,1,2,3", "initial bounded window");
  expect(verticalGaps(tree), horizontal ? 0 : 1, "unmounted tail");
  const node: any = scrollport(tree);
  if (!node) {
    throw new Error("List scrollport is missing");
  }
  const target = {
    scrollTop: horizontal ? 0 : 50000,
    scrollLeft: horizontal ? 50000 : 0,
    clientHeight: 100,
    clientWidth: 100,
    scrollHeight: 250000,
    scrollWidth: 250000
  };
  frames = 0;
  reads = 0;
  drawn.length = 0;
  node.props.onScrollLayout({ currentTarget: target });
  node.props.onScroll({ currentTarget: target });
  tree = (renderApplication(tag) as any).children[0]();
  // A getItem that makes new items draws the first rows again.
  const first = opaque ? "0,1,2,3," : "";
  expect(drawn.join(","), first + "997,998,999,1000,1001,1002,1003", "variable window");
  expect(visible, "1000,1001", "visible variable rows");
  expect(verticalGaps(tree), horizontal ? 0 : 2, "gaps on both sides of the window");
  expect(ends, 0, "middle is not end");
  // Independent searches used 70 layout callbacks. The four window edges
  // share their first probes even when rows differ in length.
  if (frames >= 50) {
    throw new Error("getItemLayout repeated shared window probes");
  }
  if (opaque) {
    if (reads >= 50) {
      throw new Error("only rendered and visible opaque rows are read");
    }
  }
  // Two rows enter the window. Only a leading separator needs its new
  // neighbor. An opaque getter supplies fresh records for every row.
  drawn.length = 0;
  target.scrollTop = horizontal ? 0 : 50100;
  target.scrollLeft = horizontal ? 50100 : 0;
  scrollport(tree).props.onScroll({ currentTarget: target });
  tree = (renderApplication(tag) as any).children[0]();
  expect(
    drawn.join(","),
    opaque
      ? "0,1,2,3,999,1000,1001,1002,1003,1004,1005"
      : separated
        ? "999,1004,1005"
        : "1004,1005",
    "overlapping window"
  );
  expect(visible, "1002,1003", "visible after overlapping scroll");
  drawn.length = 0;
  target.scrollTop = horizontal ? 0 : 249900;
  target.scrollLeft = horizontal ? 249900 : 0;
  const next: any = scrollport(tree);
  next.props.onScroll({ currentTarget: target });
  tree = (renderApplication(tag) as any).children[0]();
  expect(drawn.join(","), first + "4995,4996,4997,4998,4999", "end window");
  expect(visible, "4998,4999", "end visible rows");
  expect(verticalGaps(tree), horizontal ? 0 : 1, "gap after pinned rows");
  expect(ends, 1, "end reached once");
  scrollport(tree).props.onScroll({ currentTarget: target });
  expect(ends, 1, "repeated layout does not repeat end");
  AppRegistry.unmountApplicationComponentAtRootTag(tag);
}

export function probe() {
  check(false, false, 61);
  check(true, false, 62);
  check(true, true, 63);
  check(false, false, 64, true);
  return 43;
}

if (probe() === 43) {
  console.log("variable lists pass");
}
