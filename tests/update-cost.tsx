/* A screen of about 300 elements. MODE changes one row or opens a page over it, TIMES
 * times. tests/ui/react_update_cost.py counts the work of that. */
import React, { useEffect, useState } from "../index.c";
import {
  AppRegistry,
  Pressable,
  renderApplication,
  ScrollView,
  Text,
  View
} from "../native.c";

const MODE: string = "row";
const TIMES: number = 0;

let pick = (_: number) => {};
let open = (_: boolean) => {};
const box = { height: 24, flexDirection: "row" as const, padding: 2 };
const label = { fontSize: 12, color: "#222222" };

const Row = ({ index }: { index: number }) => {
  const [chosen, choose] = useState(0);
  if (index === 3) pick = choose;
  return (
    <Pressable style={box} onPress={() => choose(chosen + 1)}>
      <View style={{ width: 12, height: 12, backgroundColor: "#336699" }} />
      <Text style={label}>{"Row " + index}</Text>
      <Text style={label}>{"chosen " + chosen}</Text>
    </Pressable>
  );
};
const Page = () => (
  <View style={{ position: "absolute", top: 0, left: 0, right: 0, bottom: 0 }}>
    <Text style={label}>A page</Text>
    <Pressable onPress={() => open(false)}>
      <Text style={label}>Close</Text>
    </Pressable>
  </View>
);
const Pages = () => {
  const [shown, show] = useState(false);
  open = show;
  return shown ? <Page /> : null;
};
const rows = Array.from({ length: 75 }, (_, index) => index);
const App = () => {
  useEffect(() => {
    let done = 0;
    const timer = setInterval(() => {
      if (done === TIMES) {
        clearInterval(timer);
        console.log("done");
      } else if (MODE === "row") {
        pick(++done);
      } else {
        open(++done % 2 === 1);
      }
    }, 40);
  }, []);
  return (
    <View style={{ flex: 1 }}>
      <ScrollView>
        {rows.map((index) => (
          <Row key={index} index={index} />
        ))}
      </ScrollView>
      <Pages />
    </View>
  );
};
AppRegistry.registerComponent("cost", () => App);
AppRegistry.runApplication("cost", { rootTag: 1 });
export default () => <window title="Cost">{renderApplication(1)}</window>;
