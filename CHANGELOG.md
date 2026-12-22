# Changelog

## Unreleased

- Accept calls that leave out optional arguments, such as `new Sound(file)`,
  `Easing.back()`, `new Animated.ValueXY()` and
  `LayoutAnimation.configureNext(config)`.
- Import `ziran/bytes`, `ziran/scroll` and `ziran/audio` through their package
  entries, so apps with locked packages and no local links build.
- Export the `ReactNode` type.
- Give plain React Native views, text, pressables, switches, scroll views and
  modals the defaults of React Native 0.88.1 on Android. Views are border-box
  columns, text starts at 14 px black, and line heights are pixels. Elements
  with a `className` keep the look of the app's own stylesheet.
- `Pressable` accepts `style` and `children` functions of `{ pressed }`, and
  Return or Space press it. `Switch` draws the Android switch with `trackColor`
  and `thumbColor` and stays controlled by its owner.
- Map accessibility roles, states, values, live regions and the `aria-*`
  aliases, and accept transform arrays, `fontVariant` and `numberOfLines={1}`.
- Animated views advance on the display clock and redraw only themselves. They
  sleep while nothing moves. Animated component props outside `style` render
  again as before.
- Sample the color scheme, window size, keyboard and app state between frames.
  Listeners no longer run timers that redraw the whole app several times a
  second, and `useColorScheme` in many components shares one request.
- Add `react-native-sound` as `ziran/react/sound`, `Image.resolveAssetSource`,
  the AsyncStorage 3 calls `getMany`, `setMany` and `removeMany`, and
  `I18nManager.getConstants().localeIdentifier`.
- Complete the earlier parity work: optional AppRegistry arguments, `memo`
  without a comparison, image resize modes, list empty and footer components,
  Escape as Back on desktop and the desktop color scheme.

- Add `react-dom/server`, `react-dom/static`, `react-dom/test-utils`, both JSX
  runtimes and the compiler runtime. React DOM 19.3.1 now has all 31 exports.
- Draw components where they stand in the tree. Context now reaches children that
  pass through a wrapper component, which got the default value before.
- Run transitions and deferred values in DOM roots. They were queued and never
  applied.
- Resolve dynamic JSX attributes in DOM roots, take `defaultValue` once, and hide
  the content of a hidden `Activity`.
- Add `forceUpdate`, `act`, `version` and the remaining React exports. Effects no
  longer need a dependency list, and `createElement` takes any number of children.
- Add the 12 missing React Native 0.88.1 exports, including virtual views, columns
  and rows.

- Forward explicit successful form submission callbacks to React form handlers.

- Use the shared raw JSON codec for native HTML and platform messages.
- Describe Children callbacks with numeric indices in C99 and accept omitted
  cloneElement overrides and children while retaining the original element.

- Preserve generic state, memo, callback and ordered ref signatures in portable
  images, including the distinct state value and setter positions and nullable
  or undefined ref values when admitted by the initializer.

- Pin `websocket 2a62bd3c`, `scroll c498650c`, `ui 2d5513a9`.

- Accept calls to `useReducer`, `useDebugValue` and `useDeferredValue` without
  the optional initializer, formatter or initial value.

- Preserve component props and keys in JSX. Render Fragment, StrictMode, Activity
  and Suspense children inside their owning boundaries so state and effect
  lifetimes follow mounting, replacement and visibility changes.

- Defer JSX provider children until their context is active. Nested providers,
  conditional reads and explicit null values now respect the nearest provider.

- Use the same UI revision as Material controls for text, scrolling and rich editing.

- Align shared UI dependency revisions with the persistent floating surface API.

- Expose the native ZX document and inline HTML parser on Linux. Read network
  state and safe-area insets on Linux and in browsers.

- Preserve the root component across surface prop updates. Expose callable app entries, registry snapshots and host-initiated headless tasks.
- Add drawer gestures, layout transitions, Android HTTP networking and a debug banner for explicit LogBox messages.
- Add notification and settings event handling and adapters for registered Apple platform providers.

- Add native view refs, measurement, registry lookups and commands, dialogs, Back handling, progress controls, status bar, keyboard avoidance and Android developer menus.
- Route captured Android presses through pressability, draw native ripple feedback and preserve scrolling during pull-to-refresh.

- Route Android dialogs, permissions, application events, accessibility, appearance, keyboard, sharing, links, clipboard, vibration and toasts through the React host.
- Add animated values, timing and spring transitions, numeric interpolation, platform colors, pressability and single-pointer pan gestures. Use the renderer’s millisecond timestamps and logical pointer coordinates.

- Hydrate existing DOM nodes, deduplicate document resources and track form actions and resets.
- Add section lists, touch feedback, asset registration, event emitters, root context and device information to the native C99 entry.

- Expose React, React DOM and the DOM client directly from C99, preserving named and default imports.
- Generate all four editor interfaces from the C entries.
- Skip React effect traversal in subtrees with no work in the current phase.
- Add VirtualizedList, ImageBackground, Easing, device event subscriptions and
  density-aware hairlines to the portable React Native entry.

- Virtualize FlatList for fixed item layouts: `getItemLayout` windows the
  rows around the live scroll offset with top and bottom spacers, stable
  keys, `initialNumToRender` and an RN-shaped `onScroll`, while lists
  without it keep rendering every item.

- Add a C99 React Native entry for views, style objects, input events, display metrics and native module lookup.

- Declare BSD-3-Clause in the package manifest and include the license in the package.

- Convert style objects on intrinsic elements in ZX views to CSS text, with
  the same property names and pixel units as DOM roots.

- Render keyed fragments as one remountable group, render elements created
  with a component type, and keep `isValidElement` true for `<Fragment />`.
  In ZX views, text `onChange` follows each edit and `onSubmit` receives an
  event with `target`, `preventDefault` and `stopPropagation`.

- Run passive effect cleanup for removed components after the new layout and
  before new subscriptions in both DOM roots and ZX views.

- Keep DOM event handling, reconciliation and cleanup out of applications
  that use only ZX view bindings. DOM roots still share the hook lifecycle.

- Add DOM client roots and portals, keyed ordinary JSX, ref and effect cleanup,
  event propagation, lazy retries and typed hook and event declarations. Keep
  the existing `createRoot(App)` view binding.

- Add promise-aware `use`, `Suspense`, shared lazy component loaders, pending
  transitions, and optimistic updates with rollback on settlement.

- Support class components with keyed instances, partial and functional state
  updates, lifecycle methods and shallow equality for pure components.

- Keep hidden activity state, reconnect effects on reveal, queue transition
  actions and deferred values on ZX frames, and name views for web transitions.

- Add scoped providers, context hooks and forwarded element refs.

- Commit insertion, layout and passive effects in ZX, with cleanup, imperative
  refs, subscriptions, effect events, component memoization and child traversal.

- Add ZX render bindings, keyed function components, state and reducer hooks,
  memoization, refs, IDs and element helpers for TSX applications.
