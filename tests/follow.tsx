import React, { useEffect, useRef } from "../index.c";
import {
  AppRegistry,
  ScrollView,
  TextInput,
  View,
  renderApplication,
  type HostInstance,
  type ScrollViewProps
} from "../native.c";

let second = () => {};

/** A list of 300 in a box of 100, with a field near its end. */
function List({ name, ...props }: ScrollViewProps & { name: string }) {
  const field = useRef<HostInstance>(null);
  useEffect(() => {
    if (name === "follows") {
      second = () => field.current!.focus();
    } else {
      setTimeout(() => field.current!.focus(), 300);
    }
  }, []);
  return (
    <ScrollView
      style={{ width: 100, height: 100, backgroundColor: "#ffffff" }}
      onScroll={(event) => {
        if (event.nativeEvent.contentOffset.y > 0) {
          console.log(name);
        }
      }}
      {...props}
    >
      <View style={{ height: 240 }} />
      <TextInput
        ref={field}
        style={{ height: 30 }}
        onFocus={() => {
          console.log("focus");
          if (name === "rests") {
            setTimeout(second, 300);
          }
        }}
      />
      <View style={{ height: 30 }} />
    </ScrollView>
  );
}

const Screen = () => (
  <View style={{ flexDirection: "row" }}>
    <List name="rests" scrollsChildToFocus={false} />
    <List name="follows" />
  </View>
);

AppRegistry.registerComponent("Follow", () => Screen);
AppRegistry.runApplication("Follow", { rootTag: 1 });

export default () => (
  <window title="Follow" w={200} h={100}>
    {renderApplication(1)}
  </window>
);
