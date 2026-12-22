import { probe as controls } from "./controls";
import { probe as registry } from "./registry";
import { probe as components } from "./components";
import { probe as back } from "./back-handler";
import { probe as animated } from "./animated-view";
import { probe as nativeDriver } from "./native-driver";
import { probe as styleOrder } from "./style-order";
import { probe as safeArea } from "./safe-area";
import { probe as nativeTypes } from "./native-types";
import "./virtual-views";
import "./variable-lists";
import "./list-lifecycle";
import "./list-empty";

controls();
registry();
components();
back();
animated();
nativeDriver();
styleOrder();
safeArea();
nativeTypes();
console.log(
  "Public native controls, roots, lists, motion and safe-area regressions pass"
);
