import { env, exit } from "../../process/process";
import React, { useEffect, useState } from "../index.c";
import {
  AppRegistry,
  Image,
  LayoutAnimation,
  View,
  renderApplication
} from "../native.c";

/* A picture can be there before the drawing that asks for it is done, and while its view
 * is drawn again or a layout animation shows copies of it. Its events name the view all the same. */
const dot =
  "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mNk+M9QDwADhgGAWjR9awAAAABJRU5ErkJggg==";
const seen: string[] = [];

function Slow() {
  const until = Date.now() + 400;
  while (Date.now() < until) {}
  return null;
}

const note = (name: string) => (event: any) =>
  seen.push(`${name} ${event.target?.id} ${event.currentTarget?.nodeName}`);

function Late() {
  const [turn, setTurn] = useState(0);
  return (
    <View>
      <Image
        nativeID="late"
        source={{ uri: `${dot}#late` }}
        style={{ width: 10, height: 10, margin: turn }}
        onLoadStart={() => setTurn(1)}
        onLoad={note("late")}
      />
      <Slow />
    </View>
  );
}

function Then() {
  const [there, setThere] = useState(false);
  useEffect(() => {
    setTimeout(() => {
      LayoutAnimation.configureNext({ duration: 1500, update: { type: "linear" } });
      setThere(true);
    }, 500);
  }, []);
  return (
    <Image
      nativeID="then"
      source={{ uri: there ? env("PICTURE") : `${dot}#then` }}
      style={{ width: 10, height: 10 }}
      onError={note("then")}
    />
  );
}

const App = () => (
  <View>
    <Image
      nativeID="early"
      source={{ uri: dot }}
      style={{ width: 10, height: 10 }}
      onLoadStart={note("start")}
      onLoad={note("load")}
      onLoadEnd={note("end")}
    />
    <Late />
    <Then />
  </View>
);
AppRegistry.registerComponent("early", () => App);
AppRegistry.runApplication("early", { rootTag: 1 });

const wanted = [
  "end early RN:Image",
  "late late RN:Image",
  "load early RN:Image",
  "start early RN:Image",
  "then then RN:Image"
];
setTimeout(() => {
  if (seen.sort().join() !== wanted.join()) {
    console.log(`FAIL ${JSON.stringify(seen)}`);
    exit(1);
  }
  console.log("PASS events of pictures name their views");
  exit(0);
}, 3000);

export default () => (
  <window title="Early" w={100} h={100}>
    {renderApplication(1)}
  </window>
);
