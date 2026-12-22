import { BackHandler, View } from "../native.c";

export function probe() {
  const calls: number[] = [];
  const first = BackHandler.addEventListener("hardwareBackPress", () => {
    calls.push(1);
    return false;
  });
  const second = BackHandler.addEventListener("hardwareBackPress", () => {
    calls.push(2);
    return true;
  });
  const view = View({});
  view.props.onKeyDown({ key: "Escape" });
  if (calls.join(",") !== "2") {
    throw new Error("Back listener order/consumption");
  }
  second.remove();
  view.props.onKeyDown({ key: "Escape" });
  if (calls.join(",") !== "2,1") {
    throw new Error("Back subscription removal");
  }
  first.remove();
  view.props.onKeyDown({ key: "Escape" });
  if (calls.join(",") !== "2,1") {
    throw new Error("Back cleanup left a listener");
  }
  return 43;
}
