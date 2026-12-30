import { print } from "ziran";
import { AppState } from "../native.c";

print("initial " + AppState.currentState);
AppState.addEventListener("change", (state) => {
  print("change " + state + " " + AppState.currentState);
});
export default (
  <window title="React visibility" w={200} h={100}>
    <main>Visibility</main>
  </window>
);
