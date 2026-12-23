import { useEffect } from "../index.c";
import { AppRegistry, FlatList, renderApplication, Text, View } from "../native.c";

/* 100,000 rows of 150 and 2,000 columns of 60: one spacer stands for all that aren't built. */
const data = Array.from({ length: 100000 }, (_, index) => index);
const mounted = { rows: new Set<number>(), columns: new Set<number>() };
const at = { rows: "", columns: "" };
let rows: any = null;
let columns: any = null;

function Cell(props: { index: number; list: Set<number> }) {
  useEffect(() => {
    props.list.add(props.index);
    return () => {
      props.list.delete(props.index);
    };
  }, []);
  return <Text>{props.index}</Text>;
}

function Lists() {
  return (
    <View>
      <FlatList
        ref={(handle: any) => (rows = handle)}
        style={{ height: 300 }}
        data={data}
        windowSize={3}
        getItemLayout={(_: any, index: number) => ({
          length: 150,
          offset: 150 * index,
          index
        })}
        onScroll={({ nativeEvent: e }: any) => {
          at.rows = `${e.contentOffset.y} of ${e.contentSize.height}`;
        }}
        renderItem={({ index }: any) => (
          <View style={{ height: 150 }}>
            <Cell index={index} list={mounted.rows} />
          </View>
        )}
      />
      <FlatList
        ref={(handle: any) => (columns = handle)}
        horizontal={true}
        style={{ height: 40, width: 300 }}
        data={data.slice(0, 2000)}
        windowSize={3}
        getItemLayout={(_: any, index: number) => ({
          length: 60,
          offset: 60 * index,
          index
        })}
        onScroll={({ nativeEvent: e }: any) => {
          at.columns = `${e.contentOffset.x} of ${e.contentSize.width}`;
        }}
        renderItem={({ index }: any) => (
          <View style={{ width: 60 }}>
            <Cell index={index} list={mounted.columns} />
          </View>
        )}
      />
    </View>
  );
}

const steps = [1000, 32700, 32800, 7500000, 99999999, 7500000, 0];
function step(index: number) {
  if (index === steps.length) {
    console.log("done");
    return;
  }
  const offset = steps[index];
  rows.scrollToOffset({ offset, animated: false });
  columns.scrollToOffset({ offset, animated: false });
  setTimeout(() => {
    const row = parseInt(at.rows) / 150,
      column = parseInt(at.columns) / 60;
    const shown =
      mounted.rows.has(Math.floor(row)) &&
      mounted.rows.has(Math.floor(row) + 1) &&
      mounted.columns.has(Math.floor(column)) &&
      mounted.columns.has(Math.floor(column) + 4);
    console.log(`${offset}: ${at.rows} | ${at.columns} ${shown ? "shown" : "missing"}`);
    step(index + 1);
  }, 700);
}
setTimeout(() => step(0), 500);

AppRegistry.registerComponent("TallList", () => Lists);
AppRegistry.runApplication("TallList", { rootTag: 1 });

export default (
  <window title="Tall list" w={300} h={400}>
    {renderApplication(1)}
  </window>
);
