// Run with ./ziran run modules/react/tests/benchmarks/native-styles.ts in the SDK.
// Time creation of styled elements, excluding image decoding, layout and painting.
import { Pressable, View } from "../../native.c";

function tiles(count: number) {
  let sum = 0;
  for (let i = 0; i < count; i++) {
    const width = 120 + (i % 4);
    const child = View({
      style: {
        position: "absolute",
        top: 0,
        left: 0,
        width,
        height: 92,
        borderRadius: 2
      }
    });
    const tile = Pressable({
      style: { width, height: 92, borderRadius: 2, backgroundColor: "#8090a0" },
      accessibilityLabel: "Photo",
      children: child
    });
    sum += child.props.style.length + tile.props.style.length;
  }
  return sum;
}

// Each width has three digits. The child has 73 CSS characters and its parent 67.
const expected = 1200 * (73 + 67);
tiles(4);
for (let i = 0; i < 9; i++) {
  const start = Date.now();
  const sum = tiles(1200);
  const elapsed = Date.now() - start;
  if (!sum || sum !== expected) {
    throw new Error("Inconsistent tile styles");
  }
  console.log("1200 tiles", elapsed, "ms", sum);
}
