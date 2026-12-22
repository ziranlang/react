import React, { useState } from "../index.c";
import {
  AppRegistry,
  FlatList,
  Image,
  ImageBackground,
  Pressable,
  ScrollView,
  SectionList,
  Text,
  TextInput,
  TouchableHighlight,
  TouchableOpacity,
  TouchableWithoutFeedback,
  View,
  renderApplication
} from "../native.c";

const report = (name: string) => (event: any) => {
  const { x, y, width, height } = event.nativeEvent.layout;
  console.log(`${name} ${x} ${y} ${width} ${height}`);
};

function Screen() {
  const [size, setSize] = useState(20);
  const [hidden, setHidden] = useState(false);
  const [measured, setMeasured] = useState(0);
  console.log("render", measured);
  return (
    <View style={{ width: 300 }}>
      <Pressable style={{ height: 20 }} onPress={() => setSize(26)} />
      <Pressable style={{ height: 20 }} onPress={() => setHidden(!hidden)} />
      <View style={{ height: size }} onLayout={report("first")} />
      <View
        style={{ height: 30, marginLeft: 12 }}
        onLayout={(event: any) => {
          report("second")(event);
          setMeasured(event.nativeEvent.layout.width);
        }}
      />
      <Text nativeID="measured" style={{ height: 20 }}>
        {"width " + measured}
      </Text>
      {!hidden && <View style={{ height: 5 }} onLayout={report("gone")} />}
      <Pressable style={{ height: 11 }} onLayout={report("Pressable")} />
      <Pressable
        style={({ pressed }: any) => ({ height: pressed ? 1 : 12 })}
        onLayout={report("Pressable style")}
      />
      <TouchableOpacity style={{ height: 13 }} onLayout={report("TouchableOpacity")} />
      <TouchableHighlight
        style={{ height: 14 }}
        onLayout={report("TouchableHighlight")}
      >
        <Text>a</Text>
      </TouchableHighlight>
      <TouchableWithoutFeedback onLayout={report("TouchableWithoutFeedback")}>
        <View style={{ height: 15 }} />
      </TouchableWithoutFeedback>
      <ScrollView style={{ height: 16 }} onLayout={report("ScrollView")} />
      <FlatList
        style={{ height: 17 }}
        data={[]}
        renderItem={() => null}
        onLayout={report("FlatList")}
      />
      <SectionList
        style={{ height: 18 }}
        sections={[]}
        renderItem={() => null}
        onLayout={report("SectionList")}
      />
      <Text style={{ height: 19 }} onLayout={report("Text")}>
        a
      </Text>
      <TextInput style={{ width: 300, height: 21 }} onLayout={report("TextInput")} />
      <Image
        source={{ uri: "missing.png" }}
        style={{ width: 22, height: 22 }}
        onLayout={report("Image")}
      />
      <ImageBackground
        source={{ uri: "missing.png" }}
        style={{ height: 23 }}
        onLayout={report("ImageBackground")}
      />
    </View>
  );
}

AppRegistry.registerComponent("Layouts", () => Screen);
AppRegistry.runApplication("Layouts", { rootTag: 83 });
export default () => (
  <window title="Layout events" w={400} h={600}>
    {renderApplication(83)}
  </window>
);
