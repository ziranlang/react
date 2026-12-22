import { AppRegistry, renderApplication } from "../native.c";

function Screen(props: { title: string }) {
  return props.title;
}

/* The app sits inside the root view. */
const shown = (tag: number) => (renderApplication(tag) as any).children[0]();

export function probe() {
  AppRegistry.registerComponent("Gallery", () => Screen);
  AppRegistry.registerComponent("Details", () => Screen, true);
  const sections = AppRegistry.getSectionKeys();
  if (sections.length !== 1 || sections[0] !== "Details")
    throw new Error("Only the explicit section should be registered as a section");
  AppRegistry.runApplication("Gallery", {
    rootTag: 5,
    initialProps: { title: "First" }
  });
  if (shown(5) !== "First") throw new Error("Missing app root");
  AppRegistry.setSurfaceProps("Gallery", {
    rootTag: 5,
    initialProps: { title: "Second" }
  });
  if (shown(5) !== "Second") throw new Error("Missing props update");
  AppRegistry.runApplication(
    "Details",
    {
      rootTag: 6,
      initialProps: { title: "Third" }
    },
    1
  );
  if (shown(6) !== "Third") throw new Error("Explicit display mode");
  AppRegistry.unmountApplicationComponentAtRootTag(5);
  AppRegistry.unmountApplicationComponentAtRootTag(6);
  if (renderApplication(5) !== null) throw new Error("Stale app root");
  return 43;
}
