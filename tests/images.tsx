import { useEffect, useState } from "../index.c";
import {
  AppRegistry,
  Image,
  Pressable,
  renderApplication,
  Text,
  View
} from "../native.c";
import yellow from "./yellow.png";

/* tests/ui/react_images.py writes the server's address here. */
const SERVER = "http://127.0.0.1:1";
const DOT =
  "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAIAAAABCAIAAAB7QOjdAAAADUlEQVR4nGNg+M8ARAAHAAH/YKtA0QAAAABJRU5ErkJggg==";

const box = { width: 60, height: 40 };

const Told = ({
  name,
  source,
  ...rest
}: {
  name: string;
  source: any;
  [key: string]: any;
}) => (
  <Image
    style={box}
    source={source}
    onLoadStart={() => console.log(name, "start")}
    onProgress={(event: any) => {
      const { loaded, total } = event.nativeEvent;
      if (loaded === total) {
        console.log(name, "all", total);
      }
    }}
    onLoad={(event: any) => {
      const { uri, width, height } = event.nativeEvent.source;
      console.log(name, "load", uri === (rest.src ?? source.uri), width, height);
    }}
    onLoadEnd={() => console.log(name, "end")}
    onError={(event: any) => console.log(name, "error", event.nativeEvent.error)}
    {...rest}
  />
);

const Changing = ({ first, then }: { first: string; then: string }) => {
  const [uri, change] = useState(first);
  useEffect(() => {
    const later = setTimeout(() => change(then), 300);
    return () => clearTimeout(later);
  }, []);
  return <Image style={box} source={{ uri }} fadeDuration={0} />;
};

const asked = async () => {
  const size = await Image.getSize(SERVER + "/red.png");
  console.log("size", size.width, size.height);
  const secret = await Image.getSizeWithHeaders(SERVER + "/secret.png", {
    "X-Key": "open"
  });
  console.log("secret size", secret.width, secret.height);
  await Image.getSize(SERVER + "/none.png").catch((error: Error) =>
    console.log(error.message)
  );
  console.log("ahead", await Image.prefetch(SERVER + "/ahead.png"));
  const kept = await Image.queryCache([SERVER + "/ahead.png", SERVER + "/none.png"]);
  console.log("kept", kept[SERVER + "/ahead.png"], Object.keys(kept).length);
};

const pages: Record<string, () => any> = {
  shown: () => (
    <View>
      <View style={{ position: "absolute", left: 100, top: 0 }}>
        <Image style={box} source={yellow} tintColor="#00ff00" />
        <Image style={[box, { tintColor: "#0000ff" }]} source={yellow} />
        <Image style={box} source={yellow} tintColor="rgba(0, 0, 255, 0.5)" />
        <Image
          style={[box, { tintColor: "red" }]}
          source={{ uri: DOT }}
          tintColor="#ff00ff"
          fadeDuration={0}
        />
      </View>
      <Told name="web" source={{ uri: SERVER + "/red.png" }} fadeDuration={0} />
      <Told name="moved" source={{ uri: SERVER + "/moved.png" }} fadeDuration={0} />
      <Told
        name="secret"
        source={{ uri: SERVER + "/secret.png", headers: { "X-Key": "open" } }}
        fadeDuration={0}
      />
      <Told name="data" source={{ uri: DOT }} fadeDuration={0} />
      <Told
        name="none"
        source={{ uri: SERVER + "/none.png" }}
        style={[box, { backgroundColor: "#0000ff" }]}
      />
      <Told
        name="text"
        source={{ uri: SERVER + "/words.png" }}
        defaultSource={undefined}
      />
    </View>
  ),
  /* An address in `src` wins over the source. */
  again: () => (
    <Told
      name="again"
      src={SERVER + "/red.png"}
      source={{ uri: SERVER + "/none.png" }}
    />
  ),
  /* The first picture goes when the source changes, whether it was there or not. */
  changed: () => (
    <View>
      <Changing first={SERVER + "/red.png"} then={DOT} />
      <Changing first={SERVER + "/slow.png"} then={SERVER + "/red.png"} />
      <Changing first={SERVER + "/red.png"} then={SERVER + "/slow.png?late"} />
      <Told
        name="fading"
        source={{ uri: SERVER + "/ahead.png?fading" }}
        defaultSource={yellow}
      />
      <Told
        name="waiting"
        source={{ uri: SERVER + "/slow.png?waiting" }}
        defaultSource={yellow}
      />
    </View>
  ),
  slow: () => <Told name="slow" source={{ uri: SERVER + "/slow.png" }} />,
  asked: () => {
    asked();
    return <Text>asked</Text>;
  }
};

const App = () => {
  const names = Object.keys(pages);
  const [at, go] = useState(0);
  return (
    <View>
      <Pressable
        style={{ height: 40, backgroundColor: "#cccccc" }}
        onPress={() => {
          console.log("page", names[(at + 1) % names.length]);
          go((at + 1) % names.length);
        }}
      >
        <Text>{names[at]}</Text>
      </Pressable>
      <View key={names[at]}>{pages[names[at]]()}</View>
    </View>
  );
};

AppRegistry.registerComponent("images", () => App);
AppRegistry.runApplication("images", { rootTag: 1 });

export default () => (
  <window title="Images" w={400} h={400}>
    {renderApplication(1)}
  </window>
);
