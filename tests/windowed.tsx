import { component, useEffect } from "../index.c";
import { AppRegistry, FlatList, renderApplication, Text, View } from "../native.c";

/* Rows of 40, 50 and 60 pixels, so three rows take 150, in a list 600 high. */
const data = Array.from({ length: 48 }, (_, index) => ({ id: `r${index}` }));
const mounted = new Set<number>();
let list: any = null;
let separators: any = null;
const lit: string[] = [];

const Row = component((props: any) => {
  useEffect(() => {
    mounted.add(props.index);
    return () => {
      mounted.delete(props.index);
    };
  }, []);
  return (
    <View style={{ height: 40 + (props.index % 3) * 10 }}>
      <Text>{props.index}</Text>
    </View>
  );
});

const Line = component((props: any) => {
  if (props.highlighted) lit.push(props.leadingItem.id);
  return <View />;
});

function ranges(rows: number[]) {
  const sorted = [...rows].sort((a, b) => a - b);
  let result = "";
  for (let i = 0; i < sorted.length; i++) {
    const first = sorted[i];
    while (sorted[i + 1] === sorted[i] + 1) i++;
    result += `${result ? "," : ""}${first}-${sorted[i]}`;
  }
  return result;
}

const seen = (info: any) =>
  console.log(
    `seen ${ranges(info.viewableItems.map((token: any) => token.index))} changed ${info.changed.length}`
  );

const App = () => (
  <View style={{ flex: 1 }}>
    <FlatList
      ref={(handle: any) => {
        list = handle;
      }}
      style={{ height: 600 }}
      data={data}
      initialNumToRender={5}
      windowSize={3}
      onEndReachedThreshold={0.5}
      onStartReachedThreshold={0.5}
      onEndReached={({ distanceFromEnd }: any) => console.log("end", distanceFromEnd)}
      onStartReached={({ distanceFromStart }: any) =>
        console.log("start", distanceFromStart)
      }
      onScrollToIndexFailed={(info: any) =>
        console.log(
          "failed",
          info.index,
          info.highestMeasuredFrameIndex,
          info.averageItemLength
        )
      }
      viewabilityConfig={{ itemVisiblePercentThreshold: 50 }}
      onViewableItemsChanged={seen}
      ItemSeparatorComponent={Line}
      renderItem={(info: any) => {
        if (info.index === 2) separators = info.separators;
        return <Row index={info.index} />;
      }}
    />
  </View>
);

AppRegistry.registerComponent("windowed", () => App);
AppRegistry.runApplication("windowed", { rootTag: 1 });

const steps: [string, () => void][] = [
  ["start", () => {}],
  ["beyond", () => list.scrollToIndex({ index: 40, animated: false })],
  ["down", () => list.scrollToOffset({ offset: 600, animated: false })],
  ["further", () => list.scrollToOffset({ offset: 1200, animated: false })],
  ["near the end", () => list.scrollToOffset({ offset: 1600, animated: false })],
  ["index", () => list.scrollToIndex({ index: 45, viewPosition: 1, animated: false })],
  ["back", () => list.scrollToOffset({ offset: 0, animated: false })],
  ["separators", () => separators.highlight()]
];

function next(at: number) {
  if (at === steps.length) {
    console.log(`lit ${lit.sort().join(" ")}`);
    console.log("done");
    return;
  }
  steps[at][1]();
  setTimeout(() => {
    console.log(`${steps[at][0]}: rows ${ranges([...mounted])}`);
    next(at + 1);
  }, 900);
}

setTimeout(() => next(0), 100);

export default () => (
  <window title="Windowed" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
