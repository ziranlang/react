/* A square moves with a part of LayoutAnimation that starts late. */
import { useState } from "../index.c";
import { AppRegistry, LayoutAnimation, renderApplication, View } from "../native.c";

function Moving() {
  const [left, setLeft] = useState(0);
  const go = () => {
    LayoutAnimation.configureNext(
      { duration: 1000, update: { type: "linear", delay: 1500 } },
      () => console.log("end")
    );
    setLeft(200);
    console.log("go");
  };
  return (
    <View
      style={{ width: 240, height: 80, backgroundColor: "white" }}
      onTouchStart={go}
    >
      <View
        style={{ width: 40, height: 40, marginLeft: left, backgroundColor: "red" }}
      />
    </View>
  );
}

AppRegistry.registerComponent("moving", () => Moving);
AppRegistry.runApplication("moving", { rootTag: 1 });

export default () => (
  <window title="Layout animation" w={240} h={120}>
    {renderApplication(1)}
  </window>
);
