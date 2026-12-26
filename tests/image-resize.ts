import { Image } from "../native.c";

export function probe() {
  const source = { __ziranImage: 17, mime: "image/png" };
  const style = { width: 160, height: 160 };
  for (const mode of ["cover", "contain", "stretch"]) {
    const image = Image({ source, resizeMode: mode, style });
    const expected = mode === "stretch" ? "fill" : mode;
    if (!image.props.style.includes(`object-fit:${expected};`)) {
      throw new Error(`Native Image ${mode} fit missing`);
    }
    if (image.props.src !== source || !image.props.style.includes("width:160px;")) {
      throw new Error("Native Image lost its owned source or dimensions");
    }
  }
  if (!Image({ source }).props.style.includes("object-fit:cover;")) {
    throw new Error("Native Image must cover by default");
  }
  const explicit = Image({ source, style: [{ width: 80 }, { objectFit: "contain" }] });
  if (
    !explicit.props.style.includes("object-fit:contain;") ||
    explicit.props.style.includes("object-fit:cover;")
  ) {
    throw new Error("Native Image replaced explicit objectFit");
  }
  const styled = Image({
    source,
    style: [{ resizeMode: "cover" }, { resizeMode: "contain" }]
  });
  if (!styled.props.style.includes("object-fit:contain;")) {
    throw new Error("Native Image did not flatten resizeMode styles");
  }
  if ("objectFit" in style || "resizeMode" in style) {
    throw new Error("Native Image mutated caller style");
  }
  const edges = { position: "absolute", left: 2, right: 5, top: 3, bottom: 1 } as const;
  const fixed = Image({ source, style: [edges, { width: 160, height: 90 }] }).props
    .style;
  if (
    !fixed.includes("width:160px;") ||
    !fixed.includes("height:90px;") ||
    fixed.includes("calc(")
  ) {
    throw new Error("An inset replaced an explicit image dimension");
  }
  const vertical = Image({ source, style: [edges, { width: 80 }] }).props.style;
  if (
    !vertical.includes("width:80px;") ||
    !vertical.includes("height:calc(100% - 3px - 1px);")
  ) {
    throw new Error("An image with explicit width did not stretch vertically");
  }
  const horizontal = Image({ source: { ...source, height: 45 }, style: edges }).props
    .style;
  if (
    !horizontal.includes("height:45px;") ||
    !horizontal.includes("width:calc(100% - 2px - 5px);")
  ) {
    throw new Error("An image with source height did not stretch horizontally");
  }
  const single = Image({ source, style: { position: "absolute", bottom: 4, left: 0 } });
  if (single.props.style.includes("calc(")) {
    throw new Error("A single inset stretched an image");
  }
  const shared = { pointerEvents: "box-none", width: 80 } as const;
  const layer = Image({ source, style: [edges, shared], height: 36 }).props;
  if (
    !layer.className.includes("rn-box-none") ||
    layer.style.includes("pointer-events:") ||
    !layer.style.includes("height:36px;") ||
    shared.pointerEvents !== "box-none" ||
    "objectFit" in shared ||
    "height" in edges
  ) {
    throw new Error("Image did not isolate touch and size changes from shared styles");
  }
  return 43;
}
