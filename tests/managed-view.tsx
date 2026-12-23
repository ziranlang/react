import React, { useState } from "../index.c";
import { AppRegistry, FlatList, Text, Pressable, renderApplication } from "../native.c";
const Label = React.memo(function Label(props: { label: string }) {
  const [label] = useState(props.label);
  return <Text>{label}</Text>;
});
function Screen() {
  return (
    <Pressable onPress={() => {}}>
      <Label label="Synthetic label" />
      <FlatList
        data={[]}
        renderItem={() => null}
        ListEmptyComponent={<Text>Synthetic empty</Text>}
        ListFooterComponent={() => <Text>Synthetic footer</Text>}
      />
    </Pressable>
  );
}
function text(node: any): string {
  if (Array.isArray(node)) return node.map(text).join(" ");
  if (typeof node === "function") return text(node());
  if (node && typeof node === "object") return text(node.children);
  return typeof node === "string" ? node : "";
}
export function probe() {
  Text({ children: "Direct synthetic label" });
  AppRegistry.registerComponent("ManagedProbe", () => Screen);
  AppRegistry.runApplication("ManagedProbe", { rootTag: 91 }, 1);
  const rendered = text(renderApplication(91));
  for (const label of ["Synthetic label", "Synthetic empty", "Synthetic footer"]) {
    if (!rendered.includes(label))
      throw new Error("Missing native list or memo child: " + label);
  }
  AppRegistry.unmountApplicationComponentAtRootTag(91);
  return 43;
}
