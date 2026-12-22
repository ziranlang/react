// A program without a window that uses React Native.
import { StyleSheet } from "../native";

const style = StyleSheet.flatten([{ margin: 1 }, { margin: 2, padding: 3 }]);
if (style.margin !== 2 || style.padding !== 3) {
  throw new Error("StyleSheet.flatten returned " + JSON.stringify(style));
}
console.log("PASS React Native without a window");
