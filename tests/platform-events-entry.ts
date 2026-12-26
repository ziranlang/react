// Keep the caller in a separate module to exercise cross-module global reads.
import { probe } from "./platform-events";

await probe();
console.log("Platform events passed");
