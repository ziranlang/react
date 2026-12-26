// Run with ./ziran run modules/react/tests/benchmarks/native-images.ts in the SDK.
// Measure Image construction without layout, decoding or display work.
import { Image } from "../../native.c";

const source = { __ziranImage: 17, mime: "image/png" };
const origin = { position: "absolute", left: 0, top: 0 } as const;
const plain = { width: 138, height: 82, borderRadius: 2 };
const fixed = { ...origin, ...plain };
const stretch = { ...origin, left: 2, right: 5, top: 3, bottom: 1, borderRadius: 2 };

function sample(style: typeof fixed | typeof stretch | typeof plain) {
  let sum = 0;
  const start = performance.now();
  for (let i = 0; i < 900; i++) {
    const image = Image({
      source,
      style,
      accessibilityLabel: "Sunset",
      resizeMode: "cover",
      fadeDuration: 0
    });
    sum += image.props.style.length;
  }
  const elapsed = performance.now() - start;
  const length = style === fixed ? 90 : style === stretch ? 150 : 59;
  if (sum !== 900 * length) {
    throw new Error(`Unexpected total image style length ${sum}`);
  }
  return Math.round(elapsed * 100) / 100;
}

console.log("900 images (ms) in fixed, stretched and plain styles");
for (let i = 0; i < 13; i++) {
  console.log(sample(fixed), sample(stretch), sample(plain));
}
