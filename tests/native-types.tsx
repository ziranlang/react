import { useState } from "../index.c";
import {
  Alert,
  Animated,
  AppRegistry,
  Dimensions,
  Pressable,
  renderApplication,
  Switch,
  Text,
  useWindowDimensions
} from "../native.c";
import AsyncStorage from "../async-storage.c";
import Sound from "../sound.c";
import { SafeAreaProvider, useSafeAreaFrame, useSafeAreaInsets } from "../safe-area.c";

let seen = "";

/* Callback parameters need no annotations. */
function Screen() {
  const [name, setName] = useState<string>();
  const [on, setOn] = useState(false);
  seen = `${name ?? "none"}:${on}`;
  return (
    <>
      <Pressable
        style={({ pressed }) => [{ opacity: pressed ? 0.5 : 1 }]}
        onPress={() => setName("pressed")}
      />
      <Switch value={on} onValueChange={(next) => setOn(next)} />
    </>
  );
}

/* Type checked only: insets and alerts need a window. */
function Insets() {
  const { top, bottom } = useSafeAreaInsets();
  const { width } = useSafeAreaFrame();
  const { height, fontScale } = useWindowDimensions();
  const screen: number = Dimensions.get("screen").width;
  const total: number = top + bottom + width + height * fontScale + screen;
  return <Text>{String(total)}</Text>;
}

export function Padded() {
  return (
    <SafeAreaProvider>
      <Insets />
    </SafeAreaProvider>
  );
}

export function ask(remove: () => void) {
  Alert.alert("Remove?", "This cannot be undone.", [
    { text: "Cancel", style: "cancel" },
    { text: "Remove", style: "destructive", onPress: remove }
  ]);
}

export function probe() {
  AppRegistry.registerComponent("Types", () => Screen);
  AppRegistry.runApplication("Types", { rootTag: 71 });
  (renderApplication(71) as any).children[0]();
  if (seen !== "none:false") {
    throw new Error(`Unexpected first render: ${seen}`);
  }
}

/* Animated is an object and a namespace of types. Sound names a class. */
export interface Motion {
  breath: Animated.Value;
  players: Map<string, Sound>;
}

export function breathe(motion: Motion, onError: (id: string) => void) {
  const player = new Sound("bell", "", (error, { duration }) => {
    if (error) onError(String(duration));
    else motion.players.set("bell", player);
  });
  const sized: Animated.AnimatedInterpolation = motion.breath.interpolate({
    inputRange: [0, 1],
    outputRange: [0.5, 1]
  });
  const run: Animated.CompositeAnimation = Animated.sequence([
    Animated.timing(motion.breath, { toValue: 1, useNativeDriver: true }),
    Animated.delay(10)
  ]);
  run.start(({ finished }) => finished && motion.breath.setValue(0));
  AsyncStorage.getItem("key").then((saved) => onError(saved ?? ""));
  AsyncStorage.getAllKeys().then((keys) => keys.map((key) => key.length));
  return sized;
}
