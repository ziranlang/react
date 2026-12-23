/* A screen that changes at random, one change a frame, or shows all changes at once.
 * tests/ui/react_kept_parts.py compares both pictures, and what a press reaches. */
import React, { useEffect, useRef, useState } from "../index.c";
import {
  AppRegistry,
  Pressable,
  renderApplication,
  ScrollView,
  Text,
  TextInput,
  View
} from "../native.c";

const AT_ONCE: boolean = false;
const SEED: number = 1;
const STEPS: number = 250;

let seed = SEED;
const random = (below: number) => {
  seed = (seed * 16807) % 2147483647;
  return seed % below;
};
type Row = {
  id: number;
  title: string;
  color: number;
  tall: boolean;
  open: number;
  kind: number;
};
let next = 0;
const make = (): Row => ({
  id: next++,
  title: "Row",
  color: random(6),
  tall: random(4) === 0,
  open: random(3),
  kind: random(5)
});
let rows: Row[] = Array.from({ length: 14 }, make);
let page = false;
let heading = 0;
let indent = 0;
const redraw = new Map<number, () => void>();
let redrawAll = () => {};

/* Changes the data and returns what React has to draw again. */
const change = (): (() => void) => {
  const what = random(12);
  const at = random(rows.length);
  const row = rows[at];
  const one = () => redraw.get(row.id)?.();
  if (what === 0) rows = [...rows.slice(0, at), make(), ...rows.slice(at)];
  else if (what === 1 && rows.length > 8) rows = rows.filter((it) => it !== row);
  else if (what === 2) rows = [...rows.filter((it) => it !== row), row];
  else if (what === 3) page = !page;
  else if (what === 4) heading++;
  else if (what === 5) indent = random(20);
  else {
    if (what === 6) row.tall = !row.tall;
    else if (what < 9) row.title = "Row " + random(1000);
    else if (what === 9) row.color = random(6);
    else row.open = random(4);
    return one;
  }
  return () => redrawAll();
};

const colors = ["#cc3333", "#33aa33", "#3355cc", "#bb8800", "#777777", "#118899"];
const Detail = ({ text }: { text: string }) => (
  <View style={{ marginLeft: 8, borderLeftWidth: 2, borderColor: "#999999" }}>
    <Text style={{ fontSize: 11 }}>
      {text} <Text style={{ fontWeight: "bold" }}>detail</Text> of it
    </Text>
  </View>
);
const RowView = ({ row }: { row: Row }) => {
  const [, again] = useState(0);
  const box = useRef<any>(null);
  redraw.set(row.id, () => again((n) => n + 1));
  useEffect(
    () => () => {
      redraw.delete(row.id);
    },
    []
  );
  return (
    <Pressable
      ref={box}
      style={{
        paddingVertical: row.tall ? 9 : 3,
        flexDirection: "row",
        backgroundColor: "#ffffff",
        opacity: row.kind === 4 ? 0.6 : 1,
        transform: row.kind === 3 ? [{ translateX: 6 }] : undefined
      }}
      onPress={() => console.log("pressed " + row.id)}
    >
      <View style={{ width: 14, height: 14, backgroundColor: colors[row.color] }}>
        {row.kind === 1 ? (
          <View
            style={{
              position: "absolute",
              right: -3,
              top: -3,
              width: 7,
              height: 7,
              backgroundColor: "#000000"
            }}
          />
        ) : null}
      </View>
      <View style={{ flex: 1, paddingLeft: 6 }}>
        <Text style={{ fontSize: 13 }}>
          {row.title} number {row.id}
        </Text>
        {Array.from({ length: row.open }, (_, i) => (
          <Detail key={i} text={row.title + "." + i} />
        ))}
      </View>
      {row.kind === 2 ? (
        <TextInput
          defaultValue={"field " + row.id}
          style={{ width: 90, height: 20, padding: 0, fontSize: 11 }}
        />
      ) : null}
    </Pressable>
  );
};
const Page = () => (
  <View
    style={{
      position: "absolute",
      left: 60,
      top: 200,
      right: 30,
      height: 120,
      backgroundColor: "#ffffcc"
    }}
  >
    <Text>A page over it</Text>
    <Pressable onPress={() => console.log("page")}>
      <Text>Close</Text>
    </Pressable>
  </View>
);
const App = () => {
  const [, again] = useState(0);
  redrawAll = () => again((n) => n + 1);
  useEffect(() => {
    let left = AT_ONCE ? 0 : STEPS;
    const turn = () => {
      if (!left) {
        console.log("order " + rows.map((row) => row.id).join(","));
        console.log("done");
        return;
      }
      left--;
      change()();
      setTimeout(turn, 0);
    };
    setTimeout(turn, 50);
  }, []);
  return (
    <View style={{ flex: 1, backgroundColor: "#eeeeee" }}>
      <Text style={{ height: 24 }}>Heading {heading}</Text>
      <ScrollView>
        <View style={{ paddingLeft: indent }}>
          {rows.map((row) => (
            <RowView key={row.id} row={row} />
          ))}
        </View>
      </ScrollView>
      {page ? <Page /> : null}
    </View>
  );
};
if (AT_ONCE) for (let i = 0; i < STEPS; i++) change();
AppRegistry.registerComponent("kept", () => App);
AppRegistry.runApplication("kept", { rootTag: 1 });
export default () => (
  <window title="Kept" w={400} h={700}>
    {renderApplication(1)}
  </window>
);
