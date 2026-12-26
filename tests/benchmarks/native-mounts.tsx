// Keyed tile turnover without image decoding or presentation.
import { component, useState } from "../../index.c";
import { AppRegistry, Image, renderApplication, View } from "../../native.c";

let advance = (_: number) => {};
let mounts = 0;
let pictures = false;
let images = 0;
const source = { __ziranImage: 17, mime: "image/png" };
const style = { width: 138, height: 82, borderRadius: 2 };
const Tile = component((props: any) => {
  const [id] = useState(() => {
    mounts++;
    return props.id;
  });
  if (id !== props.id) {
    throw new Error("tile identity changed");
  }
  if (pictures) {
    return <Image source={source} style={style} accessibilityLabel={String(id)} />;
  }
  return <View accessibilityLabel={String(id)} />;
});
const slots = Array.from({ length: 32 }, (_, i) => i);

function Screen() {
  const [first, setFirst] = useState(0);
  advance = setFirst;
  return (
    <View>
      {slots.map((i) => (
        <Tile key={first + i} id={first + i} />
      ))}
    </View>
  );
}

function visit(node: any) {
  if (typeof node === "function") {
    visit(node());
  } else if (Array.isArray(node)) {
    node.forEach(visit);
  } else if (node?.children) {
    if (node.tag === "img") {
      images++;
    }
    visit(node.children);
  }
}

function render() {
  const before = images;
  visit(renderApplication(1));
  if (pictures && images - before !== 32) {
    throw new Error(`image count ${images - before}`);
  }
}

export function probe(withImages = false) {
  pictures = withImages;
  AppRegistry.registerComponent("Tiles", () => Screen);
  AppRegistry.runApplication("Tiles", { rootTag: 1 });
  render();
  for (let pass = 0; pass < 9; pass++) {
    const start = performance.now();
    for (let i = 1; i <= 40; i++) {
      advance((pass * 40 + i) * 8);
      render();
    }
    const elapsed = performance.now() - start;
    if (mounts !== 32 + (pass + 1) * 320) {
      throw new Error(`mount count ${mounts}`);
    }
    console.log(Math.round(elapsed * 100) / 100);
  }
  AppRegistry.unmountApplicationComponentAtRootTag(1);
}
