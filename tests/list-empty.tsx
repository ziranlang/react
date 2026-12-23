import { createElement } from "../index.c";
import { AppRegistry, FlatList, Text, View, renderApplication } from "../native.c";

function text(node: any): string {
  if (Array.isArray(node)) return node.map(text).join("");
  if (typeof node === "function") return text(node());
  if (node && typeof node === "object") return text(node.children);
  return node === null || node === undefined || node === false ? "" : String(node);
}

function Empty() {
  return <Text>Start your library</Text>;
}

for (const mode of ["element", "component", "created"]) {
  function Screen() {
    return (
      <View style={{ flex: 1 }}>
        <FlatList
          data={[]}
          renderItem={() => <Text>Unexpected item</Text>}
          ListEmptyComponent={
            mode === "component" ? (
              Empty
            ) : mode === "created" ? (
              createElement(Empty, {})
            ) : (
              <Empty />
            )
          }
        />
      </View>
    );
  }
  AppRegistry.registerComponent(mode, () => Screen);
  AppRegistry.runApplication(mode, { rootTag: 81 });
  const actual = text(renderApplication(81));
  if (actual !== "Start your library") throw new Error(`${mode}: ${actual}`);
  AppRegistry.unmountApplicationComponentAtRootTag(81);
}
console.log("FlatList empty element and component pass");

/* No window: this program only prints. */
export {};
