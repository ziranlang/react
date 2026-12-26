import React from "../index.c";
import {
  AppRegistry,
  renderApplication,
  Image,
  Pressable,
  Switch,
  Text,
  TextInput,
  View
} from "../native.c";

function expect(actual: unknown, wanted: unknown, label: string): void {
  if (actual !== wanted) {
    throw new Error(`${label}: expected ${wanted}, received ${actual}`);
  }
}

function visit(node: any): void {
  if (typeof node === "function") {
    visit(node());
  } else if (Array.isArray(node)) {
    node.forEach(visit);
  } else if (node?.children) {
    visit(node.children);
  }
}

// A text field keeps state, so it needs a render around it.
function textField(props: any): any {
  let field: any = null;
  const Holder = () => {
    field = TextInput(props);
    return null;
  };
  AppRegistry.registerComponent("Field", () => Holder);
  AppRegistry.runApplication("Field", { rootTag: 1 });
  visit(renderApplication(1));
  return field;
}

export function probe() {
  const values: boolean[] = [];
  const toggle: any = Switch({
    value: true,
    thumbColor: "white",
    trackColor: { true: "green", false: "gray" },
    onValueChange: (value: boolean) => values.push(value)
  });
  expect(toggle.props.role, "switch", "switch role");
  expect(toggle.props["aria-checked"], true, "switch state");
  toggle.props.onClick({});
  toggle.props.onClick({});
  // The owner keeps the value, so an ignored change asks for the same one again.
  expect(values.join(), "false,false", "controlled switch");

  let presses = 0;
  const press: any = Pressable({ onPress: () => presses++, children: "Go" });
  press.props.onClick({});
  expect(press.props.onKeyDown({ key: " " }), true, "space");
  expect(press.props.onKeyDown({ key: "Enter" }), true, "enter");
  expect(presses, 3, "presses");
  const disabled: any = Pressable({ disabled: true, onPress: () => presses++ });
  expect(disabled.props.tabIndex, undefined, "disabled focus");
  expect(disabled.props["aria-disabled"], true, "disabled state");

  const heading: any = Text({ accessibilityRole: "header", numberOfLines: 1 });
  expect(heading.props.role, "heading", "header role");
  expect(heading.props.style.includes("text-overflow:ellipsis"), true, "one line");
  const card = View({ id: "card", role: "button", onTouchStart: () => {} });
  expect(card.props.role, "button", "short role beside listeners");
  expect(typeof card.props.onTouch, "function", "listener after role");
  const labeled = View({ onFocus: () => {}, "aria-label": "Open" });
  expect(typeof labeled.props.onFocusCapture, "function", "listener before label");
  expect(labeled.props["aria-label"], "Open", "label after listener");
  const tile = View({
    accessibilityState: { selected: false, disabled: true },
    accessibilityLabel: "Open photo"
  });
  expect(tile.props["aria-label"], "Open photo", "tile label");
  expect(tile.props["aria-selected"], false, "unselected tile");
  expect(tile.props["aria-disabled"], true, "disabled tile");
  const mixed = View({ accessibilityHint: "Describe", "aria-selected": true });
  expect(mixed.props["aria-selected"], true, "standalone selection alias");
  expect(mixed.props["aria-description"], "Describe", "hint alongside state alias");
  const details = View({
    "aria-labelledby": "title",
    "aria-live": "polite",
    "aria-modal": false,
    "aria-hidden": true,
    accessibilityActions: [{ name: "open" }]
  });
  expect(details.props["aria-labelledby"], "title", "label reference");
  expect(details.props["aria-live"], "polite", "live region");
  expect(details.props["aria-modal"], false, "explicit nonmodal");
  expect(details.props["aria-hidden"], true, "hidden");
  expect(details.props.accessibilityActions.items[0].name, "open", "named action");
  const state: any = View({
    accessibilityLabel: "Photo",
    "aria-label": "Open photo",
    accessibilityRole: "adjustable",
    accessibilityState: {
      disabled: false,
      selected: true,
      checked: false,
      expanded: true,
      busy: true
    },
    accessibilityValue: { min: 0, max: 100, now: 82, text: "Loading" },
    "aria-checked": true,
    "aria-busy": false,
    "aria-valuenow": 0
  });
  expect(state.props["aria-label"], "Open photo", "label alias");
  expect(state.props.role, "slider", "adjustable role");
  expect(state.props["aria-disabled"], false, "enabled state");
  expect(state.props["aria-selected"], true, "selected state");
  expect(state.props["aria-checked"], true, "aria alias");
  expect(state.props["aria-expanded"], true, "expanded state");
  expect(state.props["aria-busy"], false, "false alias");
  expect(state.props["aria-valuemin"], 0, "minimum");
  expect(state.props["aria-valuemax"], 100, "maximum");
  expect(state.props["aria-valuenow"], 0, "zero alias");
  expect(state.props["aria-valuetext"], "Loading", "value text");
  const aliases: any = View({
    accessibilityLabel: "Photo",
    "aria-label": null,
    "aria-selected": false,
    "aria-valuenow": 13
  });
  expect(aliases.props["aria-label"], "Photo", "null alias");
  expect(aliases.props["aria-selected"], false, "alias without state");
  expect(aliases.props["aria-valuenow"], 13, "alias without value");
  expect(aliases.props.role, undefined, "omitted role");
  const box: any = View({ style: [{ lineHeight: 20 }, { paddingHorizontal: 4 }] });
  // React Native keeps the line height with the text and the padding with the layout,
  // so neither order of the two changes the view.
  expect(
    box.props.style.split(";").sort().join(";"),
    ";line-height:20px;padding-left:4px;padding-right:4px",
    "lengths"
  );
  expect(box.props.className, "rn-view", "view defaults");
  // An app stylesheet that names the element decides its look.
  const named: any = View({ className: "card" });
  expect(named.props.className, "card", "own class");
  const tab: any = Pressable({ className: "tab", onPress: () => presses++ });
  expect(tab.tag, "button", "named pressable");
  expect(Image.resolveAssetSource({ uri: "a.png" })?.uri, "a.png", "asset address");
  for (const multiline of [false, true]) {
    const field = textField({
      multiline,
      placeholder: "Search",
      placeholderTextColor: "#778899",
      style: { color: "#222222" },
      className: "search"
    });
    expect(field.tag, multiline ? "textarea" : "input", "text field kind");
    expect(field.props.className, "search rn-input", "placeholder class");
    expect(
      field.props.style.includes("--rn-placeholder-color:rgba(119, 136, 153, 1)"),
      true,
      "placeholder color"
    );
    expect(field.props.style.includes("color:#222222;"), true, "typed text color");
  }
  // The native bridge can also receive an already processed numeric color.
  const numeric = textField({ placeholderTextColor: 0x112233ff });
  expect(
    numeric.props.style.includes("--rn-placeholder-color:rgba(17, 34, 51, 1)"),
    true,
    "numeric placeholder color"
  );
  return 43;
}
