import { AppRegistry, Pressable, renderApplication, Text, View } from "../native.c";

/* The keyboard reaches every Pressable and shows where it is. A tap shows nothing. */
const App = () => (
  <View style={{ padding: 20 }}>
    {["a", "b", "c"].map((name) => (
      <Pressable
        key={name}
        style={{ height: 60, backgroundColor: "#ffff00" }}
        nativeID={name}
        onLongPress={(event) => console.log("held", event.currentTarget.id)}
        onPress={(event) => console.log("pressed", event.currentTarget.id)}
      >
        <Text>{name}</Text>
      </Pressable>
    ))}
  </View>
);

AppRegistry.registerComponent("press", () => App);
AppRegistry.runApplication("press", { rootTag: 1 });
setTimeout(() => console.log("ready"), 1000);

export default () => (
  <window title="Press" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
