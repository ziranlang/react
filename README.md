# React-style components for ZX

React, React DOM, the DOM client and React Native use C99 entries compiled to
portable ZX. They share the renderer and hook state in `react.c`. Public names
come from `zxv_export`. The C entries publish their declaration shapes with
`zxv_declared_public`.
Run `npm run bindings -- modules/react` in the SDK to
regenerate the editor interfaces after changing a signature.

`useState`, `useMemo`, `useCallback` and `useRef` retain their type variable in
the portable image. State preserves the ordered value/setter tuple, including
the initializer and updater callback types. Ordered ref overloads retain a
nonnull `current` for a nonnull initializer and preserve null or undefined when
either is admitted by the initializer, including with an explicit type argument.
These declarations reuse the
existing hook implementations in `react.c`; they add no provider or runtime.
The contracts follow React's [state](https://react.dev/reference/react/useState)
and [memo](https://react.dev/reference/react/useMemo) documentation and the
installed React declaration overloads. No upstream
code is copied; the existing BSD-3-Clause implementation remains in use.

## React Native views

The compiled C99 entry exposes all 84 runtime exports in the React Native
0.88.1 inventory. `npm run coverage:react-native` checks these names in the
compiled module. It does not measure prop, method or native behavior coverage.

The Android host uses the current Activity for `Alert`, `PermissionsAndroid`,
`Linking`, `Share`, `Keyboard`, `AppState`, `ToastAndroid` and resource colors.
`Appearance`, `useColorScheme`, `AccessibilityInfo`, `I18nManager`, `Clipboard`
and `Vibration` use Android system services. Declare permissions in the app
manifest, including `android.permission.VIBRATE` for vibration. Embedded guests
need the corresponding operations enabled on their service broker. These
Android calls are unavailable in the Linux and browser hosts.

Views, text and controls start from the defaults of React Native 0.88.1 on
Android, listed in `native.css`. `className` is a ZX extension for elements that
the app's own stylesheet draws; such an element gets none of these defaults.

`Animated.View`, `Text`, `ScrollView` and `Image` observe animated style
values. A mounted view advances its values on the display clock and redraws only
itself. Timing, spring and decay animations run in C99.
Compose them with `sequence`, `parallel`, `stagger` and `loop`. The Android
registry also exposes animated nodes, value listeners and view connections.
Numeric interpolation, offsets, XY channels, colors, listeners and cancellation
are supported. There is no separate Android animation thread. Android responders receive
`touches` and `changedTouches` from the captured gesture. `PanResponder`
tracks the active contact count. `usePressability` supports press, release, long press
and cancellation. Export counts alone do not establish behavioral parity.

`Modal` uses the ZX dialog stack. On Android, Back first dismisses a dialog
through `onRequestClose`, then goes to `BackHandler` listeners in reverse
registration order when no dialog is open. `StatusBar` tracks mounted entries.
`TouchableNativeFeedback` uses an Android ripple overlay. A vertical
`ScrollView` with a `RefreshControl` accepts a downward pull beginning at the
top. The caller owns `refreshing`. Debuggable Android apps can register
`DevSettings.addMenuItem` callbacks and call `DevMenu.show()` or reload.

`DrawerLayoutAndroid` supports edge dragging, lock modes, `openDrawer` and
`closeDrawer` on a ref, backdrop dismissal and Android Back. `LayoutAnimation`
interpolates explicit numeric styles on the next committing root. Creation and
removal can animate opacity or scale. ZX drives these transitions on frames.
Changes that only affect the computed geometry of flex children are outside
this implementation.

Android `Networking` uses HTTP and HTTPS connections. Declare
`android.permission.INTERNET` in the app manifest. The adapter handles text
and base64 bodies and responses, incremental delivery, cookies, cancellation,
blobs and multipart uploads. `BlobModule` and `FileReaderModule` share the ZX
byte store with networking and WebSockets. Release blobs when finished.
`Image`, `getSize`, `getSizeWithHeaders`, `prefetch` and `queryCache` share one
loader on Linux, Windows and Android. It keeps encoded pictures in memory and
those from the network on disk as well. In the browser `Image` still shows only
pictures of the app. `Dimensions` publishes
changes while listeners are subscribed.
Debuggable Android builds display
explicit `LogBox` submissions in a banner with filtering and repeat counts.
Automatic interception of console calls and runtime exceptions is unavailable.

`Settings`, `ActionSheetIOS`, `PushNotificationIOS` and `InputAccessoryView`
use the embedding host's `SettingsManager`, `ActionSheetManager`,
`PushNotificationManager` and `RCTInputAccessoryView` registrations. The
portable entry handles data conversion and events. The SDK does not ship a
native iOS host. `DynamicColorIOS` requires an iOS platform.

Refs on registered host components receive a numeric tag for `findNodeHandle`
and `UIManager`. Measurement uses logical ZX bounds. The component registry
and code-generated commands resolve registered host views and their methods.
They do not load arbitrary third-party native view managers.

Map `"react-native" = "ziran/react/native"` in `[imports]` alongside `react`.
The C99 entry renders View, Text, Pressable, Button, TextInput, Switch, Image,
ImageBackground, ScrollView, FlatList and VirtualizedList through the ZX view host. StyleSheet supports density-aware `hairlineWidth`, object
styles, nested arrays, composition and flattening. Platform, Dimensions and
PixelRatio read the host's display information. An embedding app can supply
module objects on NativeModules and look them up with TurboModuleRegistry.
The registry only exposes modules registered in the running app.

Use `AppRegistry.registerComponent("Example", () => App)` to register a
component. A program that does only that, as React Native's own `index.js`, needs
no more: Ziran opens the window and runs the app. With several apps registered,
the program names the one to start with `AppRegistry.runApplication` and a
numeric `rootTag`. A program that exports something opens no window by itself;
`export {}` is enough. An app that wants its own `<window>` puts
`renderApplication(rootTag)` into it. `unmountApplicationComponentAtRootTag` releases that
root and runs effect cleanups. `setSurfaceProps` preserves the mounted tree
when the tag and root component match. `getRunnable` and `getSections` return
callable entries. `getRegistry` returns a snapshot.

An embedding host can start and cancel registered headless tasks in a running
ZX runtime. Successful completion calls `HeadlessJsTaskSupport.notifyTaskFinished`
when that module is registered. Android service startup and task retries require
additional host support.

`DeviceEventEmitter` and `NativeAppEventEmitter` share one in-process listener
registry. Subscription removal during dispatch takes effect on the next emit.
Native event producers still need host bindings. `Easing` exposes scalar time
curves, configurable Bézier curves and composition functions.

`SectionList` and `VirtualizedSectionList` share the row window. Their flat
indices include a header and footer for each section. Item renderers receive
the section and a section-local index. `TouchableOpacity` and
`TouchableHighlight` respond to press, release and cancellation.
`TouchableWithoutFeedback` attaches handlers to its single child.
`AppRegistry` supplies `RootTagContext` separately for each mounted tree.
`DeviceInfo.getConstants()` exposes window and screen dimensions.
`ReactNativeVersion` reports the targeted API version. `AssetRegistry`
assigns one-based IDs to image assets. Use `EventEmitter` for an isolated bus
and `NativeEventEmitter` for device events with native subscription callbacks.

The supported props are listed in `native.d.ts`. VirtualizedList uses `getItem`
and `getItemCount` to read opaque data. Both list components virtualize fixed
item layouts. Pass `getItemLayout` returning one uniform row `length`. Each list
renders the rows around the live scroll offset, one viewport of rows beyond
each edge, with top and bottom spacer views keeping the full scroll size.
Rows keep stable keys through `keyExtractor`, `key` or `id`, `onScroll`
receives `contentOffset`, `contentSize` and `layoutMeasurement`, and the
window follows `initialNumToRender` (default 10) and data updates. Lists
without `getItemLayout` still render every item. Vertical refs support immediate
`scrollToOffset` and `scrollToIndex`. Index scrolling and viewability reporting
require uniform `getItemLayout` rows. Use `onEndReached` with a threshold in
viewport lengths. Animated and horizontal ref scrolling are unavailable.

## Android package imports

These package names map directly to C99 entries compiled to ZX. Add the
mappings you use to the application's `ziran.toml` alongside the `ziran/react`
dependency. The Android host supplies the OS services. No embedded browser,
JavaScript runtime or iOS host is required.

```toml
[imports]
react = "ziran/react"
"react-native" = "ziran/react/native"
"@react-native-async-storage/async-storage" = "ziran/react/async-storage"
"@react-native-community/netinfo" = "ziran/react/netinfo"
"react-native-safe-area-context" = "ziran/react/safe-area"
"react-native-sound" = "ziran/react/sound"
"react-native-webview" = "ziran/react/webview"
"react-native-svg" = "ziran/react/svg"
"react-native-screens" = "ziran/react/screens"
"react-native-reanimated" = "ziran/react/reanimated"
"react-native-gesture-handler" = "ziran/react/gesture-handler"
"@react-navigation/native" = "ziran/react/navigation"
"@react-navigation/native-stack" = "ziran/react/navigation"
```

- Navigation supports a single stack, route params, refs and Android Back.
  Screens exposes activity and visibility callbacks. Safe Area Context reads
  window insets and the available frame.
- Gesture Handler supports pan, tap and long press. Reanimated supports shared
  values, animated styles, timing, spring and cancellation on the ZX scheduler.
- `WebView` renders inline HTML and HTTP(S) GET responses as scrollable ZX
  content with basic text, table and inline style support. It supports load
  callbacks, reload and cancellation. Scripts, browser navigation, embedded
  frames, remote assets and a browser messaging bridge are unavailable.
- SVG maps the shapes and paint elements in `svg.d.ts` to ZX graphics.
- Sound plays imported Opus and WAV files through the shared audio mixer. Take
  the address of an import from `Image.resolveAssetSource`. Pan, speed and pitch
  changes throw, because the mixer has none, and so far it loads no other files.
- AsyncStorage uses private Android preferences. NetInfo reads the active
  connection on Android with `android.permission.ACCESS_NETWORK_STATE`.
  Linux checks active, addressed interfaces and browsers use `navigator.onLine`.
  An active link alone leaves `isInternetReachable` unknown.
- On Linux, safe-area measurements use the client viewport inside the window
  decorations. Browsers read the CSS safe-area insets. Linux and Android share
  the same script-free parser for inline HTML. Native DOM roots use the ZX
  runner's document.

The generated `.d.ts` files describe the implemented subset. Registry lookup
alone does not guarantee method or behavioral parity. Nested navigators,
worklets, arbitrary native view managers and a JavaScript debugger are outside
this implementation.

## DOM roots

Use these exact project import mappings for applications written against React.

```toml
[imports]
react = "ziran/react"
"react-native" = "ziran/react/native"
"react-dom/client" = "ziran/react/client"
"react-dom" = "ziran/react/dom"
"react-dom/server" = "ziran/react/server"
"react-dom/static" = "ziran/react/static"
"react-dom/test-utils" = "ziran/react/test-utils"
"react/jsx-runtime" = "ziran/react/jsx-runtime"
"react/jsx-dev-runtime" = "ziran/react/jsx-dev-runtime"
"react/compiler-runtime" = "ziran/react/compiler-runtime"
```

```tsx
import { useState } from "react";
import { createRoot } from "react-dom/client";
import { createPortal } from "react-dom";

function App() {
  const [count, setCount] = useState(0);
  return <button onClick={() => setCount((n) => n + 1)}>{count}</button>;
}

const root = createRoot(document.getElementById("root")!);
root.render(<App />);
```

Use `hydrateRoot(container, children)` to attach handlers and refs to matching
server elements and text nodes. The first commit reconciles child positions.
Streaming server boundaries are outside this implementation. The browser
provider supplies the document and native form operations. Resource hints and
script or style initialization share the document head. A component inside a
form can read `useFormStatus()` while a function action is pending. Successful
actions reset the form. `requestFormReset` also resets it explicitly.

The document must contain the target element. `root.render` updates it, and
`root.unmount()` removes managed nodes and listeners, clears refs and runs
cleanups. Call `createPortal(children, target, key?)` during render to place
children in another element or a shadow root. Events bubble through the
component tree. Place a `<style>` inside a shadow portal to scope its rules.

Ordinary JSX retains component identity by parent, type and key or position.
The DOM client attaches refs before layout effects, runs passive effects after
layout and batches subsequent state updates in a microtask. Pending lazy loads
retry on settlement. Form, keyboard, pointer and drag handlers receive event
objects with native targets, `currentTarget`, `preventDefault` and
`stopPropagation`. The main entry exports `ReactNode`, `CSSProperties`,
`FormEvent` and `KeyboardEvent` for typed consumers.

### Server rendering

`renderToString` and `renderToStaticMarkup` write the HTML of React DOM 19.3.1.
The streaming calls send the page with its Suspense fallbacks first and each
finished part after it. `prerender` can stop at an abort signal and return a JSON
state that `resume` continues. The script that reveals late parts is this
module's own, so its text differs from React's. Resource hints and form actions
are not written into the HTML.

A DOM root needs a complete document. The native runner has one. A Ziran window
page in a browser does not, so render windows with `createRoot` from
`ziran/react`.

Pass a component made with `component()`, or `createElement(App)`, to a root or a
server call. JSX calls a plain function such as `<App />` immediately, before
the root exists, so its hooks throw.

## ZX view bindings

Use the view adapter with the `ziran/ui` host for declarative ZX applications.

```tsx
import { createRoot, useState } from "ziran/react";

function App() {
  const [votes, setVotes] = useState(0);
  return <button onClick={() => setVotes(votes + 1)}>Votes: {votes}</button>;
}

const render = createRoot(App);
export default <main>{render()}</main>;
```

`createRoot` is a ZX adapter. Create the binding once outside the view. The UI
host evaluates it on refresh. Setters update state synchronously and the next
render sees the new values. For multiple changes in one handler, pass updater
functions such as `setVotes((n: number) => n + 1)`.

Use `component` around a nested stateful function and declare it outside the
parent. Each wrapped instance keeps its own hook slots. Render it during the
parent's render, with a stable `key` when siblings can change order. Keys are
scoped to that wrapped parent. Unkeyed instances use their call position.
Removing an instance drops its state. Always call hooks in the same order.
See the [two-counter example](https://git.waozi.xyz/ziran/ziran/src/branch/master/examples/react/main.tsx)
for keyed children and Material UI.

## ZX view API scope

- A ZX class extending `Component` or `PureComponent` can define public fields
  and methods, including `render`. The host supplies `this.props` before field
  initialization. `setState` queues partial objects or functional updates and
  calls optional completion callbacks after render. Mount, update and unmount
  callbacks follow the keyed component lifetime. Pure components compare
  props and state shallowly. Derived constructors and prototype APIs are
  outside the supported class syntax.

- `createContext` provides a default and scoped `Provider` and `Consumer`
  components. Read the nearest provider in a render with `useContext` or
  `use(context)`. A provider change invalidates memoized consumers.
- `forwardRef` passes a ref separately from the remaining props. The web host
  attaches object and callback refs to DOM elements after layout settles and
  clears them on replacement or removal.

- `Suspense` catches pending ZX promises from `use` and `lazy`. It displays
  its `fallback` while waiting and retries on host refresh after settlement.
  Rejections and other thrown values propagate. `lazy` shares one loader
  result across all mounted instances. A suspended subtree remounts on retry.
- `useTransition` tracks outstanding actions. `useOptimistic` replays pending
  updates over the current base state and drops them when their action settles.
  ZX schedules async function bodies as tasks. State updates in a synchronous
  transition are processed on a frame.
- `Activity` retains component state and disconnects effects while hidden.
  Revealing it runs the effect setups again. `useDeferredValue` and
  `startTransition` queue work on the next visible ZX frame. The root needs a
  rendered host element for the frame callback. `useActionState` processes
  synchronous actions in order. Promise-based actions are still unsupported.
- The web host uses the browser View Transition API for `ViewTransition` with
  one host child. `addTransitionType` deduplicates names within a transition.
  An `onUpdate` callback receives a name and the ordered types when the
  element's markup changes. CSS-only changes and enter/exit animations are
  outside this implementation.
- `useState` supports lazy initialization and functional updates. `useReducer`
  accepts an optional initializer. `useRef`, `useId`, `useMemo` and `useCallback`
  keep values across renders. Memoization takes a dependency array.
- `createRef`, `createElement`, `cloneElement`, `isValidElement` and `Fragment`
  operate on ZX values. `createElement` accepts an intrinsic tag or a function component
  and one child or an array of children. Element validation checks the ZX node structure.
- `memo` caches a component's rendered children by shallow prop equality or a
  supplied comparator. State changes in that subtree invalidate the cache.
  `Children` traverses nested arrays, empty slots and ZX elements. It does not
  generate React reconciliation keys or consume iterators.
- `useInsertionEffect`, `useLayoutEffect` and `useEffect` run in that order
  during the synchronous ZX refresh, before the host paints. Dependency changes
  run the prior cleanup. Removing a wrapped child cleans up its subscriptions.
  `useImperativeHandle`, `useEffectEvent` and `useSyncExternalStore` use the same
  component lifetime. Store notifications are observed on the next host refresh.
- `StrictMode`, `Profiler`, `cache`, `cacheSignal` and `useDebugValue` follow
  production client behavior. There is no development instrumentation, server
  rendering or concurrent scheduler. Use ZX event props for view bindings. The [coverage report](https://ziran-lang.org/coverage#react) records the
  specific behaviors compared with upstream React.
