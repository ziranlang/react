import {
  Alert,
  AppRegistry,
  Clipboard,
  ScrollView,
  ToastAndroid,
  View,
  renderApplication
} from "../native.c";

function App() {
  return (
    <ScrollView endFillColor="#00ff00">
      <View style={{ height: 100, backgroundColor: "#0000ff" }} />
    </ScrollView>
  );
}

const ask = () =>
  Alert.alert("Delete?", "It can't be undone.", [
    { text: "Cancel", style: "cancel", onPress: () => console.log("cancel") },
    {
      text: "Delete",
      style: "destructive",
      onPress: async () => {
        console.log("delete");
        Clipboard.setString("copied");
        console.log(await Clipboard.getString());
        ToastAndroid.show("Deleted", ToastAndroid.SHORT);
        console.log("toast");
      }
    }
  ]);

AppRegistry.registerComponent("Notices", () => App);
AppRegistry.runApplication("Notices", { rootTag: 1 });
setTimeout(() => console.log("ready"), 700);
setTimeout(() => {
  ask();
  console.log("asked");
}, 2500);

export default () => (
  <window title="Notices" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
