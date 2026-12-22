# Changelog

## Unreleased

- Import React Native and React DOM types again, such as `ViewStyle`, `TextStyle` and `FlatListProps`.
- The more specific style property wins in any order, as in React Native 0.88.1. `start`, `end`, `marginStart` and `paddingStart` now apply.
- Programs link only the React members they use.
- Plain React Native views, text and controls have React Native 0.88.1's Android defaults.
- Animations, gestures, press timing, colors and platform calls follow React Native 0.88.1's rules.
- Add the missing React Native 0.88.1 exports and all 31 React DOM 19.3.1 exports.
- Add `react-dom/server`, `react-dom/static`, both JSX runtimes and the compiler runtime.
- Add `react-native-sound` as `ziran/react/sound` and AsyncStorage 3's batch calls.
- Optional arguments can be left out, as in `new Sound(file)` and `Easing.back()`.
- `Pressable` takes `style` and `children` functions; Return and Space press it.
- `Switch` draws the Android switch and stays controlled by its owner.
- Lists can come and go without a hook error, and state stays with its component when siblings change.
- List refs add `scrollToEnd`, `scrollToItem` and `scrollToLocation`.
- Animated views redraw only themselves and sleep while nothing moves.
- Color scheme, window size, keyboard and app state no longer redraw the app on timers.
- Accessibility roles, states, values and `aria-*` props reach the platform.
- Context reaches children that pass through a wrapper component.
- Transitions and deferred values run in DOM roots.
- Effects, refs and state follow mounting, replacement and `Activity` visibility.
- `FlatList` with `getItemLayout` renders only the visible rows.
- Add dialogs, Back handling, status bar, keyboard avoidance, sharing and gestures on Android.
- The license is BSD-3-Clause.
