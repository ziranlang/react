/* A scroll view keeps its place while it stays mounted, and only then. */
import React, { useEffect, useRef, useState } from "../index.c";
import { AppRegistry, ScrollView, Text, View, renderApplication } from "../native.c";

const views: Record<string, any> = {};
const Scroller = ({ name }: { name: string }) => (
  <ScrollView ref={(view: any) => void (views[name] = view)} style={{ height: 60 }}>
    <Text style={{ height: 500 }}>{name}</Text>
  </ScrollView>
);
const Other = ({ name }: { name: string }) => <Scroller name={name} />;
const Pair = () => (
  <>
    <Scroller name="left" />
    <Scroller name="right" />
  </>
);

function Screen() {
  const [page, setPage] = useState("one");
  const [other, setOther] = useState(false);
  const [above, setAbove] = useState(false);
  const [text, setText] = useState("");
  useEffect(() => {
    const places = () =>
      ["keyed", "swapped", "left", "right"].map((name) => views[name].scrollTop);
    const steps: [string, () => void][] = [
      [
        "moved",
        () =>
          ["keyed", "swapped", "left", "right"].forEach((name, i) =>
            views[name].scrollTo({ y: 10 * (i + 1), animated: false })
          )
      ],
      ["redrawn", () => setText("again")],
      ["another above", () => setAbove(true)],
      ["new key", () => setPage("two")],
      ["other component", () => setOther(true)]
    ];
    const run = (index: number) => {
      if (index === steps.length) {
        console.log("done");
        return;
      }
      steps[index][1]();
      setTimeout(() => {
        console.log(`${steps[index][0]}: ${places().join(" ")}`);
        run(index + 1);
      }, 150);
    };
    setTimeout(() => run(0), 150);
  }, []);
  return (
    <View>
      <Text>{text}</Text>
      {above && <Scroller name="above" />}
      <View key={page}>
        <Scroller name="keyed" />
      </View>
      {other ? <Other name="swapped" /> : <Scroller name="swapped" />}
      <Pair />
    </View>
  );
}

AppRegistry.registerComponent("remount", () => Screen);
AppRegistry.runApplication("remount", { rootTag: 1 });

export default () => <window title="Remount">{renderApplication(1)}</window>;
