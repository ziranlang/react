import React, { useEffect, useRef, useState } from "../index.c";
import { Animated, AppRegistry, FlatList, ScrollView, View } from "../native.c";

/* Headers that a program draws itself get the place of the scroll view, their own place
 * and that of the next header. */
const lines: string[] = [];
let names = 0;
const Header = (props: any) => {
  const [name] = useState(() => `head ${names++}`);
  useEffect(() => {
    props.ref({ setNextHeaderY: (y: number) => lines.push(`${name}: next at ${y}`) });
    const id = props.scrollAnimatedValue.addListener(({ value }: any) =>
      lines.push(`${name}: scrolled to ${value}`)
    );
    return () => {
      props.scrollAnimatedValue.removeListener(id);
      props.ref(null);
    };
  }, []);
  return (
    <Animated.View
      onLayout={(event: any) => {
        lines.push(`${name}: at ${event.nativeEvent.layout.y}`);
        props.onLayout(event);
      }}
      style={{ transform: [{ translateY: props.scrollAnimatedValue }] }}
    >
      {props.children}
    </Animated.View>
  );
};

const tell = (title: string) => {
  console.log(title);
  for (const line of lines.sort()) {
    console.log("  " + line);
  }
  lines.length = 0;
};

const row = (key: any) => <View key={key} style={{ height: 40 }} />;
const App = ({ list, next }: any) => {
  const ref = useRef<any>(null);
  useEffect(() => {
    setTimeout(() => {
      tell(list ? "list" : "view");
      if (list) {
        ref.current.scrollToOffset({ offset: 30, animated: false });
      } else {
        ref.current.scrollTo({ y: 30, animated: false });
      }
      setTimeout(() => {
        tell("moved");
        if (list) {
          console.log("done");
        } else {
          names = 0;
          next();
        }
      }, 400);
    }, 600);
  }, []);
  const common = {
    ref,
    stickyHeaderIndices: [0, 3],
    StickyHeaderComponent: Header
  };
  const page = list ? (
    <FlatList
      {...common}
      data={[0, 1, 2, 3, 4, 5]}
      keyExtractor={(item: any) => String(item)}
      renderItem={({ item }: any) => row(item)}
    />
  ) : (
    <ScrollView {...common}>{[0, 1, 2, 3, 4, 5].map(row)}</ScrollView>
  );
  return <View style={{ height: 100 }}>{page}</View>;
};

const Root = () => {
  const [list, setList] = useState(false);
  return <App key={String(list)} list={list} next={() => setList(true)} />;
};

AppRegistry.registerComponent("headers", () => Root);
AppRegistry.runApplication("headers", { rootTag: 1 });
