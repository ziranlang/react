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
  return 43;
}
