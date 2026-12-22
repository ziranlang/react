import { StyleSheet, Text, View } from "../native.c";
const styles = StyleSheet.create({ box: { padding: 4 }, title: { fontSize: 20 } });
const padding: number = styles.box.padding;
export default function App() {
  return (
    <View style={styles.box}>
      <Text style={styles.title}>{"Hi " + padding}</Text>
    </View>
  );
}
