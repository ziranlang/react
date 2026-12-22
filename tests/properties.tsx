import React from "../index.c";
import {
  AppRegistry,
  FlatList,
  Image,
  ScrollView,
  Text,
  TextInput,
  View,
  renderApplication
} from "../native.c";

function expect(actual: unknown, wanted: unknown, label: string): void {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
}

// The first drawn element of a kind, with its attributes.
function find(node: any, tag: string): any {
  if (typeof node === "function") return find(node(), tag);
  if (Array.isArray(node)) {
    for (const child of node) {
      const found = find(child, tag);
      if (found) return found;
    }
    return null;
  }
  if (!node || typeof node !== "object") return null;
  return node.tag === tag ? node : find(node.children, tag);
}

let root = 0;
function attributes(element: any, tag: string): any {
  const name = `Properties${++root}`;
  AppRegistry.registerComponent(name, () => () => element);
  AppRegistry.runApplication(name, { rootTag: root });
  return find(renderApplication(root), tag).props;
}

export function probe() {
  let selection = "";
  const field = attributes(
    <TextInput
      maxLength={5}
      autoFocus
      keyboardType="email-address"
      autoComplete="password"
      cursorColor="#ff0000"
      textAlign="right"
      onSelectionChange={(event: any) => {
        const { start, end } = event.nativeEvent.selection;
        selection = `${start}-${end}`;
      }}
    />,
    "input"
  );
  expect(field.maxLength, 5, "maxLength");
  expect(field.autoFocus, true, "autoFocus");
  expect(field.inputMode, "email", "keyboardType");
  expect(field.autoComplete, "current-password", "autoComplete");
  expect(field.style.includes("caret-color:rgba(255, 0, 0, 1)"), true, "cursor");
  expect(field.style.includes("text-align:right"), true, "textAlign");
  field.onSelectionChange({ anchor: 4, caret: 1 });
  expect(selection, "1-4", "selection");
  expect(
    attributes(<TextInput keyboardType="url" inputMode="tel" />, "input").inputMode,
    "tel",
    "inputMode wins"
  );
  expect(
    attributes(<TextInput readOnly editable />, "input").disabled,
    true,
    "readOnly wins"
  );
  expect(attributes(<TextInput multiline rows={4} />, "textarea").rows, 4, "rows");

  let failure = "";
  const picture = attributes(
    <Image
      source={{ uri: "https://example.invalid/a.png" }}
      alt="A cat"
      onError={(event: any) => (failure = typeof event.nativeEvent.error)}
    />,
    "img"
  );
  expect(picture["aria-label"], "A cat", "alt");
  picture.onError({ type: "error" });
  expect(failure, "string", "onError");

  const drawn = (element: any) => JSON.stringify(plain(element));
  expect(
    drawn(<View pointerEvents="box-none" style={{ pointerEvents: "none" }} />).includes(
      "rn-box-none"
    ),
    true,
    "box-none"
  );
  expect(
    drawn(<View style={{ pointerEvents: "none" }} />).includes("pointer-events:none"),
    true,
    "pointerEvents in a style"
  );
  const list = <Text>row</Text>;
  const hidden = (element: any) => drawn(element).includes("scrollbar-width:none");
  expect(
    hidden(<ScrollView showsVerticalScrollIndicator={false}>{list}</ScrollView>),
    true,
    "no vertical indicator"
  );
  expect(
    hidden(<ScrollView showsHorizontalScrollIndicator={false} />),
    false,
    "the other direction"
  );
  expect(
    hidden(
      <FlatList
        horizontal
        data={[]}
        renderItem={null}
        showsHorizontalScrollIndicator={false}
      />
    ),
    true,
    "horizontal list"
  );
}

// Everything drawn, as styles and classes only.
function plain(element: any): any {
  const name = `Properties${++root}`;
  AppRegistry.registerComponent(name, () => () => element);
  AppRegistry.runApplication(name, { rootTag: root });
  const walk = (node: any): any =>
    typeof node === "function"
      ? walk(node())
      : Array.isArray(node)
        ? node.map(walk)
        : node && typeof node === "object"
          ? [node.props?.style, node.props?.className, walk(node.children)]
          : "";
  return walk(renderApplication(root));
}
