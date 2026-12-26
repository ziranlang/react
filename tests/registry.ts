import {
  createElement,
  startTransition,
  useActionState,
  useEffect,
  useReducer,
  useState
} from "../index.c";
import { AppRegistry, renderApplication, View } from "../native.c";

/* The app sits inside the root view. */
const shown = (tag: number) => (renderApplication(tag) as any).children[0]();

function checkRemovedUpdates() {
  let remove = () => {};
  let dispatch = () => {};
  let calls = 0;
  const increment = (value: number) => {
    calls++;
    return value + 1;
  };
  function Child() {
    const [, reduce] = useReducer(increment, 0);
    const [, act] = useActionState(increment, 0);
    dispatch = () => {
      reduce(1);
      act(1);
    };
    return null;
  }
  function Parent() {
    const [visible, show] = useState(true);
    remove = () => show(false);
    return createElement(View, {}, visible ? createElement(Child, {}) : null);
  }
  AppRegistry.registerComponent("Queue", () => Parent);
  AppRegistry.runApplication("Queue", { rootTag: 7 });
  shown(7);
  dispatch();
  if (calls !== 2) {
    throw Error("Missing live updates");
  }
  startTransition(dispatch);
  remove();
  const parent = shown(7);
  parent.props.onFrame(16);
  dispatch();
  if (calls !== 2) {
    throw Error("Removed child ran a queued or late reducer");
  }
  AppRegistry.unmountApplicationComponentAtRootTag(7);
}

function checkDocuments() {
  const views: any[] = [];
  function Surface({ tag }: { tag: number }) {
    return createElement(View, {
      nativeID: `surface${tag}`,
      ref: (view: any) => {
        views[tag] = view;
      }
    });
  }
  AppRegistry.registerComponent("Surface", () => Surface);
  function mount(tag: number) {
    AppRegistry.runApplication("Surface", { rootTag: tag, initialProps: { tag } });
    const refresh = (renderApplication(tag) as any).children[0];
    refresh();
    const root = views[tag].ownerDocument.documentElement;
    if (!root.isConnected) {
      throw Error("Missing mounted document");
    }
    return { root, refresh };
  }
  const first = mount(5);
  const other = mount(6);
  AppRegistry.unmountApplicationComponentAtRootTag(5);
  if (first.root.isConnected || !other.root.isConnected) {
    throw Error("Unmount left an incorrect set of connected documents");
  }
  const replacement = mount(5);
  first.refresh();
  if (
    first.root.isConnected ||
    !replacement.root.isConnected ||
    !other.root.isConnected
  ) {
    throw Error("Stale refresh changed the new surface");
  }
  AppRegistry.unmountApplicationComponentAtRootTag(5);
  AppRegistry.unmountApplicationComponentAtRootTag(6);
}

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
  checkDocuments();
  checkRemovedUpdates();
  return 43;
}
