import { Appearance } from "../native.c";

export function probe(expected: string | null) {
  const actual = Appearance.getColorScheme();
  if (actual !== expected) {
    throw new Error(`Expected system color scheme ${expected}, received ${actual}`);
  }
  return 43;
}
