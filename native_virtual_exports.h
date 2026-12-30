read_context = zxv_import("./react.c", "react_read_context");
begin_transition = zxv_import("./react.c", "react_start_transition");
scroll_context = zxv_call1(make_context, zxv_null());
u_set(scroll_context, "observe", zxv_callback(share_scroll));
text_context = zxv_call1(make_context, zxv_boolean(0));
u_set(text_context, "observe", zxv_callback(share_text));
place_context = zxv_call1(make_context, zxv_null());
u_set(place_context, "observe", zxv_callback(share_place));
virtual_scroll = zxv_call1(wrap_component, zxv_callback(shared_scroll));
virtual_component = zxv_call1(wrap_component, zxv_callback(virtual_view));
virtual_spacer = zxv_call1(wrap_component, zxv_callback(spacer_component));
zxv_export("unstable_NativeView", plain_view);
zxv_export("unstable_NativeText", plain_text);
zxv_export("unstable_TextAncestorContext", text_context);
zxv_export("unstable_VirtualView", virtual_component);
zxv_export("unstable_VirtualArray", zxv_callback(virtual_array));
zxv_export("unstable_createVirtualCollectionView", zxv_callback(create_collection));
zxv_export("unstable_VirtualColumn",
           create_collection(zxv_callback(line_layout), line_generator(0)));
zxv_export("unstable_VirtualColumnGenerator", line_generator(0));
zxv_export("unstable_VirtualRow",
           create_collection(zxv_callback(line_layout), line_generator(1)));
zxv_export("unstable_getScrollParent", zxv_callback(scroll_parent));
zxv_export("unstable_DEFAULT_INITIAL_NUM_TO_RENDER", zxv_number(virtual_initial));
zxv_export("experimental_LayoutConformance", zxv_callback(layout_conformance));
