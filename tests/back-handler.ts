import { AppRegistry, BackHandler, View, renderApplication } from "../native.c";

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
  /* Back also arrives when nothing in the app has the focus. */
  AppRegistry.registerComponent("Back", () => () => null);
  AppRegistry.runApplication("Back", { rootTag: 7 }, 1);
  const root = renderApplication(7) as any;
  if (!root.props.onDocumentKeyDown({ key: "Escape" }) || calls.join(",") !== "2,2") {
    throw new Error("Back without focus");
  }
  AppRegistry.unmountApplicationComponentAtRootTag(7);
  calls.pop();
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
