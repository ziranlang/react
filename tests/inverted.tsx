import { useState } from "../index.c";
import {
  AppRegistry,
  FlatList,
  renderApplication,
  SectionList,
  Text,
  View
} from "../native.c";

/* An inverted list starts at the bottom, and its rows stay upright. */
const rows = Array.from({ length: 40 }, (_, i) => i);
const sections = [0, 1, 2].map((key) => ({ key: "s" + key, data: rows.slice(0, 20) }));
const colors = ["#ff0000", "#00ff00", "#0000ff"];
let list: any = null;
let show: (what: string) => void = () => {};

/* Black above, colored below: a row that is upside down shows. */
const Row = ({ index }: { index: number }) => (
  <View style={{ height: 100 }}>
    <View style={{ height: 30, backgroundColor: "#000000" }}>
      <Text onPress={() => console.log("pressed", index)} style={{ color: "#ffffff" }}>
        {"row " + index}
      </Text>
    </View>
    <View style={{ height: 70, backgroundColor: colors[index % 3] }} />
  </View>
);

function App() {
  const [what, setWhat] = useState("rows");
  show = setWhat;
  if (what === "rows") {
    return (
      <FlatList
        key="rows"
        ref={(it: any) => (list = it)}
        style={{ height: 600 }}
        inverted={true}
        data={rows}
        onScroll={(event: any) => console.log("at", event.nativeEvent.contentOffset.y)}
        renderItem={({ index }: { index: number }) => <Row index={index} />}
        ItemSeparatorComponent={() => (
          <View style={{ height: 10, backgroundColor: "#ffffff" }} />
        )}
        ListHeaderComponent={() => (
          <View style={{ height: 50, backgroundColor: "#ffff00" }} />
        )}
      />
    );
  }
  if (what === "empty") {
    return (
      <FlatList
        key="empty"
        style={{ height: 600 }}
        inverted={true}
        data={[]}
        renderItem={() => null}
        ListEmptyComponent={
          <View style={{ height: 100 }}>
            <View style={{ height: 30, backgroundColor: "#000000" }} />
            <View style={{ height: 70, backgroundColor: "#ff0000" }} />
          </View>
        }
      />
    );
  }
  return (
    <SectionList
      key="sections"
      ref={(it: any) => (list = it)}
      style={{ height: 600 }}
      inverted={true}
      sections={sections}
      initialNumToRender={80}
      stickySectionHeadersEnabled={true}
      renderSectionHeader={({ section }: any) => (
        <View
          style={{ height: 40, backgroundColor: colors[Number(section.key.slice(1))] }}
        />
      )}
      renderItem={() => <View style={{ height: 50, backgroundColor: "#ffffff" }} />}
    />
  );
}

const at = (offset: number) => () =>
  list._listRef
    ? 0
    : list.scrollToLocation({
        sectionIndex: 0,
        itemIndex: 0,
        viewOffset: -offset,
        animated: false
      });
const steps: [string, () => void][] = [
  ["wheel", () => {}],
  ["moved", () => {}],
  ["empty", () => show("empty")],
  ["sections", () => show("sections")],
  ["before section 1", at(400)],
  ["in section 1", at(900)],
  ["before section 2", at(1390)],
  ["letting go", at(1470)],
  ["section 2 comes", at(1500)]
];
let step = 0;
function next() {
  if (step === steps.length) {
    console.log("done");
    return;
  }
  const [name, go] = steps[step++];
  go();
  setTimeout(() => {
    console.log(name);
    setTimeout(next, 900);
  }, 600);
}
setTimeout(next, 1200);

AppRegistry.registerComponent("inverted", () => App);
AppRegistry.runApplication("inverted", { rootTag: 1 });

export default () => (
  <window title="Inverted" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
