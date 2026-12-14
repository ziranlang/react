#include "services.h"
#include "ui/css/color.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Share the renderer's CSS parser for native color normalization. Android
 * system resources are resolved by the window service, separately. */
static int color_request(ZxRuntime *r, ZxValue request, ZxValue *result) {
  if (request.type != ZX_STRING || request.heap->length < 6 ||
      request.heap->text[0] != 'c') {
    return 0;
  }
  char *text = zx_to_utf8(r, request);
  int matches = !strncmp(text, "color:", 6);
  if (matches) {
    unsigned rgb, alpha;
    *result = zx_void();
    if (css_color(text + 6, NULL, NULL, &rgb, &alpha)) {
      char packed[16];
      snprintf(packed, sizeof packed, "%u", (rgb << 8) | alpha);
      *result = zx_utf8(r, packed);
    }
  }
  free(text);
  return matches;
}
#ifdef __ANDROID__
#include "android.h"
#include "markup.h"

static ZxValue react_service(ZxRuntime *r, void *state, ZxValue request) {
  ZxValue color;
  if (color_request(r, request, &color)) {
    return color;
  }
  if (request.type == ZX_STRING && request.heap->length >= 5 &&
      request.heap->text[0] == 'h') {
    size_t length;
    char *bytes = zx_to_utf8_bytes(r, request, &length);
    if (length >= 5 && !memcmp(bytes, "html:", 5)) {
      HtmlDocument *doc = html_document_parse(bytes + 5, length - 5);
      free(bytes);
      if (!doc) {
        return zx_void();
      }
      ZxValue result = markup_elements(r, html_document_root(doc), 0);
      html_document_free(doc);
      return result.type == ZX_ARRAY ? zx_json_stringify(r, result) : zx_void();
    }
    free(bytes);
  }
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
  ZxValue color;
  if (color_request(r, request, &color)) {
    return color;
  }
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
