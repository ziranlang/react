import { frameLength } from "./variable-list-layout.c";

if (frameLength({ offset: 0, length: 0 }) !== 0) {
  throw new Error("Zero length frame rejected");
}
let reads = 0;
const measured = frameLength({
  get offset() {
    reads++;
    return 10;
  },
  get length() {
    reads++;
    return 25;
  }
});
if (measured !== 25 || reads !== 2) {
  throw new Error(`Repeated layout reads: ${reads}`);
}
for (const frame of [
  null,
  {},
  { offset: -1, length: 10 },
  { offset: 0, length: -1 },
  { offset: 0, length: NaN },
  { offset: Infinity, length: 1 },
  { offset: Number.MAX_VALUE, length: Number.MAX_VALUE },
  { offset: 0, length: "10" }
]) {
  let rejected = false;
  try {
    frameLength(frame);
  } catch (error) {
    rejected = true;
  }
  if (!rejected) {
    throw new Error("Invalid getItemLayout frame accepted");
  }
}
console.log("variable list layout pass");
