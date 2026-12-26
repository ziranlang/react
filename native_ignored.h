/* Properties of React Native that do nothing here yet, by component. The compiler
 * names them where a program sets one. Written by properties.ts in
 * tests/coverage/react-native, which tries every property. */
#define IGNORED_TYPES                                                                  \
  "type IgnoredView = \"experimental_accessibilityOrder\" | "                          \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onClick\" | \"onClickCapture\" | "                              \
  "\"screenReaderFocusable\";\nexport interface JSXIgnored { View: IgnoredView; "      \
  "Text: \"adjustsFontSizeToFit\" | \"android_hyphenationFrequency\" | "               \
  "\"dataDetectorType\" | \"onTextLayout\" | \"pressRetentionOffset\" | "              \
  "\"screenReaderFocusable\" | \"selectionColor\" | \"textBreakStrategy\"; "           \
  "Image: IgnoredView | \"blurRadius\" | \"crossOrigin\" | \"focusable\" | "           \
  "\"referrerPolicy\" | \"srcSet\" | \"tabIndex\" | \"tintColor\"; "                   \
  "ImageBackground: IgnoredView | \"blurRadius\" | \"crossOrigin\" | "                 \
  "\"focusable\" | \"height\" | \"imageRef\" | \"referrerPolicy\" | \"srcSet\" | "     \
  "\"tabIndex\" | \"tintColor\" | \"width\"; TextInput: \"contextMenuHidden\" | "      \
  "\"disableFullscreenUI\" | \"experimental_acceptDragAndDropTypes\" | "               \
  "\"focusable\" | \"importantForAutofill\" | \"inlineImageLeft\" | "                  \
  "\"inlineImagePadding\" | \"nativeBackgroundAndroid\" | "                            \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | \"onBlurCapture\" "      \
  "| \"onClick\" | \"onClickCapture\" | \"onContentSizeChange\" | "                    \
  "\"onFocusCapture\" | \"onScroll\" | \"returnKeyLabel\" | "                          \
  "\"screenReaderFocusable\" | \"selectionHandleColor\" | \"tabIndex\" | "             \
  "\"textBreakStrategy\"; ScrollView: \"StickyHeaderComponent\" | "                    \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"innerViewRef\" | \"nativeBackgroundAndroid\" | "                  \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | \"onClick\" | "          \
  "\"onClickCapture\" | \"onKeyboardDidHide\" | \"onKeyboardDidShow\" | "              \
  "\"onResponderEnd\" | \"onResponderGrant\" | \"onResponderMove\" | "                 \
  "\"onResponderRelease\" | \"onResponderStart\" | \"persistentScrollbar\" | "         \
  "\"screenReaderFocusable\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "         \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; FlatList: "                          \
  "\"StickyHeaderComponent\" | \"disableScrollViewPanResponder\" | "                   \
  "\"endFillColor\" | \"experimental_endDraggingSensitivityMultiplier\" | "            \
  "\"fadingEdgeLength\" | \"focusable\" | \"innerViewRef\" | "                         \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onClick\" | \"onClickCapture\" | \"onKeyboardDidHide\" | "      \
  "\"onKeyboardDidShow\" | \"onResponderEnd\" | \"onResponderGrant\" | "               \
  "\"onResponderMove\" | \"onResponderRelease\" | \"onResponderStart\" | "             \
  "\"persistentScrollbar\" | \"progressViewOffset\" | \"renderScrollComponent\" "      \
  "| \"screenReaderFocusable\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "       \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; VirtualizedList: "                   \
  "\"StickyHeaderComponent\" | \"disableScrollViewPanResponder\" | "                   \
  "\"endFillColor\" | \"experimental_endDraggingSensitivityMultiplier\" | "            \
  "\"fadingEdgeLength\" | \"focusable\" | \"innerViewRef\" | "                         \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onClick\" | \"onClickCapture\" | \"onKeyboardDidHide\" | "      \
  "\"onKeyboardDidShow\" | \"onResponderEnd\" | \"onResponderGrant\" | "               \
  "\"onResponderMove\" | \"onResponderRelease\" | \"onResponderStart\" | "             \
  "\"persistentScrollbar\" | \"progressViewOffset\" | \"renderScrollComponent\" "      \
  "| \"screenReaderFocusable\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "       \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; SectionList: "                       \
  "\"SectionSeparatorComponent\" | \"StickyHeaderComponent\" | "                       \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"innerViewRef\" | \"nativeBackgroundAndroid\" | "                  \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | \"onClick\" | "          \
  "\"onClickCapture\" | \"onKeyboardDidHide\" | \"onKeyboardDidShow\" | "              \
  "\"onResponderEnd\" | \"onResponderGrant\" | \"onResponderMove\" | "                 \
  "\"onResponderRelease\" | \"onResponderStart\" | \"persistentScrollbar\" | "         \
  "\"progressViewOffset\" | \"renderScrollComponent\" | "                              \
  "\"screenReaderFocusable\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "         \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; Pressable: IgnoredView | "           \
  "\"android_disableSound\" | \"pressRetentionOffset\" | \"tabIndex\" | "              \
  "\"unstable_pressDelay\"; TouchableOpacity: \"hostRef\" | \"nextFocusDown\" | "      \
  "\"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                   \
  "\"nextFocusUp\" | \"pressRetentionOffset\" | \"screenReaderFocusable\" | "          \
  "\"touchSoundDisabled\"; TouchableHighlight: \"hostRef\" | \"nextFocusDown\" | "     \
  "\"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                   \
  "\"nextFocusUp\" | \"pressRetentionOffset\" | \"screenReaderFocusable\" | "          \
  "\"touchSoundDisabled\"; TouchableWithoutFeedback: \"pressRetentionOffset\" | "      \
  "\"screenReaderFocusable\" | \"testID\" | \"touchSoundDisabled\"; "                  \
  "TouchableNativeFeedback: \"background\" | \"nextFocusDown\" | "                     \
  "\"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                   \
  "\"nextFocusUp\" | \"onLongPress\" | \"onPress\" | \"onPressIn\" | "                 \
  "\"onPressOut\" | \"pressRetentionOffset\" | \"screenReaderFocusable\" | "           \
  "\"style\" | \"touchSoundDisabled\" | \"useForeground\"; Button: "                   \
  "\"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "                    \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"touchSoundDisabled\"; Switch: "            \
  "IgnoredView | \"tabIndex\"; ActivityIndicator: IgnoredView; "                       \
  "ProgressBarAndroid: IgnoredView; Modal: \"modalRef\" | "                            \
  "\"navigationBarTranslucent\" | \"statusBarTranslucent\"; RefreshControl: "          \
  "IgnoredView | \"onLayout\" | \"style\"; KeyboardAvoidingView: IgnoredView | "       \
  "\"onLayout\"; DrawerLayoutAndroid: IgnoredView | \"onLayout\" | "                   \
  "\"statusBarBackgroundColor\"; }\n"
