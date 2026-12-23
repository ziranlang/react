/* Properties of React Native that do nothing here yet, by component. The compiler
 * names them where a program sets one. Written by properties.ts in
 * tests/coverage/react-native, which tries every property. */
#define IGNORED_TYPES                                                                  \
  "type IgnoredView = \"accessibilityActions\" | "                                     \
  "\"experimental_accessibilityOrder\" | \"hitSlop\" | "                               \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onAccessibilityAction\" | \"onBlur\" | \"onBlurCapture\" "      \
  "| \"onClick\" | \"onClickCapture\" | \"onFocus\" | \"onResponderReject\" | "        \
  "\"onResponderTerminationRequest\" | \"onTouchCancel\" | "                           \
  "\"onTouchCancelCapture\" | \"onTouchEnd\" | \"onTouchEndCapture\" | "               \
  "\"onTouchMove\" | \"onTouchMoveCapture\" | \"onTouchStart\" | "                     \
  "\"onTouchStartCapture\" | \"screenReaderFocusable\";\nexport interface "            \
  "JSXIgnored { ActivityIndicator: IgnoredView | \"onMoveShouldSetResponder\" | "      \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\"; Button: "     \
  "\"accessibilityActions\" | \"nextFocusDown\" | \"nextFocusForward\" | "             \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"touchSoundDisabled\"; DrawerLayoutAndroid: "          \
  "IgnoredView | \"onLayout\" | \"onMoveShouldSetResponder\" | "                       \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"statusBarBackgroundColor\"; FlatList: \"contentOffset\" | "                       \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"hitSlop\" | \"innerViewRef\" | "                                  \
  "\"maintainVisibleContentPosition\" | \"nativeBackgroundAndroid\" | "                \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onBlur\" | \"onBlurCapture\" | \"onClick\" | "        \
  "\"onClickCapture\" | \"onFocus\" | \"onKeyboardDidHide\" | "                        \
  "\"onKeyboardDidShow\" | \"onMoveShouldSetResponder\" | "                            \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderReject\" | "              \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onResponderTerminationRequest\" | \"onStartShouldSetResponder\" | "               \
  "\"onStartShouldSetResponderCapture\" | \"onTouchCancel\" | "                        \
  "\"onTouchCancelCapture\" | \"onTouchEnd\" | \"onTouchEndCapture\" | "               \
  "\"onTouchMove\" | \"onTouchMoveCapture\" | \"onTouchStart\" | "                     \
  "\"onTouchStartCapture\" | \"persistentScrollbar\" | \"progressViewOffset\" | "      \
  "\"renderScrollComponent\" | \"screenReaderFocusable\" | "                           \
  "\"scrollEventThrottle\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "           \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; ImageBackground: IgnoredView | "     \
  "\"blurRadius\" | \"crossOrigin\" | \"fadeDuration\" | \"focusable\" | "             \
  "\"height\" | \"imageRef\" | \"loadingIndicatorSource\" | \"onLoad\" | "             \
  "\"onLoadEnd\" | \"onLoadStart\" | \"onMoveShouldSetResponder\" | "                  \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"referrerPolicy\" | \"srcSet\" | \"tabIndex\" | \"tintColor\" | \"width\"; "       \
  "Image: IgnoredView | \"blurRadius\" | \"crossOrigin\" | \"fadeDuration\" | "        \
  "\"focusable\" | \"loadingIndicatorSource\" | \"onLoad\" | \"onLoadEnd\" | "         \
  "\"onLoadStart\" | \"onMoveShouldSetResponder\" | "                                  \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"referrerPolicy\" | \"srcSet\" | \"tabIndex\" | \"tintColor\"; "                   \
  "KeyboardAvoidingView: IgnoredView | \"onLayout\"; Modal: IgnoredView | "            \
  "\"focusable\" | \"modalRef\" | \"navigationBarTranslucent\" | \"onLayout\" | "      \
  "\"onMoveShouldSetResponder\" | \"onMoveShouldSetResponderCapture\" | "              \
  "\"onResponderEnd\" | \"onResponderGrant\" | \"onResponderMove\" | "                 \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"statusBarTranslucent\" | \"tabIndex\"; Pressable: IgnoredView | "                 \
  "\"android_disableSound\" | \"android_ripple\" | \"onHoverIn\" | "                   \
  "\"onHoverOut\" | \"onMoveShouldSetResponder\" | "                                   \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"pressRetentionOffset\" | \"tabIndex\" | \"unstable_pressDelay\"; "                \
  "ProgressBarAndroid: IgnoredView | \"onMoveShouldSetResponder\" | "                  \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderRelease\" | "             \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\"; "             \
  "RefreshControl: \"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | "       \
  "\"nativeID\" | \"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "     \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"onAccessibilityAction\" | \"onBlur\" "     \
  "| \"onBlurCapture\" | \"onClick\" | \"onClickCapture\" | \"onFocus\" | "            \
  "\"onFocusCapture\" | \"onLayout\" | \"onMoveShouldSetResponder\" | "                \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderReject\" | "              \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onResponderTerminationRequest\" | \"onStartShouldSetResponder\" | "               \
  "\"onStartShouldSetResponderCapture\" | \"onTouchCancel\" | "                        \
  "\"onTouchCancelCapture\" | \"onTouchEnd\" | \"onTouchEndCapture\" | "               \
  "\"onTouchMove\" | \"onTouchMoveCapture\" | \"onTouchStart\" | "                     \
  "\"onTouchStartCapture\" | \"pointerEvents\" | \"progressBackgroundColor\" | "       \
  "\"progressViewOffset\" | \"role\" | \"screenReaderFocusable\" | \"style\" | "       \
  "\"tabIndex\" | \"testID\"; ScrollView: \"StickyHeaderComponent\" | "                \
  "\"accessibilityActions\" | \"contentOffset\" | "                                    \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"hitSlop\" | \"innerViewRef\" | "                                  \
  "\"maintainVisibleContentPosition\" | \"nativeBackgroundAndroid\" | "                \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onBlur\" | \"onBlurCapture\" | \"onClick\" | "        \
  "\"onClickCapture\" | \"onContentSizeChange\" | \"onFocus\" | "                      \
  "\"onKeyboardDidHide\" | \"onKeyboardDidShow\" | \"onMoveShouldSetResponder\" "      \
  "| \"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                      \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderReject\" | "              \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onResponderTerminationRequest\" | \"onStartShouldSetResponder\" | "               \
  "\"onStartShouldSetResponderCapture\" | \"onTouchCancel\" | "                        \
  "\"onTouchCancelCapture\" | \"onTouchEnd\" | \"onTouchEndCapture\" | "               \
  "\"onTouchMove\" | \"onTouchMoveCapture\" | \"onTouchStart\" | "                     \
  "\"onTouchStartCapture\" | \"persistentScrollbar\" | \"screenReaderFocusable\" "     \
  "| \"scrollEventThrottle\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "         \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; SectionList: "                       \
  "\"SectionSeparatorComponent\" | \"StickyHeaderComponent\" | "                       \
  "\"accessibilityActions\" | \"contentOffset\" | "                                    \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"hitSlop\" | \"innerViewRef\" | "                                  \
  "\"maintainVisibleContentPosition\" | \"nativeBackgroundAndroid\" | "                \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onBlur\" | \"onBlurCapture\" | \"onClick\" | "        \
  "\"onClickCapture\" | \"onFocus\" | \"onKeyboardDidHide\" | "                        \
  "\"onKeyboardDidShow\" | \"onMoveShouldSetResponder\" | "                            \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderReject\" | "              \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onResponderTerminationRequest\" | \"onStartShouldSetResponder\" | "               \
  "\"onStartShouldSetResponderCapture\" | \"onTouchCancel\" | "                        \
  "\"onTouchCancelCapture\" | \"onTouchEnd\" | \"onTouchEndCapture\" | "               \
  "\"onTouchMove\" | \"onTouchMoveCapture\" | \"onTouchStart\" | "                     \
  "\"onTouchStartCapture\" | \"persistentScrollbar\" | \"progressViewOffset\" | "      \
  "\"renderScrollComponent\" | \"screenReaderFocusable\" | "                           \
  "\"scrollEventThrottle\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "           \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; Switch: IgnoredView | "              \
  "\"onMoveShouldSetResponder\" | \"onMoveShouldSetResponderCapture\" | "              \
  "\"onResponderEnd\" | \"onResponderGrant\" | \"onResponderMove\" | "                 \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"onTintColor\" | \"tabIndex\" | \"thumbTintColor\" | \"tintColor\"; Text: "        \
  "\"accessibilityActions\" | \"adjustsFontSizeToFit\" | \"allowFontScaling\" | "      \
  "\"android_hyphenationFrequency\" | \"dataDetectorType\" | "                         \
  "\"maxFontSizeMultiplier\" | \"onAccessibilityAction\" | "                           \
  "\"onMoveShouldSetResponder\" | \"onResponderTerminationRequest\" | "                \
  "\"onTextLayout\" | \"pressRetentionOffset\" | \"screenReaderFocusable\" | "         \
  "\"selectionColor\" | \"textBreakStrategy\"; TextInput: "                            \
  "\"accessibilityActions\" | \"allowFontScaling\" | \"contextMenuHidden\" | "         \
  "\"disableFullscreenUI\" | \"experimental_acceptDragAndDropTypes\" | "               \
  "\"focusable\" | \"hitSlop\" | \"importantForAutofill\" | \"inlineImageLeft\" "      \
  "| \"inlineImagePadding\" | \"maxFontSizeMultiplier\" | "                            \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | \"nextFocusDown\" "     \
  "| \"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                 \
  "\"nextFocusUp\" | \"onAccessibilityAction\" | \"onBlurCapture\" | \"onClick\" "     \
  "| \"onClickCapture\" | \"onContentSizeChange\" | \"onMoveShouldSetResponder\" "     \
  "| \"onMoveShouldSetResponderCapture\" | \"onPress\" | \"onPressIn\" | "             \
  "\"onPressOut\" | \"onResponderEnd\" | \"onResponderGrant\" | "                      \
  "\"onResponderMove\" | \"onResponderReject\" | \"onResponderRelease\" | "            \
  "\"onResponderStart\" | \"onResponderTerminate\" | "                                 \
  "\"onResponderTerminationRequest\" | \"onScroll\" | "                                \
  "\"onStartShouldSetResponder\" | \"onStartShouldSetResponderCapture\" | "            \
  "\"onTouchCancel\" | \"onTouchCancelCapture\" | \"onTouchEnd\" | "                   \
  "\"onTouchEndCapture\" | \"onTouchMove\" | \"onTouchMoveCapture\" | "                \
  "\"onTouchStart\" | \"onTouchStartCapture\" | \"returnKeyLabel\" | "                 \
  "\"screenReaderFocusable\" | \"selectTextOnFocus\" | \"selection\" | "               \
  "\"selectionHandleColor\" | \"tabIndex\" | \"textAlignVertical\" | "                 \
  "\"textBreakStrategy\" | \"underlineColorAndroid\"; TouchableHighlight: "            \
  "\"accessibilityActions\" | \"hitSlop\" | \"hostRef\" | \"nextFocusDown\" | "        \
  "\"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | "                   \
  "\"nextFocusUp\" | \"onAccessibilityAction\" | \"onBlur\" | \"onFocus\" | "          \
  "\"pressRetentionOffset\" | \"screenReaderFocusable\" | "                            \
  "\"touchSoundDisabled\"; TouchableNativeFeedback: \"accessibilityActions\" | "       \
  "\"background\" | \"hitSlop\" | \"nextFocusDown\" | \"nextFocusForward\" | "         \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onBlur\" | \"onFocus\" | \"onLongPress\" | "          \
  "\"onPress\" | \"onPressIn\" | \"onPressOut\" | \"pressRetentionOffset\" | "         \
  "\"screenReaderFocusable\" | \"style\" | \"touchSoundDisabled\" | "                  \
  "\"useForeground\"; TouchableOpacity: \"accessibilityActions\" | \"hitSlop\" | "     \
  "\"hostRef\" | \"nextFocusDown\" | \"nextFocusForward\" | \"nextFocusLeft\" | "      \
  "\"nextFocusRight\" | \"nextFocusUp\" | \"onAccessibilityAction\" | \"onBlur\" "     \
  "| \"onFocus\" | \"pressRetentionOffset\" | \"screenReaderFocusable\" | "            \
  "\"touchSoundDisabled\"; TouchableWithoutFeedback: \"accessibilityActions\" | "      \
  "\"hitSlop\" | \"onAccessibilityAction\" | \"onBlur\" | \"onFocus\" | "              \
  "\"pressRetentionOffset\" | \"screenReaderFocusable\" | \"style\" | \"testID\" "     \
  "| \"touchSoundDisabled\"; View: IgnoredView; VirtualizedList: "                     \
  "\"StickyHeaderComponent\" | \"accessibilityActions\" | \"contentOffset\" | "        \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | "                            \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"focusable\" | \"hitSlop\" | \"innerViewRef\" | "                                  \
  "\"maintainVisibleContentPosition\" | \"nativeBackgroundAndroid\" | "                \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onBlur\" | \"onBlurCapture\" | \"onClick\" | "        \
  "\"onClickCapture\" | \"onFocus\" | \"onKeyboardDidHide\" | "                        \
  "\"onKeyboardDidShow\" | \"onMoveShouldSetResponder\" | "                            \
  "\"onMoveShouldSetResponderCapture\" | \"onResponderEnd\" | "                        \
  "\"onResponderGrant\" | \"onResponderMove\" | \"onResponderReject\" | "              \
  "\"onResponderRelease\" | \"onResponderStart\" | \"onResponderTerminate\" | "        \
  "\"onResponderTerminationRequest\" | \"onStartShouldSetResponder\" | "               \
  "\"onStartShouldSetResponderCapture\" | \"onTouchCancel\" | "                        \
  "\"onTouchCancelCapture\" | \"onTouchEnd\" | \"onTouchEndCapture\" | "               \
  "\"onTouchMove\" | \"onTouchMoveCapture\" | \"onTouchStart\" | "                     \
  "\"onTouchStartCapture\" | \"persistentScrollbar\" | \"progressViewOffset\" | "      \
  "\"renderScrollComponent\" | \"screenReaderFocusable\" | "                           \
  "\"scrollEventThrottle\" | \"scrollViewRef\" | \"scrollsChildToFocus\" | "           \
  "\"stickyHeaderHiddenOnScroll\" | \"tabIndex\"; }\n"
