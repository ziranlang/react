import { probe, frameLength } from "./variable-list-layout.c";

if (probe() !== 43) {
  throw new Error("Variable list layout failed");
}
if (frameLength({ offset: 0, length: 0 }) !== 0) {
  throw new Error("Zero length frame rejected");
}
for (const frame of [
  null,
  {},
  { offset: -1, length: 10 },
  { offset: 0, length: -1 },
  { offset: 0, length: NaN },
  { offset: Infinity, length: 1 },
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
