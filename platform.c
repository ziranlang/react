#include "services.h"
#ifdef __ANDROID__
#include "android.h"

static ZxValue react_service(ZxRuntime *r, void *state, ZxValue request) {
  return zx_java_call(r, state, request);
}

void zx_react_prepare(ZxRuntime *r, void *host) {
  zx_register_service(r, "react", react_service,
                      zx_java_window_service(host, "com/ziran/modules/ReactPlatform"),
                      zx_java_dispose);
}
#else
#include <stdio.h>
#include <sys/utsname.h>

static ZxValue react_service(ZxRuntime *r, void *state, ZxValue request) {
  (void)state;
  (void)request;
  struct utsname os;
  if (uname(&os)) {
    return zx_void();
  }
  double width = 0, height = 0;
  if (r->monitor_bounds) {
    ZxValue bounds = r->monitor_bounds(r);
    if (bounds.type == ZX_OBJECT) {
      width = zx_get(r, bounds, zx_utf8(r, "width")).number;
      height = zx_get(r, bounds, zx_utf8(r, "height")).number;
    }
  }
  char data[256];
  snprintf(data, sizeof data,
           "{\"os\":\"linux\",\"version\":\"%.64s\",\"scale\":1,\"fontScale\":1,"
           "\"width\":%.0f,\"height\":%.0f}",
           os.release, width, height);
  return zx_utf8(r, data);
}

void zx_react_prepare(ZxRuntime *r, void *host) {
  (void)host;
  zx_register_service(r, "react", react_service, NULL, NULL);
}
#endif
