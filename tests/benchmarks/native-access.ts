// Run with ./ziran run modules/react/tests/benchmarks/native-access.ts in the SDK.
// Time construction of native views without layout, image decoding or drawing.
import { View } from "../../native.c";

const samples = [
  {},
  { accessibilityLabel: "Sunset" },
  { accessibilityLabel: "Sunset", accessibilityState: { selected: true } },
  {
    accessibilityLabel: "Progress",
    accessibilityRole: "adjustable",
    accessibilityValue: { min: 0, max: 100, now: 82 },
    "aria-valuenow": 60
  }
];

function run(kind: number, count: number) {
  const input = samples[kind];
  let sum = 0;
  const start = performance.now();
  for (let i = 0; i < count; i++) {
    const { props } = View(input);
    sum +=
      (props["aria-label"]?.length ?? 0) +
      (props["aria-selected"] ? 1 : 0) +
      (props["aria-valuenow"] ?? 0);
  }
  const elapsed = performance.now() - start;
  if (sum !== [0, 6, 7, 68][kind] * count) {
    throw new Error(`Unexpected accessibility result ${sum} in case ${kind}`);
  }
  return Math.round(elapsed * 100) / 100;
}

for (let k = 0; k < samples.length; k++) {
  run(k, 10);
}
console.log("1300 views (ms): plain, label, selection, progress");
for (let i = 0; i < 9; i++) {
  console.log(run(0, 1300), run(1, 1300), run(2, 1300), run(3, 1300));
}
