import React, { useEffect, useRef, useState } from "../index.c";
import {
  AppRegistry,
  Text,
  TextInput,
  View,
  renderApplication,
  type HostInstance
} from "../native.c";

function Screen() {
  const first = useRef<HostInstance>(null);
  const second = useRef<HostInstance>(null);
  const [, setSeen] = useState("");
  const report = (name: string) => ({
    onFocus: (event: any) => {
      console.log(`${name} focus ${event.nativeEvent.text}`);
      setSeen(name);
    },
    onBlur: (event: any) => console.log(`${name} blur ${event.nativeEvent.text}`),
    onEndEditing: (event: any) => console.log(`${name} end ${event.nativeEvent.text}`)
  });
  useEffect(() => {
    const steps = [
      () => first.current!.focus(),
      () => first.current!.focus(),
      () => second.current!.focus(),
      () => second.current!.blur(),
      () => console.log("ready")
    ];
    // One after the other: timers that wait for a late first picture come all at once.
    const next = (index: number) =>
      setTimeout(() => {
        steps[index]();
        if (index + 1 < steps.length) {
          next(index + 1);
        }
      }, 200);
    next(0);
  }, []);
  return (
    <View style={{ width: 300 }}>
      <TextInput
        ref={first}
        defaultValue="one"
        style={{ height: 40 }}
        onSubmitEditing={(event) => {
          console.log(`one submit ${event.nativeEvent.text}`);
          second.current!.focus();
        }}
        {...report("one")}
      />
      <TextInput
        ref={second}
        defaultValue="two"
        style={{ height: 40 }}
        onSubmitEditing={() => console.log("two submit")}
        {...report("two")}
      />
      <TextInput
        defaultValue="three"
        submitBehavior="submit"
        maxLength={7}
        style={{ height: 40 }}
        onSubmitEditing={() => console.log("three submit")}
        {...report("three")}
      />
      <Text style={{ height: 40 }}>outside</Text>
      <View
        pointerEvents="box-none"
        style={{ position: "absolute", top: 0, left: 0, width: 300, height: 160 }}
      />
    </View>
  );
}

AppRegistry.registerComponent("Focus", () => Screen);
AppRegistry.runApplication("Focus", { rootTag: 1 });

export default () => (
  <window title="Focus" w={320} h={240}>
    {renderApplication(1)}
  </window>
);
