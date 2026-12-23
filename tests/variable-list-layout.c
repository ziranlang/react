#include "../../ui/components.h"
#include "../native_list_layout.h"

static zx_value supplied(zx_value data, zx_value index) {
  (void)index;
  return data;
}

static double frame_length(zx_value frame) {
  zx_value props = zxv_record("getItemLayout", zxv_callback(supplied));
  return u_num(list_frame(props, frame, 0), "length");
}

static void zx_module_init(void) {
  zxv_export("frameLength", zxv_callback(frame_length));
}
