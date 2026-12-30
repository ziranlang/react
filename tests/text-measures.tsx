import React, { useEffect, useRef, useState } from "../index.c";
import {
  AppRegistry,
  Pressable,
  ScrollView,
  Text,
  TextInput,
  View,
  renderApplication,
  type ScrollViewInstance
} from "../native.c";

/* The lines of texts, the contents of fields, a header that hides, the preferred focus
 * and the color of selected text. tests/ui/react_text_measures.py reads what this
 * prints and looks at the window. */
const lines: Record<string, any[]> = {};
const keep = (name: string) => (event: any) => {
  lines[name] = event.nativeEvent.lines;
};
const sizes: string[] = [];
const scrolled: number[] = [];
const long = "one two three four five six seven eight nine ten";

function Screen() {
  const [value, setValue] = useState("a");
  const scroll = useRef<ScrollViewInstance>(null);
  const header = useRef<any>(null);
  const field = useRef<any>(null);
  const tops: number[] = [];
  const top = () =>
    header.current.measureInWindow((_x: number, y: number) => tops.push(y));
  const steps = [
    () => setValue("a\nb\nc\nd\ne\nf"),
    () => field.current.focus(),
    () => (scroll.current as any).scrollTo({ y: 10, animated: false }),
    top,
    () => (scroll.current as any).scrollTo({ y: 200, animated: false }),
    top,
    () => (scroll.current as any).scrollTo({ y: 188, animated: false }),
    top,
    () => (scroll.current as any).scrollTo({ y: 0, animated: false }),
    top
  ];
  useEffect(() => {
    steps.forEach((step, index) => setTimeout(step, 300 * (index + 1)));
    setTimeout(
      () => {
        console.log(JSON.stringify({ lines, sizes, scrolled, tops }));
        console.log("done");
      },
      300 * (steps.length + 2)
    );
  }, []);
  return (
    <View style={{ width: 300 }}>
      <Text
        style={{ height: 40, fontSize: 24, userSelect: "text" }}
        selectionColor="#00ff00"
      >
        Selected
      </Text>
      <Text style={{ width: 120, fontSize: 20 }} onTextLayout={keep("plain")}>
        {long}
      </Text>
      <Text
        style={{ width: 120, fontSize: 20 }}
        numberOfLines={1}
        adjustsFontSizeToFit
        onTextLayout={keep("fitted")}
      >
        one two three four
      </Text>
      <Text
        style={{ width: 120, fontSize: 20 }}
        numberOfLines={1}
        adjustsFontSizeToFit
        minimumFontScale={0.8}
        onTextLayout={keep("limited")}
      >
        {long}
      </Text>
      <Text
        style={{ width: 120, height: 40, fontSize: 30 }}
        adjustsFontSizeToFit
        onTextLayout={keep("boxed")}
      >
        {long}
      </Text>
      <TextInput
        ref={field}
        multiline
        value={value}
        style={{ height: 60, width: 200, fontSize: 16, padding: 0 }}
        onContentSizeChange={(event) => {
          const { width, height } = event.nativeEvent.contentSize;
          sizes.push(`${width} ${height}`);
        }}
        onScroll={(event: any) => scrolled.push(event.nativeEvent.contentOffset.y)}
      />
      <ScrollView
        ref={scroll}
        style={{ height: 100 }}
        stickyHeaderIndices={[0]}
        stickyHeaderHiddenOnScroll
      >
        <View ref={header} style={{ height: 30, backgroundColor: "red" }} />
        <View style={{ height: 600 }} />
      </ScrollView>
    </View>
  );
}

function Focus() {
  return (
    <View>
      <Pressable onFocus={() => console.log("first")}>
        <Text>first</Text>
      </Pressable>
      <Pressable hasTVPreferredFocus onFocus={() => console.log("preferred")}>
        <Text>second</Text>
      </Pressable>
    </View>
  );
}

AppRegistry.registerComponent("Measures", () => () => (
  <View>
    <Screen />
    <Focus />
  </View>
));
AppRegistry.runApplication("Measures", { rootTag: 1 });

export default () => (
  <window title="Measures" w={320} h={700}>
    {renderApplication(1)}
  </window>
);
