#include "../../ui/components.h"
#include "../native_list_layout.h"

static int calls;

static zx_value alternating(zx_value data, zx_value index) {
  (void)data;
  calls++;
  double i = zxv_as_number(index);
  return zxv_record("offset", zxv_number(floor(i / 2) * 100 + fmod(i, 2) * 20),
                    "length", zxv_number(fmod(i, 2) ? 80 : 20));
}

static void expect(double actual, double wanted) {
  if (actual != wanted) {
    zxv_throw(zxv_error(zxv_string("Incorrect variable list boundary")));
  }
}

static double probe(void) {
  zx_value props = zxv_record("getItemLayout", zxv_callback(alternating));
  zx_value data = zxv_undefined();
  expect(list_extent(props, data, 5000), 250000);
  expect(list_extent(props, data, 0), 0);
  for (int i = 0; i < 5000; i += 7) {
    double offset = floor(i / 2) * 100 + (i % 2) * 20;
    double length = i % 2 ? 80 : 20;
    calls = 0;
    expect(list_boundary(props, data, 5000, offset, 1), i);
    expect(list_boundary(props, data, 5000, offset + length, 0), i + 1);
    expect(list_boundary(props, data, 5000, offset + length / 2, 1), i);
    if (calls > 42) {
      zxv_throw(zxv_error(zxv_string("Variable list lookup must remain logarithmic")));
    }
  }
  expect(list_boundary(props, data, 5000, 250000, 1), 5000);
  expect(list_boundary(props, data, 5000, 0, 0), 0);
  return 43;
}

static zx_value supplied(zx_value data, zx_value index) {
  (void)index;
  return data;
}

static double frame_length(zx_value frame) {
  zx_value props = zxv_record("getItemLayout", zxv_callback(supplied));
  return u_num(list_frame(props, frame, 0), "length");
}

static void zx_module_init(void) {
  zxv_export("probe", zxv_callback(probe));
  zxv_export("frameLength", zxv_callback(frame_length));
}
