import { useEffect, useState } from "../index.c";
import { AppRegistry, renderApplication } from "../native.c";

/* The app sits inside the root view. */
const shown = (tag: number) => (renderApplication(tag) as any).children[0]();

export function probe() {
  const renders: string[] = [];
  const removed: string[] = [];
  let update = (_: string) => {};
  function Screen(props: { title: string }) {
    const [suffix, setSuffix] = useState("");
    update = setSuffix;
    renders.push(props.title);
    useEffect(() => {
      return () => {
        removed.push(props.title);
      };
    }, []);
    return props.title + suffix;
  }
  AppRegistry.registerComponent("Gallery", () => Screen);
  AppRegistry.registerComponent("Details", () => Screen, true);
  const sections = AppRegistry.getSectionKeys();
  if (sections.length !== 1 || sections[0] !== "Details") {
    throw new Error("Only the explicit section should be registered as a section");
  }
  AppRegistry.runApplication("Gallery", {
    rootTag: 5,
    initialProps: { title: "First" }
  });
  if (shown(5) !== "First") {
    throw new Error("Missing app root");
  }
  if (shown(5) !== "First" || renders.join() !== "First") {
    throw new Error("Unchanged surface rendered twice");
  }
  AppRegistry.setSurfaceProps("Gallery", {
    rootTag: 5,
    initialProps: { title: "Second" }
  });
  if (renders.join() !== "First") {
    throw new Error("Rendered before host refresh");
  }
  if (shown(5) !== "Second") {
    throw new Error("Missing props update");
  }
  update("!");
  AppRegistry.setSurfaceProps("Gallery", {
    rootTag: 5,
    initialProps: { title: "Updated" }
  });
  if (shown(5) !== "Updated!") {
    throw new Error("Lost props or pending state");
  }
  AppRegistry.runApplication(
    "Details",
    {
      rootTag: 6,
      initialProps: { title: "Third" }
    },
    1
  );
  if (shown(6) !== "Third") {
    throw new Error("Explicit display mode");
  }
  AppRegistry.unmountApplicationComponentAtRootTag(5);
  AppRegistry.unmountApplicationComponentAtRootTag(5);
  if (removed.join() !== "First" || shown(6) !== "Third") {
    throw new Error("Expected cleanup for only the first surface");
  }
  AppRegistry.unmountApplicationComponentAtRootTag(6);
  if (removed.join() !== "First,Third") {
    throw new Error("Missing surface cleanup");
  }
  if (renderApplication(5) !== null) {
    throw new Error("Stale app root");
  }
  return 43;
}
