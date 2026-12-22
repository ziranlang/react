# Changelog

## Unreleased

- `Pressable` and touchables with `onPressIn`, `onPressOut`, `onLongPress` or a pressed style answer a mouse on Linux and Windows.
- Press events carry `locationX` and `locationY`.
- Java programs can import `ziran.React` to build windows with state and event handlers.
- Apps mount in a root view that fills the window. Back works without focus, and `Modal` covers the window.
- Safe-area insets and window size on Android leave out the system bars the app already avoids.
- Programs link only the React members they use.
- Plain React Native views, text and controls have React Native 0.88.1's Android defaults.
- Animations, gestures, press timing, colors and platform calls follow React Native 0.88.1's rules.
- Animated `transform` and `opacity` move and fade a view without a new layout.
- Animations with `useNativeDriver`, also in a loop, keep moving on the render thread for up to 250 ms without the program.
- A value that a native animation has moved refuses other animations, as in React Native.
- `AppState` and `AccessibilityInfo` events also arrive through `DeviceEventEmitter`, `memoryWarning` included.
- `Linking.getInitialURL()` and `isAccessibilityServiceEnabled()` answer on desktops.
- Add the missing React Native 0.88.1 exports and all 31 React DOM 19.3.1 exports.
- Add `react-dom/server`, `react-dom/static`, both JSX runtimes and the compiler runtime.
- Add `react-native-sound` as `ziran/react/sound` and AsyncStorage 3's batch calls.
- Optional arguments can be left out, as in `new Sound(file)` and `Easing.back()`.
- `Pressable` takes `style` and `children` functions; Return and Space press it.
- `Switch` draws the Android switch and stays controlled by its owner.
- Lists can come and go without a hook error, and state stays with its component when siblings change.
- `Alert`, `Animated`, `AsyncStorage`, `Dimensions`, `Pressable`, `Sound`, `Switch`, the safe-area hooks and `useState<T>()` have their types.
- `Image` and `Sound` take imported files as the numbers React Native gives them.
- `useWindowDimensions` renders again when the window opens or changes size.
- List refs add `scrollToEnd`, `scrollToItem` and `scrollToLocation`.
- Animated views redraw only themselves and sleep while nothing moves, also when an easing function is given.
- Color scheme, window size, safe area, keyboard and app state no longer redraw the app on timers, and cost little while unchanged.
- Accessibility roles, states, values and `aria-*` props reach the platform.
- Context reaches children that pass through a wrapper component.
- Transitions and deferred values run in DOM roots.
- Effects, refs and state follow mounting, replacement and `Activity` visibility.
- `FlatList` with `getItemLayout` renders only the visible rows.
- Add dialogs, Back handling, status bar, keyboard avoidance, sharing and gestures on Android.
- The license is BSD-3-Clause.
