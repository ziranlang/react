import { useEffect, useState } from "../index.c";
import {
  AppRegistry,
  FlatList,
  renderApplication,
  ScrollView,
  SectionList,
  Text,
  TextInput,
  View
} from "../native.c";

/* The rows around the focused one stay, and headers stick until the next one comes. */
const rows = Array.from({ length: 300 }, (_, i) => "r" + i);
const sections = Array.from({ length: 12 }, (_, i) => ({
  key: "s" + i,
  data: rows.slice(0, 20)
}));
const colors = ["#ff0000", "#00ff00", "#0000ff"];
const mounted = new Set<number>();
let list: any = null;
let places: any = null;
let show: (what: string) => void = () => {};

function Row({ index }: { index: number }) {
  useEffect(() => {
    mounted.add(index);
    return () => {
      mounted.delete(index);
    };
  }, []);
  return (
    <View style={{ height: 50 }}>
      {index === 3 ? (
        <TextInput
          autoFocus={true}
          defaultValue="three"
          onBlur={() => console.log("blur")}
          onChangeText={(text) => console.log("typed", text)}
        />
      ) : (
        <Text>{"row " + index}</Text>
      )}
    </View>
  );
}

function App() {
  const [what, setWhat] = useState("focus");
  show = setWhat;
  if (what === "focus") {
    return (
      <FlatList
        key="focus"
        ref={(it: any) => (list = it)}
        style={{ height: 600 }}
        data={rows}
        windowSize={3}
        initialNumToRender={2}
        getItemLayout={(_: any, index: number) => ({
          length: 50,
          offset: 50 * index,
          index
        })}
        renderItem={({ index }: { index: number }) => <Row index={index} />}
      />
    );
  }
  if (what === "sections") {
    return (
      <SectionList
        key="sections"
        ref={(it: any) => (places = it)}
        style={{ height: 600 }}
        sections={sections}
        windowSize={3}
        onScroll={(event: any) => console.log("at", event.nativeEvent.contentOffset.y)}
        stickySectionHeadersEnabled={true}
        renderSectionHeader={({ section }: any) => (
          <View
            style={{
              height: 40,
              backgroundColor: colors[Number(section.key.slice(1)) % 3]
            }}
          />
        )}
        renderItem={() => <View style={{ height: 50, backgroundColor: "#ffffff" }} />}
      />
    );
  }
  return (
    <ScrollView
      key="scroll"
      ref={(it: any) => (list = it)}
      style={{ height: 600 }}
      stickyHeaderIndices={[1, 3]}
    >
      <View style={{ height: 100, backgroundColor: "#ffff00" }} />
      <View style={{ height: 40, backgroundColor: "#ff0000" }} />
      <View style={{ height: 500, backgroundColor: "#ffffff" }} />
      <View style={{ height: 40, backgroundColor: "#00ff00" }} />
      <View style={{ height: 2000, backgroundColor: "#ffffff" }} />
    </ScrollView>
  );
}

const steps: [string, () => void][] = [
  ["far away", () => list.scrollToOffset({ offset: 9000, animated: false })],
  ["at the start", () => list.scrollToOffset({ offset: 0, animated: false })],
  ["sections", () => show("sections")],
  [
    "item 5",
    () => places.scrollToLocation({ sectionIndex: 0, itemIndex: 5, animated: false })
  ],
  [
    "item 20",
    () => places.scrollToLocation({ sectionIndex: 0, itemIndex: 20, animated: false })
  ],
  [
    "section 1",
    () =>
      places.scrollToLocation({
        sectionIndex: 1,
        itemIndex: 0,
        viewOffset: 15,
        animated: false
      })
  ],
  [
    "section 1, item 10",
    () => places.scrollToLocation({ sectionIndex: 1, itemIndex: 10, animated: false })
  ],
  ["scroll", () => show("scroll")],
  ["scroll 300", () => list.scrollTo({ y: 300, animated: false })],
  ["scroll 625", () => list.scrollTo({ y: 625, animated: false })]
];
let at = 0;
function next() {
  if (at === steps.length) {
    console.log("done");
    return;
  }
  const [name, step] = steps[at++];
  step();
  setTimeout(() => {
    console.log(name, [...mounted].sort((a, b) => a - b).join(","));
    setTimeout(next, 700);
  }, 700);
}
setTimeout(next, 1200);

AppRegistry.registerComponent("regions", () => App);
AppRegistry.runApplication("regions", { rootTag: 1 });

export default () => (
  <window title="Regions" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
