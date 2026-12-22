import {
  unstable_DEFAULT_INITIAL_NUM_TO_RENDER as initial,
  unstable_VirtualArray as VirtualArray,
  unstable_VirtualColumnGenerator as generator,
  unstable_getScrollParent as scrollParent
} from "../native.c";

export function probe() {
  const items: any = new (VirtualArray as any)(["a", "b"]);
  if (items.size !== 2 || items.at(1) !== "b") throw new Error("Wrong items");
  for (const index of [-1, 2]) {
    let message = "";
    try {
      items.at(index);
    } catch (error: any) {
      message = error.message;
    }
    if (message !== `Cannot get index ${index} from a collection of size 2`) {
      throw new Error("Wrong range error: " + message);
    }
  }
  if (initial !== 7 || (generator as any).initial.itemCount !== 7) {
    throw new Error("Wrong initial count");
  }
  if ((scrollParent as any)(null) !== null) throw new Error("Unexpected scroll parent");
  return 43;
}

if (probe() === 43) console.log("virtual views pass");
