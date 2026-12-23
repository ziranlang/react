/* A page of photos as phones take them, from files. The test in the main repository
 * supplies them and measures the memory. */
import { AppRegistry, Image, renderApplication, StyleSheet, View } from "../native.c";

const folder = "file:///photos/";
const names = Array.from({ length: 20 }, (_, i) => i + ".jpg");

function App() {
  return (
    <View style={styles.page}>
      {names.map((name) => (
        <Image
          key={name}
          source={{ uri: folder + name }}
          fadeDuration={0}
          style={styles.photo}
          onLoad={() => console.log(name, "loaded")}
          onError={(event: { nativeEvent: { error: string } }) =>
            console.log(name, event.nativeEvent.error)
          }
        />
      ))}
    </View>
  );
}

const styles = StyleSheet.create({
  page: {
    flex: 1,
    flexDirection: "row",
    flexWrap: "wrap",
    backgroundColor: "#0000ff"
  },
  photo: { width: 80, height: 80 }
});
AppRegistry.registerComponent("photos", () => App);
AppRegistry.runApplication("photos", { rootTag: 1 });
export default () => (
  <window title="Large photos" width={400} height={400}>
    {renderApplication(1)}
  </window>
);
