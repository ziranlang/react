import { AppRegistry, View } from "../native.c";
import { AndroidField } from "../underline_test.c";

const fields: any[] = [
  { underlineColorAndroid: "#ff0000" },
  { underlineColorAndroid: "transparent" },
  {},
  {
    underlineColorAndroid: "#0000ff",
    style: { height: 60, backgroundColor: "#ffff00" }
  },
  { underlineColorAndroid: "red", style: { padding: 0 } },
  { underlineColorAndroid: "red", editable: false },
  { underlineColorAndroid: "red", autoFocus: true, showSoftInputOnFocus: false },
  { underlineColorAndroid: 0x00ff0080, multiline: true },
  {
    underlineColorAndroid: "red",
    style: { backgroundImage: "linear-gradient(green, green)" }
  }
];

function App() {
  return (
    <View style={{ backgroundColor: "white", flex: 1 }}>
      {fields.map((field, i) => (
        <AndroidField
          key={i}
          caretHidden
          {...field}
          style={[{ width: 200, height: 30 }, field.style]}
        />
      ))}
    </View>
  );
}

AppRegistry.registerComponent("Underline", () => App);
setTimeout(() => console.log("ready"), 500);
