import { AccessibilityInfo, AppState, DeviceEventEmitter, Linking } from "../native.c";

function same(actual: any, expected: any, name: string): void {
  const text = JSON.stringify(actual);
  if (text !== JSON.stringify(expected)) {
    throw new Error(name + ": " + text);
  }
}

export async function probe(): Promise<void> {
  const log: any[] = [];
  const listen = (type: any): any =>
    AppState.addEventListener(type, (value: any) => {
      log.push(type + " " + (value ?? "none"));
    });
  const all = ["change", "memoryWarning", "blur", "focus"].map(listen);
  const bare = AppState.addEventListener("memoryWarning", () => {
    log.push("bare");
  });
  DeviceEventEmitter.emit("appStateDidChange", { app_state: "background" });
  DeviceEventEmitter.emit("memoryWarning");
  DeviceEventEmitter.emit("appStateFocusChange", false);
  DeviceEventEmitter.emit("appStateFocusChange", true);
  all.forEach((item: any) => item.remove());
  bare.remove();
  bare.remove();
  DeviceEventEmitter.emit("memoryWarning");
  DeviceEventEmitter.emit("appStateDidChange", { app_state: "active" });
  same(
    log,
    ["change background", "memoryWarning none", "bare", "blur none", "focus none"],
    "AppState events"
  );

  let message = "";
  try {
    AppState.addEventListener("nothing" as any, () => {});
  } catch (error: any) {
    message = error.message;
  }
  same(message, "Trying to subscribe to unknown event: nothing", "unknown event");

  const motion: any[] = [];
  const first = AccessibilityInfo.addEventListener("reduceMotionChanged", (on: any) => {
    motion.push(on);
  });
  const second = AccessibilityInfo.addEventListener(
    "reduceMotionChanged",
    (on: any) => {
      motion.push(!on);
    }
  );
  AccessibilityInfo.addEventListener("boldTextChanged", () => {}).remove();
  DeviceEventEmitter.emit("reduceMotionDidChange", true);
  first.remove();
  DeviceEventEmitter.emit("reduceMotionDidChange", true);
  second.remove();
  DeviceEventEmitter.emit("reduceMotionDidChange", true);
  same(motion, [true, false, false], "accessibility events");

  same(await Linking.getInitialURL(), null, "initial link");
  same(
    await AccessibilityInfo.isAccessibilityServiceEnabled(),
    false,
    "accessibility service"
  );
}
