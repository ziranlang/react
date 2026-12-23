import { useState } from "../../index.c";
import { StyleSheet, Text, View, Button } from "../../native.c";
export default function App() {
  const [count, setCount] = useState(0);
  return (
    <View style={styles.box}>
      <Text>Pressed {count} times</Text>
      <Button
        title="Press"
        onPress={() => {
          console.log("pressed");
          setCount(count + 1);
        }}
      />
    </View>
  );
}
const styles = StyleSheet.create({
  box: { flex: 1, justifyContent: "center", padding: 20 }
});
