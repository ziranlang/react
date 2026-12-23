import { AppRegistry, FlatList, renderApplication, View } from "../native.c";

/* Lists in the rows of a list of the same direction build only the rows near the
 * viewport of the outer one, and the outer one waits for them. */
const outer = [0, 1, 2, 3, 4];
const inner = Array.from({ length: 200 }, (_, i) => i);
const drawn: Record<string, boolean> = {};
let list: any = null;
let part: any = null;

const Row = ({ name }: { name: string }) => {
  drawn[name] = true;
  return (
    <View
      style={{
        height: 50,
        backgroundColor: Number(name.split(":")[1]) % 2 ? "#ff0000" : "#0000ff"
      }}
    />
  );
};

const App = () => (
  <FlatList
    ref={(it: any) => (list = it)}
    style={{ height: 600 }}
    data={outer}
    windowSize={3}
    renderItem={({ item }: { item: number }) => (
      <View>
        <View style={{ height: 100, backgroundColor: "#00ff00" }} />
        <FlatList
          ref={(it: any) => (item === 0 ? (part = it) : null)}
          data={inner}
          windowSize={3}
          onEndReached={() => console.log("end of", item)}
          onEndReachedThreshold={0.1}
          keyExtractor={(row: number) => "k" + row}
          renderItem={({ index }: { index: number }) => (
            <Row name={item + ":" + index} />
          )}
        />
      </View>
    )}
    keyExtractor={(row: number) => "o" + row}
  />
);

const shown = () =>
  outer
    .map(
      (item) => Object.keys(drawn).filter((name) => name.startsWith(item + ":")).length
    )
    .join(" ");
const steps: [string, () => void][] = [
  ["start", () => {}],
  ["down", () => list.scrollToOffset({ offset: 1000, animated: false })],
  ["inner command", () => part.scrollToOffset({ offset: 10, animated: false })]
];
let step = 0;
function next() {
  if (step === steps.length) {
    let left = 40;
    const more = () => {
      list.scrollToEnd({ animated: false });
      if (left-- > 0) {
        setTimeout(more, 150);
      } else {
        console.log("all", shown());
        console.log("done");
      }
    };
    more();
    return;
  }
  const [name, go] = steps[step++];
  go();
  setTimeout(() => {
    console.log(name, shown());
    next();
  }, 1200);
}
next();

AppRegistry.registerComponent("nested", () => App);
AppRegistry.runApplication("nested", { rootTag: 1 });

export default () => (
  <window title="Nested" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
