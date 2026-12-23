import React, { useEffect, useRef, useState } from "../index.c";
import {
  AppRegistry,
  FlatList,
  ScrollView,
  Text,
  View,
  renderApplication,
  type ScrollViewInstance
} from "../native.c";

const rows = Array.from({ length: 50 }, (_, index) => ({ id: String(index) }));
// What the tall view told since the last step.
let told: string[] = [];
let heard = 0;
let listed = 0;
const place = (view: ScrollViewInstance | null) =>
  view ? `${view.scrollLeft} ${view.scrollTop}` : "gone";

function Screen() {
  const tall = useRef<ScrollViewInstance>(null);
  const wide = useRef<ScrollViewInstance>(null);
  const list = useRef<any>(null);
  const [messages, setMessages] = useState(20);
  useEffect(() => {
    if (messages > 20) {
      // A chat follows its last message.
      tall.current!.scrollToEnd({ animated: true });
    }
  }, [messages]);
  useEffect(() => {
    const steps: [string, () => void][] = [
      ["start", () => {}],
      ["to", () => tall.current!.scrollTo({ y: 130, animated: false })],
      ["twice", () => (tall.current!.scrollTo({ y: 40 }), tall.current!.scrollTo(90))],
      ["end", () => tall.current!.scrollToEnd()],
      [
        "turned",
        () => {
          tall.current!.scrollTo({ y: 0 });
          setTimeout(() => tall.current!.scrollTo({ y: 180 }), 120);
        }
      ],
      ["same place", () => tall.current!.scrollTo({ y: 180 })],
      ["past", () => tall.current!.scrollTo({ y: 99999 })],
      ["top", () => tall.current!.scrollTo({ x: 0, y: -5 })],
      ["grown", () => setMessages(21)],
      ["wide to", () => wide.current!.scrollTo({ x: 70 })],
      ["wide end", () => wide.current!.getScrollResponder().scrollToEnd()],
      ["list", () => list.current.scrollToIndex({ index: 20 })],
      ["list end", () => list.current.scrollToEnd()]
    ];
    const run = (index: number) => {
      if (index === steps.length) {
        console.log("done");
        return;
      }
      steps[index][1]();
      setTimeout(() => {
        const name = steps[index][0];
        const way = heard > 3 ? "gradual" : heard ? "at once" : "still";
        console.log(
          [
            `${name}: ${place(tall.current)} | ${place(wide.current)} | ${listed}`,
            way,
            ...told
          ].join(" ")
        );
        told = [];
        heard = 0;
        run(index + 1);
      }, 600);
    };
    setTimeout(() => run(0), 150);
  }, []);
  return (
    <View style={{ width: 300 }}>
      <ScrollView
        ref={tall}
        style={{ height: 100 }}
        onScroll={() => void heard++}
        onMomentumScrollBegin={(event: any) => {
          told.push("glide " + event.nativeEvent.velocity.y);
        }}
        onMomentumScrollEnd={() => void told.push("rest")}
      >
        {rows.slice(0, messages).map((row) => (
          <Text key={row.id} style={{ height: 24 }}>
            {row.id}
          </Text>
        ))}
        {messages > 20 && <View style={{ height: 35 }} />}
      </ScrollView>
      <ScrollView ref={wide} horizontal style={{ height: 40 }}>
        <View style={{ width: 500, height: 40 }} />
      </ScrollView>
      <FlatList
        ref={list}
        horizontal
        style={{ height: 50 }}
        data={rows}
        getItemLayout={(_: any, index: number) => ({
          length: 60,
          offset: 60 * index,
          index
        })}
        onScroll={(event: any) => void (listed = event.nativeEvent.contentOffset.x)}
        renderItem={({ item }: any) => <Text style={{ width: 60 }}>{item.id}</Text>}
      />
    </View>
  );
}

AppRegistry.registerComponent("Scrolling", () => Screen);
AppRegistry.runApplication("Scrolling", { rootTag: 1 });

export default () => (
  <window title="Scrolling" w={320} h={240}>
    {renderApplication(1)}
  </window>
);
