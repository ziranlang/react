/* Properties of React Native that do nothing here yet, by component. The compiler names
 * them where a program sets one. Those for iOS alone and hints about speed aren't
 * listed. Take a name out when its property starts to work. */
#define IGNORED_TYPES                                                                  \
  "type IgnoredView = \"accessibilityActions\" | \"accessibilityHint\" | "             \
  "\"accessible\" | \"aria-busy\" | \"hitSlop\" | \"nativeBackgroundAndroid\" | "      \
  "\"nativeForegroundAndroid\" | \"nextFocusDown\" | \"nextFocusForward\" | "          \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\" | \"onBlurCapture\" | \"onClickCapture\" | "              \
  "\"onGotPointerCapture\" | \"onGotPointerCaptureCapture\" | "                        \
  "\"onKeyDownCapture\" | \"onKeyUp\" | \"onKeyUpCapture\" | "                         \
  "\"onLostPointerCapture\" | \"onLostPointerCaptureCapture\" | "                      \
  "\"onPointerCancelCapture\" | \"onPointerDownCapture\" | "                           \
  "\"onPointerEnterCapture\" | \"onPointerLeaveCapture\" | "                           \
  "\"onPointerMoveCapture\" | \"onPointerOut\" | \"onPointerOutCapture\" | "           \
  "\"onPointerOver\" | \"onPointerOverCapture\" | \"onPointerUpCapture\" | "           \
  "\"onTouchCancel\" | \"onTouchCancelCapture\" | \"onTouchEnd\" | "                   \
  "\"onTouchEndCapture\" | \"onTouchMove\" | \"onTouchMoveCapture\" | "                \
  "\"onTouchStart\" | \"onTouchStartCapture\" | \"screenReaderFocusable\";\n"          \
  "type IgnoredScroll = \"StickyHeaderComponent\" | \"decelerationRate\" | "           \
  "\"disableIntervalMomentum\" | \"endFillColor\" | "                                  \
  "\"experimental_endDraggingSensitivityMultiplier\" | \"fadingEdgeLength\" | "        \
  "\"innerViewRef\" | \"keyboardShouldPersistTaps\" | "                                \
  "\"maintainVisibleContentPosition\" | \"onKeyboardDidHide\" | "                      \
  "\"onKeyboardDidShow\" | \"onMomentumScrollBegin\" | \"onMomentumScrollEnd\" | "     \
  "\"onMouseEnter\" | \"onMouseLeave\" | \"onScrollBeginDrag\" | "                     \
  "\"onScrollEndDrag\" | \"overScrollMode\" | \"pagingEnabled\" | "                    \
  "\"persistentScrollbar\" | \"scrollEnabled\" | \"scrollViewRef\" | "                 \
  "\"scrollsChildToFocus\" | \"snapToAlignment\" | \"snapToEnd\" | "                   \
  "\"snapToInterval\" | \"snapToOffsets\" | \"snapToStart\" | "                        \
  "\"stickyHeaderHiddenOnScroll\";\n"                                                  \
  "type IgnoredTouch = \"accessibilityActions\" | \"accessibilityHint\" | "            \
  "\"accessible\" | \"aria-busy\" | \"hitSlop\" | \"onAccessibilityAction\" | "        \
  "\"pressRetentionOffset\" | \"screenReaderFocusable\";\n"                            \
  "export interface JSXIgnored { ActivityIndicator: IgnoredView | "                    \
  "\"experimental_accessibilityOrder\" | \"hidesWhenStopped\" | \"onMouseEnter\" "     \
  "| \"onMouseLeave\"; Button: \"accessibilityActions\" | \"accessibilityHint\" | "    \
  "\"accessible\" | \"aria-busy\" | \"nextFocusDown\" | \"nextFocusForward\" | "       \
  "\"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" | "                        \
  "\"onAccessibilityAction\"; DrawerLayoutAndroid: IgnoredView | "                     \
  "\"experimental_accessibilityOrder\" | \"onMouseEnter\" | \"onMouseLeave\" | "       \
  "\"statusBarBackgroundColor\"; FlatList: IgnoredView | IgnoredScroll | "             \
  "\"progressViewOffset\" | \"renderScrollComponent\"; Image: IgnoredView | "          \
  "\"blurRadius\" | \"crossOrigin\" | \"defaultSource\" | "                            \
  "\"experimental_accessibilityOrder\" | \"fadeDuration\" | "                          \
  "\"loadingIndicatorSource\" | \"onLoad\" | \"onLoadEnd\" | \"onLoadStart\" | "       \
  "\"onMouseEnter\" | \"onMouseLeave\" | \"onProgress\" | \"referrerPolicy\" | "       \
  "\"srcSet\"; ImageBackground: IgnoredView | \"blurRadius\" | \"crossOrigin\" | "     \
  "\"defaultSource\" | \"experimental_accessibilityOrder\" | \"fadeDuration\" | "      \
  "\"imageRef\" | \"loadingIndicatorSource\" | \"onLoad\" | \"onLoadEnd\" | "          \
  "\"onLoadStart\" | \"onMouseEnter\" | \"onMouseLeave\" | \"onProgress\" | "          \
  "\"referrerPolicy\" | \"srcSet\"; KeyboardAvoidingView: IgnoredView | "              \
  "\"experimental_accessibilityOrder\" | \"onMouseEnter\" | \"onMouseLeave\"; "        \
  "Modal: IgnoredView | \"experimental_accessibilityOrder\" | \"modalRef\" | "         \
  "\"navigationBarTranslucent\" | \"onMouseEnter\" | \"onMouseLeave\" | "              \
  "\"statusBarTranslucent\"; Pressable: IgnoredView | IgnoredTouch | "                 \
  "\"android_ripple\" | \"delayHoverIn\" | \"delayHoverOut\" | "                       \
  "\"experimental_accessibilityOrder\" | \"onHoverIn\" | \"onHoverOut\" | "            \
  "\"unstable_pressDelay\"; ProgressBarAndroid: IgnoredView | "                        \
  "\"experimental_accessibilityOrder\" | \"onMouseEnter\" | \"onMouseLeave\"; "        \
  "RefreshControl: IgnoredView | \"experimental_accessibilityOrder\" | "               \
  "\"onMouseEnter\" | \"onMouseLeave\" | \"progressBackgroundColor\" | "               \
  "\"progressViewOffset\"; ScrollView: IgnoredView | IgnoredScroll; "                  \
  "SectionList: IgnoredView | IgnoredScroll | \"SectionSeparatorComponent\" | "        \
  "\"progressViewOffset\" | \"renderScrollComponent\"; Switch: IgnoredView | "         \
  "\"experimental_accessibilityOrder\" | \"onMouseEnter\" | \"onMouseLeave\"; "        \
  "Text: \"accessibilityActions\" | \"accessibilityHint\" | \"accessible\" | "         \
  "\"adjustsFontSizeToFit\" | \"allowFontScaling\" | "                                 \
  "\"android_hyphenationFrequency\" | \"aria-busy\" | \"dataDetectorType\" | "         \
  "\"maxFontSizeMultiplier\" | \"minimumFontScale\" | \"onAccessibilityAction\" | "    \
  "\"onTextLayout\" | \"pressRetentionOffset\" | \"screenReaderFocusable\" | "         \
  "\"selectable\" | \"textBreakStrategy\"; TextInput: IgnoredView | "                  \
  "\"allowFontScaling\" | \"autoCapitalize\" | \"autoCorrect\" | "                     \
  "\"contextMenuHidden\" | \"disableFullscreenUI\" | \"enterKeyHint\" | "              \
  "\"experimental_acceptDragAndDropTypes\" | \"importantForAutofill\" | "              \
  "\"inlineImageLeft\" | \"inlineImagePadding\" | \"maxFontSizeMultiplier\" | "        \
  "\"onMouseEnter\" | \"onMouseLeave\" | \"returnKeyLabel\" | \"returnKeyType\" | "    \
  "\"scrollEnabled\" | \"selectTextOnFocus\" | \"selectionHandleColor\" | "            \
  "\"textAlignVertical\" | \"textBreakStrategy\" | \"underlineColorAndroid\"; "        \
  "TouchableHighlight: IgnoredTouch | \"nextFocusDown\" | \"nextFocusForward\" "       \
  "| \"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\"; "                       \
  "TouchableNativeFeedback: IgnoredTouch | \"nextFocusDown\" | "                       \
  "\"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\" "   \
  "| \"useForeground\"; TouchableOpacity: IgnoredTouch | \"nextFocusDown\" | "         \
  "\"nextFocusForward\" | \"nextFocusLeft\" | \"nextFocusRight\" | \"nextFocusUp\"; "  \
  "TouchableWithoutFeedback: IgnoredTouch; View: IgnoredView | "                       \
  "\"experimental_accessibilityOrder\" | \"onMouseEnter\" | \"onMouseLeave\"; "        \
  "VirtualizedList: IgnoredView | IgnoredScroll | \"progressViewOffset\" | "           \
  "\"renderScrollComponent\"; VirtualizedSectionList: IgnoredView | "                  \
  "IgnoredScroll | \"SectionSeparatorComponent\" | \"progressViewOffset\" | "          \
  "\"renderScrollComponent\"; }\n"
