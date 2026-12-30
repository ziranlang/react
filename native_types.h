/* The public types of React Native that no component declares itself. An event
 * declares only what it carries. */
#define NATIVE_TYPES                                                                   \
  "export interface LayoutRectangle { readonly x: number; readonly y: "                \
  "number; readonly width: number; readonly height: number; }\n"                       \
  "export type LayoutChangeEvent = NativeSyntheticEvent<{ readonly "                   \
  "layout: LayoutRectangle; readonly target?: number }>;\n"                            \
  "export interface TargetedEvent { readonly target: number; }\n"                      \
  "export type BlurEvent = NativeSyntheticEvent<TargetedEvent>;\n"                     \
  "export type FocusEvent = NativeSyntheticEvent<TargetedEvent>;\n"                    \
  "export interface KeyEvent { readonly key: string; readonly code: "                  \
  "string; readonly altKey: boolean; readonly ctrlKey: boolean; "                      \
  "readonly metaKey: boolean; readonly shiftKey: boolean; readonly "                   \
  "repeat?: boolean; readonly isComposing?: boolean; }\n"                              \
  "export type KeyDownEvent = NativeSyntheticEvent<KeyEvent>;\n"                       \
  "export type KeyUpEvent = NativeSyntheticEvent<KeyEvent>;\n"                         \
  "export type MouseEvent = NativeSyntheticEvent<{ readonly clientX: "                 \
  "number; readonly clientY: number; readonly pageX: number; readonly "                \
  "pageY: number; readonly timestamp: number }>;\n"                                    \
  "export interface NativeUIEvent { readonly detail: number; }\n"                      \
  "export interface NativeMouseEvent extends NativeUIEvent { readonly "                \
  "screenX: number; readonly screenY: number; readonly pageX: number; "                \
  "readonly pageY: number; readonly clientX: number; readonly clientY: "               \
  "number; readonly x: number; readonly y: number; readonly ctrlKey: "                 \
  "boolean; readonly shiftKey: boolean; readonly altKey: boolean; "                    \
  "readonly metaKey: boolean; readonly button: number; readonly "                      \
  "buttons: number; readonly relatedTarget: null | number | "                          \
  "HostInstance; readonly offsetX: number; readonly offsetY: number; }\n"              \
  "export interface NativePointerEvent extends NativeMouseEvent { "                    \
  "readonly pointerId: number; readonly width: number; readonly height: "              \
  "number; readonly pressure: number; readonly tangentialPressure: "                   \
  "number; readonly tiltX: number; readonly tiltY: number; readonly "                  \
  "twist: number; readonly pointerType: string; readonly isPrimary: "                  \
  "boolean; }\n"                                                                       \
  "export type PointerEvent = NativeSyntheticEvent<NativePointerEvent>;\n"             \
  "export type ScrollEvent = NativeSyntheticEvent<NativeScrollEvent>;\n"               \
  "export type SwitchChangeEvent = NativeSyntheticEvent<{ readonly "                   \
  "target: number; readonly value: boolean }>;\n"                                      \
  "export type DrawerSlideEvent = NativeSyntheticEvent<{ readonly "                    \
  "offset: number }>;\n"                                                               \
  "export type ImageErrorEvent = NativeSyntheticEvent<{ readonly error: "              \
  "string }>;\n"                                                                       \
  "export type ImageLoadEvent = NativeSyntheticEvent<{ readonly source: "              \
  "{ height: number; width: number; uri: string } }>;\n"                               \
  "export type ImageProgressEventIOS = NativeSyntheticEvent<{ readonly "               \
  "loaded: number; readonly total: number }>;\n"                                       \
  "export type TextLayoutEvent = NativeSyntheticEvent<{ readonly lines: "              \
  "Array<{ readonly x: number; readonly y: number; readonly width: "                   \
  "number; readonly height: number; readonly ascender: number; readonly "              \
  "capHeight: number; readonly descender: number; readonly text: "                     \
  "string; readonly xHeight: number }> }>;\n"                                          \
  "export type TextInputBlurEvent = BlurEvent;\n"                                      \
  "export type TextInputFocusEvent = FocusEvent;\n"                                    \
  "export type TextInputChangeEvent = NativeSyntheticEvent<{ readonly "                \
  "eventCount: number; readonly target: number; readonly text: string; "               \
  "readonly selection?: { start: number; end: number } }>;\n"                          \
  "export type TextInputContentSizeChangeEvent = NativeSyntheticEvent<{ "              \
  "readonly target: number; readonly contentSize: { readonly width: "                  \
  "number; readonly height: number } }>;\n"                                            \
  "export type TextInputEndEditingEvent = NativeSyntheticEvent<{ "                     \
  "readonly target: number; readonly eventCount: number; readonly text: "              \
  "string }>;\n"                                                                       \
  "export type TextInputSubmitEditingEvent = NativeSyntheticEvent<{ "                  \
  "readonly target: number; readonly eventCount: number; readonly text: "              \
  "string }>;\n"                                                                       \
  "export type TextInputKeyPressEvent = NativeSyntheticEvent<{ readonly "              \
  "key: string; readonly target?: number; readonly eventCount: number "                \
  "}>;\n"                                                                              \
  "export type TextInputSelectionChangeEvent = NativeSyntheticEvent<{ "                \
  "readonly target: number; readonly selection: { start: number; end: "                \
  "number } }>;\n"                                                                     \
  "export type AccessibilityActionEvent = NativeSyntheticEvent<{ "                     \
  "readonly actionName: string }>;\n"                                                  \
  "export interface AccessibilityActionInfo { readonly name: string; "                 \
  "readonly label?: string; }\n"                                                       \
  "export type AccessibilityRole = string;\n"                                          \
  "export interface AccessibilityState { disabled?: boolean; selected?: "              \
  "boolean; checked?: boolean | \"mixed\"; busy?: boolean; expanded?: "                \
  "boolean; }\n"                                                                       \
  "export interface AccessibilityValue { readonly min?: number; "                      \
  "readonly max?: number; readonly now?: number; readonly text?: "                     \
  "string; }\n"                                                                        \
  "export type AlertType = \"default\" | \"plain-text\" | \"secure-text\" | "          \
  "\"login-password\";\n"                                                              \
  "export type AlertButtonStyle = \"default\" | \"cancel\" | \"destructive\";\n"       \
  "export type AppStateEvent = \"change\" | \"memoryWarning\" | \"blur\" | "           \
  "\"focus\";\n"                                                                       \
  "export type AssetDestPathResolver = \"android\" | \"generic\";\n"                   \
  "export type AutoCapitalize = \"none\" | \"sentences\" | \"words\" | "               \
  "\"characters\";\n"                                                                  \
  "export type BackPressEventName = \"backPress\" | \"hardwareBackPress\";\n"          \
  "export type SubmitBehavior = \"submit\" | \"blurAndSubmit\" | \"newline\";\n"       \
  "export type InputModeOptions = \"none\" | \"text\" | \"decimal\" | "                \
  "\"numeric\" | \"tel\" | \"search\" | \"email\" | \"url\";\n"                        \
  "export type KeyboardTypeOptions = \"default\" | \"email-address\" | "               \
  "\"numeric\" | \"phone-pad\" | \"number-pad\" | \"decimal-pad\" | \"url\" | "        \
  "\"ascii-capable\" | \"numbers-and-punctuation\" | \"name-phone-pad\" | "            \
  "\"twitter\" | \"web-search\" | \"ascii-capable-number-pad\" | "                     \
  "\"visible-password\";\n"                                                            \
  "export type EnterKeyHintTypeOptions = \"done\" | \"go\" | \"next\" | "              \
  "\"search\" | \"send\" | \"previous\" | \"enter\";\n"                                \
  "export type ReturnKeyTypeOptions = \"done\" | \"go\" | \"next\" | \"search\" "      \
  "| \"send\" | \"default\" | \"emergency-call\" | \"google\" | \"join\" | "           \
  "\"route\" | \"yahoo\" | \"none\" | \"previous\";\n"                                 \
  "export type KeyboardEventEasing = \"easeIn\" | \"easeInEaseOut\" | "                \
  "\"easeOut\" | \"linear\" | \"keyboard\";\n"                                         \
  "export type KeyboardEventName = \"keyboardWillShow\" | "                            \
  "\"keyboardDidShow\" | \"keyboardWillHide\" | \"keyboardDidHide\" | "                \
  "\"keyboardWillChangeFrame\" | \"keyboardDidChangeFrame\";\n"                        \
  "export type PlatformOSType = \"ios\" | \"android\" | \"macos\" | \"windows\" "      \
  "| \"web\" | \"native\";\n"                                                          \
  "export type StatusBarAnimation = \"none\" | \"fade\" | \"slide\";\n"                \
  "export type ImageResizeMode = \"center\" | \"contain\" | \"cover\" | "              \
  "\"repeat\" | \"stretch\" | \"none\";\n"                                             \
  "export type ImageSource = ImageRequireSource | ImageURISource | "                   \
  "ReadonlyArray<ImageURISource>;\n"                                                   \
  "export interface ImageSize { width: number; height: number; }\n"                    \
  "export interface ImageResolvedAssetSource { readonly height: number; "              \
  "readonly width: number; readonly scale: number; readonly uri: "                     \
  "string; }\n"                                                                        \
  "export interface PressableAndroidRippleConfig { color?: ColorValue; "               \
  "borderless?: boolean; radius?: number; foreground?: boolean; alpha?: "              \
  "number; }\n"                                                                        \
  "export type DimensionValue = number | string | \"auto\" | null;\n"                  \
  "export type CursorValue = \"auto\" | \"pointer\";\n"                                \
  "export type ProcessedColorValue = number;\n"                                        \
  "export interface EdgeInsetsValue { top: number; left: number; right: "              \
  "number; bottom: number; }\n"                                                        \
  "export interface EdgeInsetsProp { top?: number; left?: number; "                    \
  "right?: number; bottom?: number; }\n"                                               \
  "export interface PointValue { x: number; y: number; }\n"                            \
  "export interface BoxShadowValue { offsetX: number | string; offsetY: "              \
  "number | string; color?: ColorValue; blurRadius?: number | string; "                \
  "spreadDistance?: number | string; inset?: boolean; }\n"                             \
  "export interface DropShadowValue { offsetX: number | string; "                      \
  "offsetY: number | string; standardDeviation?: number | string; "                    \
  "color?: ColorValue; }\n"                                                            \
  "export type FilterFunction = { brightness: number | string } | { "                  \
  "blur: number | string } | { contrast: number | string } | { "                       \
  "grayscale: number | string } | { hueRotate: number | string } | { "                 \
  "invert: number | string } | { opacity: number | string } | { "                      \
  "saturate: number | string } | { sepia: number | string } | { "                      \
  "dropShadow: DropShadowValue | string };\n"                                          \
  "export interface DisplayMetrics { width: number; height: number; "                  \
  "scale: number; fontScale: number; }\n"                                              \
  "export interface DisplayMetricsAndroid extends DisplayMetrics { "                   \
  "densityDpi: number; }\n"                                                            \
  "export interface DimensionsPayload { window?: DisplayMetrics; "                     \
  "screen?: DisplayMetrics; windowPhysicalPixels?: "                                   \
  "DisplayMetricsAndroid; screenPhysicalPixels?: DisplayMetricsAndroid; "              \
  "}\n"                                                                                \
  "export interface ShareAction { action: \"sharedAction\" | "                         \
  "\"dismissedAction\"; activityType?: string | null; }\n"                             \
  "export interface ShareOptions { dialogTitle?: string; "                             \
  "excludedActivityTypes?: string[]; tintColor?: ColorValue; subject?: "               \
  "string; anchor?: number; }\n"                                                       \
  "export type ShareContent = { title?: string; url: string; message?: "               \
  "string } | { title?: string; url?: string; message: string };\n"                    \
  "export interface Separators { highlight: () => void; unhighlight: () "              \
  "=> void; updateProps: (select: \"leading\" | \"trailing\", newProps: "              \
  "any) => void; }\n"                                                                  \
  "export interface ListRenderItemInfo<ItemT = any> { item: ItemT; "                   \
  "index: number; separators: Separators; }\n"                                         \
  "export type ListRenderItem<ItemT = any> = (info: "                                  \
  "ListRenderItemInfo<ItemT>) => any;\n"                                               \
  "export interface ListViewToken { item: any; key: string; index?: "                  \
  "number; isViewable: boolean; section?: any; }\n"                                    \
  "export interface SectionBase<ItemT = any> { data: "                                 \
  "ReadonlyArray<ItemT>; key?: string; renderItem?: (info: any) => any; "              \
  "ItemSeparatorComponent?: any; keyExtractor?: (item: ItemT, index: "                 \
  "number) => string; }\n"                                                             \
  "export interface SectionListRenderItemInfo<ItemT = any, SectionT = "                \
  "any> { item: ItemT; index: number; separators: Separators; section: "               \
  "SectionBase<ItemT> & SectionT; }\n"                                                 \
  "export type SectionListRenderItem<ItemT = any, SectionT = any> = "                  \
  "(info: SectionListRenderItemInfo<ItemT, SectionT>) => any;\n"                       \
  "export type SectionListData<ItemT = any, SectionT = any> = "                        \
  "SectionBase<ItemT> & SectionT;\n"                                                   \
  "export interface ScrollToLocationParamsType { animated?: boolean; "                 \
  "itemIndex: number; sectionIndex: number; viewOffset?: number; "                     \
  "viewPosition?: number; }\n"                                                         \
  "export interface ScrollViewScrollToOptions { x?: number; y?: number; "              \
  "animated?: boolean; }\n"                                                            \
  "export type MeasureLayoutOnSuccessCallback = (left: number, top: "                  \
  "number, width: number, height: number) => void;\n"                                  \
  "export type RootTag = number;\n"                                                    \
  "export type ActivityIndicatorInstance = HostInstance;\n"                            \
  "export type ModalInstance = HostInstance;\n"                                        \
  "export type ProgressBarAndroidInstance = HostInstance;\n"                           \
  "export interface ScrollViewImperativeMethods { scrollTo(options?: "                 \
  "ScrollViewScrollToOptions | number, deprecatedX?: number, "                         \
  "deprecatedAnimated?: boolean): void; scrollToEnd(options?: "                        \
  "ScrollViewScrollToOptions): void; flashScrollIndicators(): void; "                  \
  "getScrollResponder(): ScrollResponderType; getNativeScrollRef(): "                  \
  "ScrollViewInstance | null; getScrollableNode(): number | null; "                    \
  "getInnerViewRef(): ViewInstance | null; getInnerViewNode(): number | null; "        \
  "}\n"                                                                                \
  "export type ScrollResponderType = ScrollViewImperativeMethods;\n"                   \
  "export interface ScrollViewInstance extends HostInstance, "                         \
  "ScrollViewImperativeMethods {}\n"                                                   \
  "export type FlatListInstance = FlatList;\n"                                         \
  "export interface SectionListInstance { readonly props: any; "                       \
  "scrollToLocation(params: "                                                          \
  "ScrollToLocationParamsType): void; getScrollResponder(): "                          \
  "ScrollResponderType | null; getScrollableNode(): any; "                             \
  "flashScrollIndicators(): void; recordInteraction(): void; "                         \
  "setNativeProps(props: any): void; }\n"                                              \
  "export type AccessibilityProps = Pick<ViewProps, \"accessible\" | "                 \
  "\"accessibilityLabel\" | \"accessibilityHint\" | \"accessibilityRole\" | "          \
  "\"accessibilityState\" | \"accessibilityValue\" | \"accessibilityActions\""         \
  " | \"accessibilityLiveRegion\" | \"accessibilityViewIsModal\" | "                   \
  "\"accessibilityElementsHidden\">;\n"                                                \
  "export type TransformsStyle = Pick<ViewStyle, \"transform\" | "                     \
  "\"transformOrigin\">;\n"                                                            \
  "export interface NativeColorValue { dynamic: DynamicColorIOSTuple; }\n"             \
  "export type OpaqueColorValue = NativeColorValue;\n"                                 \
  "export type SwitchInstance = HostInstance;\n"                                       \
  "export type TextInputInstance = HostInstance;\n"                                    \
  "export type TouchableOpacityProps = TouchableProps;\n"                              \
  "export type TouchableHighlightProps = TouchableProps;\n"                            \
  "export type TouchableWithoutFeedbackProps = PressableProps;\n"                      \
  "export type TextContentType = \"none\" | \"URL\" | \"addressCity\" | "              \
  "\"addressCityAndState\" | \"addressState\" | \"countryName\" | "                    \
  "\"creditCardNumber\" | \"creditCardExpiration\" | "                                 \
  "\"creditCardExpirationMonth\" | \"creditCardExpirationYear\" | "                    \
  "\"creditCardSecurityCode\" | \"creditCardType\" | \"creditCardName\" | "            \
  "\"creditCardGivenName\" | \"creditCardMiddleName\" | "                              \
  "\"creditCardFamilyName\" | \"emailAddress\" | \"familyName\" | "                    \
  "\"fullStreetAddress\" | \"givenName\" | \"jobTitle\" | \"location\" | "             \
  "\"middleName\" | \"name\" | \"namePrefix\" | \"nameSuffix\" | \"nickname\" | "      \
  "\"organizationName\" | \"postalCode\" | \"streetAddressLine1\" | "                  \
  "\"streetAddressLine2\" | \"sublocality\" | \"telephoneNumber\" | "                  \
  "\"username\" | \"password\" | \"newPassword\" | \"oneTimeCode\" | "                 \
  "\"birthdate\" | \"birthdateDay\" | \"birthdateMonth\" | \"birthdateYear\" | "       \
  "\"cellularEID\" | \"cellularIMEI\" | \"dateTime\" | \"flightNumber\" | "            \
  "\"shipmentTrackingNumber\";\n"                                                      \
  "export type Role = \"alert\" | \"alertdialog\" | \"application\" | "                \
  "\"article\" | \"banner\" | \"button\" | \"cell\" | \"checkbox\" | "                 \
  "\"columnheader\" | \"combobox\" | \"complementary\" | \"contentinfo\" | "           \
  "\"definition\" | \"dialog\" | \"directory\" | \"document\" | \"feed\" | "           \
  "\"figure\" | \"form\" | \"grid\" | \"group\" | \"heading\" | \"img\" | \"link\" | " \
  "\"list\" | \"listitem\" | \"log\" | \"main\" | \"marquee\" | \"math\" | \"menu\" "  \
  "| "                                                                                 \
  "\"menubar\" | \"menuitem\" | \"meter\" | \"navigation\" | \"none\" | \"note\" | "   \
  "\"option\" | \"presentation\" | \"progressbar\" | \"radio\" | \"radiogroup\" | "    \
  "\"region\" | \"row\" | \"rowgroup\" | \"rowheader\" | \"scrollbar\" | "             \
  "\"searchbox\" | \"separator\" | \"slider\" | \"spinbutton\" | \"status\" | "        \
  "\"summary\" | \"switch\" | \"tab\" | \"table\" | \"tablist\" | \"tabpanel\" | "     \
  "\"term\" | \"timer\" | \"toolbar\" | \"tooltip\" | \"tree\" | \"treegrid\" | "      \
  "\"treeitem\";\n"                                                                    \
  "export type FontVariant = \"small-caps\" | \"oldstyle-nums\" | "                    \
  "\"lining-nums\" | \"tabular-nums\" | \"common-ligatures\" | "                       \
  "\"no-common-ligatures\" | \"discretionary-ligatures\" | "                           \
  "\"no-discretionary-ligatures\" | \"historical-ligatures\" | "                       \
  "\"no-historical-ligatures\" | \"contextual\" | \"no-contextual\" | "                \
  "\"proportional-nums\" | \"stylistic-one\" | \"stylistic-two\" | "                   \
  "\"stylistic-three\" | \"stylistic-four\" | \"stylistic-five\" | "                   \
  "\"stylistic-six\" | \"stylistic-seven\" | \"stylistic-eight\" | "                   \
  "\"stylistic-nine\" | \"stylistic-ten\" | \"stylistic-eleven\" | "                   \
  "\"stylistic-twelve\" | \"stylistic-thirteen\" | \"stylistic-fourteen\" | "          \
  "\"stylistic-fifteen\" | \"stylistic-sixteen\" | \"stylistic-seventeen\" | "         \
  "\"stylistic-eighteen\" | \"stylistic-nineteen\" | \"stylistic-twenty\";\n"
