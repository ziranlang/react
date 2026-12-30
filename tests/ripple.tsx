import {
  AppRegistry,
  Pressable,
  renderApplication,
  Text,
  TouchableNativeFeedback,
  View
} from "../native.c";

/* Boxes of 100 with a ripple below and above a green square, without an edge, and with
 * a radius and a part of its color. */
const box = { width: 100, height: 100, backgroundColor: "white" } as const;
const square = {
  position: "absolute",
  left: 40,
  top: 40,
  width: 20,
  height: 20,
  backgroundColor: "#00ff00"
} as const;
const red = "#ff0000";
const App = () => (
  <View style={{ flexDirection: "row", flexWrap: "wrap", width: 400 }}>
    <Pressable style={box} android_ripple={{ color: red }}>
      <View style={square} />
    </Pressable>
    <Pressable style={box} android_ripple={{ color: red, foreground: true }}>
      <View style={square} />
    </Pressable>
    <View style={{ ...box, padding: 30 }}>
      <Pressable
        style={{ width: 40, height: 40 }}
        android_ripple={{ color: red, borderless: true, radius: 35 }}
      />
    </View>
    <Pressable
      style={{ ...box, borderRadius: 50, backgroundColor: undefined }}
      android_ripple={{ color: red, alpha: 0.5 }}
    />
    <TouchableNativeFeedback background={TouchableNativeFeedback.Ripple(red, false)}>
      <View style={box}>
        <View style={square} />
      </View>
    </TouchableNativeFeedback>
    <TouchableNativeFeedback
      useForeground
      background={TouchableNativeFeedback.Ripple(red, false)}
    >
      <View style={box}>
        <View style={square} />
      </View>
    </TouchableNativeFeedback>
    <TouchableNativeFeedback>
      <View style={box}>
        <Text>gray</Text>
      </View>
    </TouchableNativeFeedback>
  </View>
);

AppRegistry.registerComponent("ripple", () => App);
AppRegistry.runApplication("ripple", { rootTag: 1 });
setTimeout(() => console.log("ready"), 1000);

export default () => (
  <window title="Ripple" w={400} h={300}>
    {renderApplication(1)}
  </window>
);
