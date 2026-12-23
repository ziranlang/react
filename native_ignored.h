/* Properties of React Native that do nothing here yet, by component. The compiler
 * names them where a program sets one. Written by properties.ts in
 * tests/coverage/react-native, which tries every property. */
#define IGNORED_TYPES                                                                  \
  "type IgnoredView = \"accessibilityActions\" | "                                     \
  "\"experimental_accessibilityOrder\" | \"nativeBackgroundAndroid\" | "               \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onClick\" | \"onClickCapture\" | "                    \
  "\"screenReaderFocusable\";\nexport interface JSXIgnored { View: IgnoredView; "      \
  "Text: \"accessibilityActions\" | \"adjustsFontSizeToFit\" | "                       \
  "\"android_hyphenationFrequency\" | \"dataDetectorType\" | "                         \
  "\"onAccessibilityAction\" | \"onTextLayout\" | \"pressRetentionOffset\" | "         \
  "\"screenReaderFocusable\" | \"selectionColor\" | \"textBreakStrategy\"; "           \
  "Image: IgnoredView | \"blurRadius\" | \"crossOrigin\" | \"focusable\" | "           \
  "\"referrerPolicy\" | \"srcSet\" | \"tabIndex\" | \"tintColor\"; "                   \
  "ImageBackground: IgnoredView | \"blurRadius\" | \"crossOrigin\" | "                 \
  "\"focusable\" | \"height\" | \"imageRef\" | \"referrerPolicy\" | \"srcSet\" | "     \
  "\"tabIndex\" | \"tintColor\" | \"width\"; TextInput: \"accessibilityActions\" "     \
  "| \"contextMenuHidden\" | \"disableFullscreenUI\" | "                               \
  "\"experimental_acceptDragAndDropTypes\" | \"focusable\" | "                         \
  "\"importantForAutofill\" | \"inlineImageLeft\" | \"inlineImagePadding\" | "         \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onAccessibilityAction\" | \"onBlurCapture\" | \"onClick\" "     \
  "| \"onClickCapture\" | \"onContentSizeChange\" | \"onFocusCapture\" | "             \
  "\"onScroll\" | \"returnKeyLabel\" | \"screenReaderFocusable\" | "                   \
  "\"selectionHandleColor\" | \"tabIndex\" | \"textBreakStrategy\" | "                 \
  "\"underlineColorAndroid\"; ScrollView: \"StickyHeaderComponent\" | "                \
  "\"accessibilityActions\" | \"disableScrollViewPanResponder\" | "                    \
  "\"endFillColor\" | \"experimental_endDraggingSensitivityMultiplier\" | "            \
  "\"fadingEdgeLength\" | \"focusable\" | \"innerViewRef\" | "                         \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onAccessibilityAction\" | \"onClick\" | "                       \
  "\"onClickCapture\" | \"onKeyboardDidHide\" | \"onKeyboardDidShow\" | "              \
  "\"onResponderEnd\" | \"onResponderGrant\" | \"onResponderMove\" | "                 \
  "\"onResponderRelease\" | \"onResponderStart\" | \"persistentScrollbar\" | "         \
  "\"screenReaderFocusable\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "         \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; FlatList: "                          \
  "\"StickyHeaderComponent\" | \"accessibilityActions\" | "                            \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"innerViewRef\" | \"nativeBackgroundAndroid\" | "                  \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onClick\" | \"onClickCapture\" | "                    \
  "\"onKeyboardDidHide\" | \"onKeyboardDidShow\" | \"onResponderEnd\" | "              \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"persistentScrollbar\" | \"progressViewOffset\" | "         \
  "\"renderScrollComponent\" | \"screenReaderFocusable\" | \"scrollViewRef\" | "       \
  "\"scrollsChildToFocus\" | \"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; "          \
  "VirtualizedList: \"StickyHeaderComponent\" | \"accessibilityActions\" | "           \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"innerViewRef\" | \"nativeBackgroundAndroid\" | "                  \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onClick\" | \"onClickCapture\" | "                    \
  "\"onKeyboardDidHide\" | \"onKeyboardDidShow\" | \"onResponderEnd\" | "              \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"persistentScrollbar\" | \"progressViewOffset\" | "         \
  "\"renderScrollComponent\" | \"screenReaderFocusable\" | \"scrollViewRef\" | "       \
  "\"scrollsChildToFocus\" | \"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; "          \
  "SectionList: \"SectionSeparatorComponent\" | \"StickyHeaderComponent\" | "          \
  "\"accessibilityActions\" | \"disableScrollViewPanResponder\" | "                    \
  "\"endFillColor\" | \"experimental_endDraggingSensitivityMultiplier\" | "            \
  "\"fadingEdgeLength\" | \"focusable\" | \"innerViewRef\" | "                         \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onAccessibilityAction\" | \"onClick\" | "                       \
  "\"onClickCapture\" | \"onKeyboardDidHide\" | \"onKeyboardDidShow\" | "              \
  "\"onResponderEnd\" | \"onResponderGrant\" | \"onResponderMove\" | "                 \
  "\"onResponderRelease\" | \"onResponderStart\" | \"persistentScrollbar\" | "         \
  "\"progressViewOffset\" | \"renderScrollComponent\" | "                              \
  "\"screenReaderFocusable\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "         \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; Pressable: IgnoredView | "           \
  "\"android_disableSound\" | \"pressRetentionOffset\" | \"tabIndex\" | "              \
  "\"unstable_pressDelay\"; TouchableOpacity: \"accessibilityActions\" | "             \
  "\"hostRef\" | \"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "      \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"onAccessibilityAction\" | "                \
  "\"pressRetentionOffset\" | \"screenReaderFocusable\" | "                            \
  "\"touchSoundDisabled\"; TouchableHighlight: \"accessibilityActions\" | "            \
  "\"hostRef\" | \"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "      \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"onAccessibilityAction\" | "                \
  "\"pressRetentionOffset\" | \"screenReaderFocusable\" | "                            \
  "\"touchSoundDisabled\"; TouchableWithoutFeedback: \"accessibilityActions\" | "      \
  "\"onAccessibilityAction\" | \"pressRetentionOffset\" | "                            \
  "\"screenReaderFocusable\" | \"testID\" | \"touchSoundDisabled\"; "                  \
  "TouchableNativeFeedback: \"accessibilityActions\" | \"background\" | "              \
  "\"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "                    \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"onAccessibilityAction\" | "                \
  "\"onLongPress\" | \"onPress\" | \"onPressIn\" | \"onPressOut\" | "                  \
  "\"pressRetentionOffset\" | \"screenReaderFocusable\" | \"style\" | "                \
  "\"touchSoundDisabled\" | \"useForeground\"; Button: \"accessibilityActions\" "      \
  "| \"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "                  \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"onAccessibilityAction\" | "                \
  "\"touchSoundDisabled\"; Switch: IgnoredView | \"tabIndex\"; "                       \
  "ActivityIndicator: IgnoredView; ProgressBarAndroid: IgnoredView; Modal: "           \
  "\"modalRef\" | \"navigationBarTranslucent\" | \"statusBarTranslucent\"; "           \
  "RefreshControl: IgnoredView | \"colors\" | \"onLayout\" | \"style\"; "              \
  "KeyboardAvoidingView: IgnoredView | \"onLayout\"; DrawerLayoutAndroid: "            \
  "IgnoredView | \"onLayout\" | \"statusBarBackgroundColor\"; }\n"
