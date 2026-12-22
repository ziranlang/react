import React, { useState } from "../index.c";
import { AppRegistry, FlatList, Text, View, renderApplication } from "../native.c";

function expect(actual: unknown, wanted: unknown, label: string): void {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
}

// Texts of a drawn tree; every element of ROWS keeps its texts in brackets.
function draw(node: any, rows: string): string {
  if (typeof node === "function") return draw(node(), rows);
  if (Array.isArray(node)) {
    return node.map((child: any) => draw(child, rows)).join("");
  }
  if (!node || typeof node !== "object") {
    return typeof node === "string" || typeof node === "number" ? `${node}` : "";
  }
  const inner = draw(node.children, rows);
  const style = node.props?.style;
  return typeof style === "string" && style.includes(rows) ? `[${inner}]` : inner;
}

type Item = { id: string };
const items = (count: number): Item[] =>
  Array.from({ length: count }, (_, index) => ({ id: `i${index}` }));

let tag = 0;
function show(element: () => any) {
  const name = `Columns${++tag}`;
  const root = tag;
  AppRegistry.registerComponent(name, () => element);
  AppRegistry.runApplication(name, { rootTag: root });
  return () => draw(renderApplication(root), "gap:16px");
}

function thrown(element: () => any): string {
  try {
    show(element)();
  } catch (error: any) {
    return error.message;
  }
  return "";
}

export function probe() {
  const seen: number[] = [];
  const keys: string[] = [];
  const grid = show(() => (
    <FlatList
      data={items(12)}
      numColumns={5}
      columnWrapperStyle={{ gap: 16 }}
      keyExtractor={(item: Item, index: number) => {
        keys.push(`${item.id}:${index}`);
        return item.id;
      }}
      ListHeaderComponent={<Text>head </Text>}
      ItemSeparatorComponent={() => <Text>-</Text>}
      renderItem={({ item, index }: { item: Item; index: number }) => {
        seen.push(index);
        return index === 6 ? null : <Text>{item.id} </Text>;
      }}
    />
  ));
  expect(grid(), "head [i0 i1 i2 i3 i4 ]-[i5 i7 i8 i9 ]-[i10 i11 ]", "rows of five");
  expect(seen.join(), "0,1,2,3,4,5,6,7,8,9,10,11", "item indices");
  expect(keys.slice(0, 6).join(), "i0:0,i1:1,i2:2,i3:3,i4:4,i5:5", "keys");

  const asked: number[] = [];
  const windowed = show(() => (
    <FlatList
      data={items(1000)}
      numColumns={2}
      columnWrapperStyle={{ gap: 16 }}
      initialNumToRender={3}
      initialScrollIndex={100}
      getItemLayout={(_data: any, index: number) => {
        asked.push(index);
        return { length: 50, offset: 50 * index, index };
      }}
      renderItem={({ item }: { item: Item }) => <Text>{item.id} </Text>}
    />
  ));
  expect(windowed(), "[i200 i201 ][i202 i203 ][i204 i205 ]", "only the first window");
  expect(Math.max(...asked), 499, "layout counts rows");

  const Component = ({ item, index }: any) => (
    <Text>
      {item.id}={index}{" "}
    </Text>
  );
  expect(
    show(() => <FlatList data={items(2)} ListItemComponent={Component} />)().trim(),
    "i0=0 i1=1",
    "item component"
  );

  expect(
    thrown(() => <FlatList data={[]} numColumns={2} horizontal />),
    "numColumns does not support horizontal.",
    "horizontal columns"
  );
  expect(
    thrown(() => <FlatList data={[]} columnWrapperStyle={{ gap: 1 }} />),
    "columnWrapperStyle not supported for single column lists",
    "style without columns"
  );
  let widen: any;
  const changing = show(() => {
    const [columns, set] = useState(2);
    widen = set;
    return (
      <View>
        <FlatList data={items(2)} numColumns={columns} />
      </View>
    );
  });
  changing();
  let message = "";
  try {
    widen(3);
    changing();
  } catch (error: any) {
    message = error.message;
  }
  expect(
    message.slice(0, 49),
    "Changing numColumns on the fly is not supported. ",
    "changed"
  );
}
