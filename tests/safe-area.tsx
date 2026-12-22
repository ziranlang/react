import { useState } from "../index.c";
import { AppRegistry, Text, renderApplication } from "../native.c";
import { SafeAreaProvider, useSafeAreaFrame, useSafeAreaInsets } from "../safe-area.c";

const seen: any[] = [];
let again: (value: number) => void;

function Inside() {
  const frame: any = useSafeAreaFrame();
  seen.push([frame, useSafeAreaInsets()]);
  return <Text>{frame.width}</Text>;
}

function Screen() {
  const [turn, setTurn] = useState(0);
  again = setTurn;
  return (
    <SafeAreaProvider key="area">
      <Inside />
      <Text>{turn}</Text>
    </SafeAreaProvider>
  );
}

/* Metrics that did not change keep their objects through every render. */
export function probe() {
  AppRegistry.registerComponent("Area", () => Screen);
  AppRegistry.runApplication("Area", { rootTag: 94 }, 1);
  for (let turn = 1; turn < 4; turn++) {
    (renderApplication(94) as any).children[0]();
    again(turn);
  }
  (renderApplication(94) as any).children[0]();
  const [frame, insets]: any = seen[0];
  if (seen.length < 4 || typeof frame.width !== "number" || insets.top !== 0) {
    throw new Error("The safe area has no metrics");
  }
  if (!seen.every((item: any) => item[0] === frame && item[1] === insets)) {
    throw new Error("Unchanged safe-area metrics were replaced");
  }
  AppRegistry.unmountApplicationComponentAtRootTag(94);
  return 45;
}
