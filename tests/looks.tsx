import React from "../index.c";
import {
  AppRegistry,
  Image,
  ScrollView,
  Text,
  View,
  renderApplication
} from "../native.c";

/* Shadows, grounds and places of texts that React Native writes as objects. Each stands
 * in a square of its own. tests/ui/react_looks.py looks at the window. */
// Black on the left half, white on the right one.
const halves = {
  uri: "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGQAAABkCAAAAABVicqIAAAAP0lEQVR42u3NMQ0AAAwDoPo3vWno2QQMkNSuFolEIpFIJBKJRCKRSCQSiUQikUgkEolEIpFIJBKJRCKRSPaTB7BldZa/sXD3AAAAAElFTkSuQmCC"
};
const cell = { width: 100, height: 100 };
const box = { left: 30, top: 30, width: 40, height: 40, backgroundColor: "#ffffff" };

function Cell({ children }: any) {
  return <View style={cell}>{children}</View>;
}

function Screen() {
  return (
    <View
      style={{
        width: 400,
        backgroundColor: "#ffffff",
        flexDirection: "row",
        flexWrap: "wrap"
      }}
    >
      <Cell>
        <View
          style={[box, { boxShadow: [{ offsetX: 10, offsetY: 10, color: "red" }] }]}
        />
      </Cell>
      <Cell>
        <View style={[box, { elevation: 12 }]} />
      </Cell>
      <Cell>
        <View style={[box, { elevation: 12, shadowColor: "#0000ff" }]} />
      </Cell>
      <Cell>
        <View
          style={{
            width: 100,
            height: 100,
            experimental_backgroundImage: [
              {
                type: "linear-gradient",
                direction: "to right",
                colorStops: [
                  { color: "#ff0000", positions: ["0%"] },
                  { color: "#0000ff", positions: ["100%"] }
                ]
              }
            ]
          }}
        />
      </Cell>
      <Cell>
        <Text
          style={{
            color: "#000000",
            fontSize: 40,
            textShadowColor: "#00ff00",
            textShadowOffset: { width: 0, height: 45 }
          }}
        >
          HH
        </Text>
      </Cell>
      <Cell>
        <Text
          style={{
            color: "transparent",
            fontSize: 40,
            textShadowColor: "#ff0000",
            textShadowRadius: 12
          }}
        >
          HH
        </Text>
      </Cell>
      <Cell>
        <Text style={{ height: 100, fontSize: 20, textAlignVertical: "bottom" }}>
          HH
        </Text>
      </Cell>
      <Cell>
        <Text style={{ height: 100, fontSize: 20, verticalAlign: "middle" }}>HH</Text>
      </Cell>
      <Cell>
        <View
          style={{
            ...box,
            left: 0,
            top: 0,
            backgroundColor: "#00ff00",
            transformOrigin: [0, "0%", 0],
            transform: [{ scale: 2 }]
          }}
        />
      </Cell>
      <Cell>
        <Image source={halves} style={cell} fadeDuration={0} />
      </Cell>
      <Cell>
        <Image source={halves} style={cell} fadeDuration={0} blurRadius={20} />
      </Cell>
      <Cell>
        <ScrollView
          style={cell}
          fadingEdgeLength={{ start: 20, end: 40 }}
          showsVerticalScrollIndicator={false}
        >
          <View style={{ height: 300, backgroundColor: "#000000" }} />
        </ScrollView>
      </Cell>
      <Cell>
        <Image
          source={halves}
          style={{ ...cell, filter: [{ invert: 1 }] }}
          fadeDuration={0}
        />
      </Cell>
      <Cell>
        <View style={{ ...cell, backgroundColor: "#ff8000" }}>
          <View
            style={{ ...box, backgroundColor: "#808000", mixBlendMode: "multiply" }}
          />
        </View>
      </Cell>
      <Cell>
        <View
          style={{
            ...box,
            backgroundColor: "#ff0000",
            backfaceVisibility: "hidden",
            transform: [{ rotateY: "180deg" }]
          }}
        />
        <View
          style={{
            ...box,
            top: 0,
            backgroundColor: "#0000ff",
            backfaceVisibility: "hidden",
            transform: [{ rotate: "180deg" }]
          }}
        />
      </Cell>
      <Cell>
        <View
          style={[
            box,
            {
              backgroundColor: "#00ff00",
              filter: [{ dropShadow: { offsetX: 10, offsetY: 10, color: "red" } }]
            }
          ]}
        />
      </Cell>
    </View>
  );
}

AppRegistry.registerComponent("Looks", () => Screen);
AppRegistry.runApplication("Looks", { rootTag: 1 });

export default () => (
  <window title="Looks" w={400} h={400}>
    {renderApplication(1)}
  </window>
);
