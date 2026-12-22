import React, { useState } from "../index.c";
import {
  AppRegistry,
  FlatList,
  Text,
  TextInput,
  View,
  renderApplication,
  useWindowDimensions
} from "../native.c";

function Screen() {
  const size = useWindowDimensions();
  const [initial] = useState(size.width);
  if (initial !== 1180) throw new Error(`Initial window width was ${initial}`);
  console.log("window dimensions", size.width, size.height, "initial", initial);
  const report = (name: string) => (event: any) =>
    console.log(name, JSON.stringify(event.nativeEvent.layout));
  return (
    <View style={{ flex: 1 }} onLayout={report("root")}>
      <View
        style={{ flexDirection: "row", height: 56, alignItems: "center" }}
        onLayout={report("header")}
      >
        <Text style={{ width: 180 }}>Photos</Text>
        <View
          style={{ flex: 1, maxWidth: 480, marginHorizontal: "auto", height: 36 }}
          onLayout={report("search")}
        >
          <TextInput
            placeholder="Search"
            placeholderTextColor="#777777"
            style={{ color: "#222222" }}
          />
        </View>
        <Text style={{ width: 100 }}>Settings</Text>
      </View>
      <View style={{ flex: 1, flexDirection: "row" }} onLayout={report("body")}>
        {initial >= 900 && (
          <View style={{ width: 220 }}>
            <Text>Sidebar</Text>
          </View>
        )}
        <FlatList
          style={{ flex: 1 }}
          data={[]}
          renderItem={() => <Text>Unexpected item</Text>}
          ListEmptyComponent={
            <View style={{ padding: 48 }} onLayout={report("empty")}>
              <Text>Start your library</Text>
            </View>
          }
        />
      </View>
    </View>
  );
}
AppRegistry.registerComponent("InitialLayout", () => Screen);
AppRegistry.runApplication("InitialLayout", { rootTag: 82 });
export default () => (
  <window title="Initial layout test" w={1180} h={800}>
    {renderApplication(82)}
  </window>
);
