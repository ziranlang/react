/* Properties of React Native that do nothing here yet, by component. The compiler
 * names them where a program sets one. Written by properties.ts in
 * tests/coverage/react-native, which tries every property. */
#define IGNORED_TYPES                                                                  \
  "type IgnoredView = \"experimental_accessibilityOrder\" | "                          \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\";\nexport interface "      \
  "JSXIgnored { View: IgnoredView; Text: \"adjustsFontSizeToFit\" | "                  \
  "\"android_hyphenationFrequency\" | \"dataDetectorType\" | \"onTextLayout\" | "      \
  "\"selectionColor\" | \"textBreakStrategy\"; Image: IgnoredView | "                  \
  "\"blurRadius\" | \"tintColor\"; ImageBackground: IgnoredView | \"blurRadius\" "     \
  "| \"tintColor\"; TextInput: \"contextMenuHidden\" | \"disableFullscreenUI\" | "     \
  "\"experimental_acceptDragAndDropTypes\" | \"importantForAutofill\" | "              \
  "\"inlineImageLeft\" | \"inlineImagePadding\" | \"nativeBackgroundAndroid\" | "      \
  "\"nativeForegroundAndroid\" | \"onContentSizeChange\" | \"onScroll\" | "            \
  "\"returnKeyLabel\" | \"selectionHandleColor\" | \"textBreakStrategy\"; "            \
  "ScrollView: \"StickyHeaderComponent\" | \"disableScrollViewPanResponder\" | "       \
  "\"endFillColor\" | \"fadingEdgeLength\" | \"nativeBackgroundAndroid\" | "           \
  "\"nativeForegroundAndroid\" | \"onResponderStart\" | \"persistentScrollbar\" "      \
  "| \"scrollsChildToFocus\" | \"stickyHeaderHiddenOnScroll\"; FlatList: "             \
  "\"StickyHeaderComponent\" | \"disableScrollViewPanResponder\" | "                   \
  "\"endFillColor\" | \"fadingEdgeLength\" | \"nativeBackgroundAndroid\" | "           \
  "\"nativeForegroundAndroid\" | \"onResponderStart\" | \"persistentScrollbar\" "      \
  "| \"progressViewOffset\" | \"scrollsChildToFocus\" | "                              \
  "\"stickyHeaderHiddenOnScroll\"; VirtualizedList: \"StickyHeaderComponent\" | "      \
  "\"disableScrollViewPanResponder\" | \"endFillColor\" | \"fadingEdgeLength\" | "     \
  "\"nativeBackgroundAndroid\" | \"nativeForegroundAndroid\" | "                       \
  "\"onResponderStart\" | \"persistentScrollbar\" | \"progressViewOffset\" | "         \
  "\"scrollsChildToFocus\" | \"stickyHeaderHiddenOnScroll\"; SectionList: "            \
  "\"StickyHeaderComponent\" | \"disableScrollViewPanResponder\" | "                   \
  "\"endFillColor\" | \"fadingEdgeLength\" | \"nativeBackgroundAndroid\" | "           \
  "\"nativeForegroundAndroid\" | \"onResponderStart\" | \"persistentScrollbar\" "      \
  "| \"progressViewOffset\" | \"scrollsChildToFocus\" | "                              \
  "\"stickyHeaderHiddenOnScroll\"; Pressable: IgnoredView | "                          \
  "\"android_disableSound\"; TouchableOpacity: \"touchSoundDisabled\"; "               \
  "TouchableHighlight: \"touchSoundDisabled\"; TouchableWithoutFeedback: "             \
  "\"touchSoundDisabled\"; TouchableNativeFeedback: \"background\" | "                 \
  "\"touchSoundDisabled\" | \"useForeground\"; Button: \"touchSoundDisabled\"; "       \
  "Switch: IgnoredView; ActivityIndicator: IgnoredView; ProgressBarAndroid: "          \
  "IgnoredView; Modal: \"navigationBarTranslucent\" | \"statusBarTranslucent\"; "      \
  "RefreshControl: IgnoredView; KeyboardAvoidingView: IgnoredView; "                   \
  "DrawerLayoutAndroid: IgnoredView | \"statusBarBackgroundColor\"; }\n"
