import { useEffect, useState } from "../index.c";
import { AppRegistry, renderApplication, Text, TextInput, View } from "../native.c";

/* A field that appears above the focused one takes neither its focus nor its text. */
function App() {
  const [n, setN] = useState(0);
  useEffect(() => {
    const timer = setInterval(() => setN((old) => old + 1), 1500);
    return () => clearInterval(timer);
  }, []);
  console.log("draw", n);
  return (
    <View>
      {n >= 3 && (
        <TextInput
          key="new"
          defaultValue="new"
          onFocus={() => console.log("focus new")}
          onChangeText={(t) => console.log("new", t)}
        />
      )}
      <TextInput
        key="a"
        defaultValue="a"
        autoFocus={true}
        onFocus={() => console.log("focus a")}
        onBlur={() => console.log("blur a")}
        onChangeText={(t) => console.log("a", t)}
      />
      <TextInput
        key="b"
        defaultValue="b"
        onFocus={() => console.log("focus b")}
        onChangeText={(t) => console.log("b", t)}
      />
      <Text>end</Text>
    </View>
  );
}

AppRegistry.registerComponent("App", () => App);
AppRegistry.runApplication("App", { rootTag: 1, initialProps: {} });
export default () => (
  <window title="Focus" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
