import { useState } from "../index.c";
import { AppRegistry, Modal, renderApplication, Text, View } from "../native.c";

let show: (type: "none" | "slide" | "fade" | null) => void = () => {};
let closed = 0;

/* A white page with a black dialog in it. */
const App = () => {
  const [type, setType] = useState<"none" | "slide" | "fade" | null>(null);
  const [last, setLast] = useState<"none" | "slide" | "fade">("none");
  show = (next) => {
    if (next) {
      setLast(next);
    }
    setType(next);
  };
  return (
    <View style={{ flex: 1, backgroundColor: "#ffffff" }}>
      <Text>Page</Text>
      <Modal
        visible={type !== null}
        animationType={last}
        backdropColor="#000000"
        onRequestClose={() => closed++}
        onShow={() => console.log("shown", last)}
      >
        <View style={{ width: 50, height: 50, backgroundColor: "#ff0000" }} />
      </Modal>
    </View>
  );
};

AppRegistry.registerComponent("modal", () => App);
AppRegistry.runApplication("modal", { rootTag: 1 });

const steps: ["none" | "slide" | "fade" | null, string][] = [
  ["none", "none opens"],
  [null, "none closes"],
  ["slide", "slide opens"],
  [null, "slide closes"],
  ["fade", "fade opens"],
  [null, "fade closes"]
];

function next(at: number) {
  if (at === steps.length) {
    console.log("done", closed);
    return;
  }
  console.log(steps[at][1]);
  show(steps[at][0]);
  setTimeout(() => next(at + 1), 800);
}
// On a busy computer the first picture takes a while.
setTimeout(() => next(0), 4000);

export default () => (
  <window title="Modal" w={400} h={600}>
    {renderApplication(1)}
  </window>
);
