#include "services.h"
#include "../json/host.h"
#include "ui/css/color.h"
#include "numeric_text.h"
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

#include "markup.h"

/* "ahead" asks whether the window moves animated views on by itself. "hold:OWNER" stops
 * those of one value until the next picture and answers with the frame time they show.
 */
static int motion_request(ZxRuntime *r, ZxValue request, ZxValue *result) {
  if (request.type != ZX_STRING || request.heap->length < 5 ||
      request.heap->length > 7 ||
      (request.heap->text[0] != 'a' && request.heap->text[0] != 'h')) {
    return 0;
  }
  char *text = zx_to_utf8(r, request);
  int asks = !strcmp(text, "ahead"), holds = !strncmp(text, "hold:", 5);
  if (asks || holds) {
    *result = zx_void();
    if (r->hold_motion) {
      char answer[32] = "1";
      if (holds) {
        ascii_snprintf(answer, sizeof answer, "%.3f", r->hold_motion(atoi(text + 5)));
      }
      *result = zx_utf8(r, answer);
    }
  }
  free(text);
  return asks || holds;
}

static int content_request(ZxRuntime *r, ZxValue request, ZxValue *result) {
  if (motion_request(r, request, result)) {
    return 1;
  }
  if (color_request(r, request, result)) {
    return 1;
  }
  if (request.type == ZX_STRING && request.heap->length >= 5 &&
      request.heap->text[0] == 'h') {
    size_t length;
    char *bytes = zx_to_utf8_bytes(r, request, &length);
    if (length >= 5 && !memcmp(bytes, "html:", 5)) {
      HtmlDocument *doc = html_document_parse(bytes + 5, length - 5);
      free(bytes);
      if (!doc) {
        *result = zx_void();
        return 1;
      }
      ZxValue elements = markup_elements(r, html_document_root(doc), 0);
      html_document_free(doc);
      if (elements.type != ZX_ARRAY) {
        *result = zx_void();
      } else {
        ZiranJsonHostResult encoded = ziran_json_host_write(r, elements);
        if (encoded.error) {
          zx_error("Cannot encode parsed HTML elements: %s", encoded.error);
        }
        *result = encoded.value;
      }
      return 1;
    }
    free(bytes);
  }
  return 0;
}
#ifdef __ANDROID__
#include "pictures_android.h"
#endif

typedef struct {
#ifdef __ANDROID__
  ZxJavaService *java;
  PictureReader *reader;
  Pictures *pictures;
#endif
  const char *window; /* "active" or "background" */
  ZxValue listener;   /* a function that takes each window state */
  ZxRoots root;
} ReactHost;

static ReactHost *react_host(ZxRuntime *r) {
  ReactHost *host = calloc(1, sizeof *host);
  if (!host) {
    zx_error("cannot allocate the React Native service");
  }
  host->window = "active";
  host->listener = zx_void();
  host->root = (ZxRoots){r->roots, &host->listener, 1};
  r->roots = &host->root;
  return host;
}

static void react_window(ZxRuntime *r, void *state, const char *name) {
  ReactHost *host = state;
  if (!strcmp(name, "active")) {
    host->window = "active";
  } else if (!strcmp(name, "background")) {
    host->window = "background";
  }
  if (host->listener.type == ZX_FUNCTION) {
    ZxValue argument = zx_utf8(r, name);
    zx_call(r, host->listener, &argument, 1);
  }
}

/* {windowState: listener} answers with the present state. */
static ZxValue window_request(ZxRuntime *r, void *state, ZxValue request) {
  ReactHost *host = state;
  if (request.type != ZX_OBJECT) {
    return zx_void();
  }
  ZxValue listener = zx_get(r, request, zx_utf8(r, "windowState"));
  if (listener.type != ZX_FUNCTION) {
    return zx_void();
  }
  host->listener = listener;
  return zx_utf8(r, host->window);
}

#ifdef __ANDROID__
static ZxValue react_service(ZxRuntime *r, void *state, ZxValue request) {
  ReactHost *host = state;
  ZxValue result;
  if (content_request(r, request, &result) ||
      pictures_request(host->pictures, request, &result)) {
    return result;
  }
  return zx_java_call(r, host->java, request);
}

static void react_dispose(void *state) {
  ReactHost *host = state;
  JNIEnv *env = NULL;
  (*host->java->vm)->GetEnv(host->java->vm, (void **)&env, JNI_VERSION_1_6);
  (*env)->CallVoidMethod(env, host->reader->reader, host->reader->stop);
  (*env)->ExceptionClear(env);
  pictures_close(host->pictures);
  (*env)->DeleteGlobalRef(env, host->reader->reader);
  free(host->reader);
  zx_java_dispose(host->java);
  free(host);
}

void zx_react_prepare(ZxRuntime *r, void *platform) {
  JNIEnv *env = ((ZxAndroidContext *)platform)->env;
  ReactHost *host = react_host(r);
  host->java = zx_java_window_service(platform, "com/ziran/modules/ReactPlatform");
  host->reader = open_reader(env, host->java);
  char *folder = cache_folder(env, ((ZxAndroidContext *)platform)->application);
  host->pictures = pictures_open(r, host->reader, folder);
  free(folder);
  zx_register_service(r, "react", react_service, host, react_dispose);
  zx_register_service_window(r, "react", react_window);
  zx_register_value_service(r, "react", window_request, host, NULL);
}
#else
#ifdef _WIN32
#include "platform_windows.h"
#else
#include "platform_linux.h"
#endif

#include "pictures_curl.h"

static void dispose_pictures(void *pictures) {
  pictures_close(pictures);
}

static int matches(ZxValue value, const char *name) {
  if (value.type != ZX_STRING || value.heap->length != strlen(name)) {
    return 0;
  }
  for (size_t i = 0; i < value.heap->length; i++) {
    if (value.heap->text[i] != (unsigned char)name[i]) {
      return 0;
    }
  }
  return 1;
}

static ZxValue react_values(ZxRuntime *r, void *state, ZxValue request) {
  if (matches(request, "document")) {
    return zx_call(r, zx_builtin(r, ZX_BUILTIN_DOCUMENT), NULL, 0);
  }
  if (request.type != ZX_OBJECT) {
    return zx_void();
  }
  ZxValue answer = window_request(r, state, request);
  if (answer.type != ZX_VOID) {
    return answer;
  }
  ZxValue reset = zx_get(r, request, zx_utf8(r, "resetForm"));
  if (reset.type != ZX_VOID) {
    return zx_method(r, reset, zx_utf8(r, "reset"), NULL, 0);
  }
  ZxValue form = zx_get(r, request, zx_utf8(r, "form"));
  if (form.type == ZX_VOID) {
    return zx_void();
  }
  ZxValue doc = zx_get(r, form, zx_utf8(r, "ownerDocument"));
  ZxValue window = zx_get(r, doc, zx_utf8(r, "defaultView"));
  ZxValue args[] = {form, zx_get(r, request, zx_utf8(r, "submitter"))};
  return zx_method(r, window, zx_utf8(r, "FormData"), args,
                   args[1].type == ZX_VOID || args[1].type == ZX_NULL ? 1 : 2);
}

static ZxValue react_service(ZxRuntime *r, void *state, ZxValue request) {
  ZxValue result;
  if (content_request(r, request, &result) ||
      pictures_request(state, request, &result)) {
    return result;
  }
  if (!matches(request, "metrics")) {
    ZiranJsonHostResult parsed = ziran_json_host_read(r, request);
    if (parsed.error) {
      return zx_void();
    }
    ZxValue body = parsed.value;
    if (body.type != ZX_OBJECT) {
      return zx_void();
    }
    ZxValue op = zx_get(r, body, zx_utf8(r, "op"));
    if (matches(op, "getColorScheme")) {
      int dark = system_dark();
      return zx_utf8(r, dark < 0 ? "{\"value\":null}"
                        : dark   ? "{\"value\":\"dark\"}"
                                 : "{\"value\":\"light\"}");
    }
    if (matches(op, "isRTL")) {
      return zx_utf8(r,
                     system_right_to_left() ? "{\"value\":true}" : "{\"value\":false}");
    }
    if (matches(op, "doLeftAndRightSwapInRTL")) {
      return zx_utf8(r, "{\"value\":true}");
    }
    if (matches(op, "localeIdentifier")) {
      char name[24], data[48];
      system_language(name, sizeof name);
      snprintf(data, sizeof data, "{\"value\":\"%s\"}", name);
      return zx_utf8(r, data);
    }
    if (matches(op, "safeArea")) {
      /* The desktop viewport is the client area, inside all window decorations. */
      return zx_utf8(r, "{\"value\":{\"paddingTop\":0,\"paddingBottom\":0,"
                        "\"paddingLeft\":0,\"paddingRight\":0}}");
    }
    if (matches(op, "networkState")) {
      int connected = zx_network_connected();
      char data[160];
      snprintf(data, sizeof data,
               "{\"value\":{\"type\":\"%s\",\"isConnected\":%s,"
               "\"isInternetReachable\":%s,\"details\":null}}",
               connected == 0 ? "none" : "unknown",
               connected < 0 ? "null"
               : connected   ? "true"
                             : "false",
               connected == 0 ? "false" : "null");
      return zx_utf8(r, data);
    }
    return zx_void();
  }
  char system[96];
  if (!system_version(system, sizeof system)) {
    return zx_void();
  }
  double width = 0, height = 0, scale = 1;
  if (r->monitor_bounds) {
    ZxValue bounds = r->monitor_bounds(r);
    if (bounds.type == ZX_OBJECT) {
      width = zx_get(r, bounds, zx_utf8(r, "width")).number;
      height = zx_get(r, bounds, zx_utf8(r, "height")).number;
      ZxValue pixels = zx_get(r, bounds, zx_utf8(r, "scale"));
      scale = pixels.type == ZX_NUMBER && pixels.number > 0 ? pixels.number : 1;
    }
  }
  char data[256];
  ascii_snprintf(data, sizeof data,
                 "{%s,\"scale\":%.17g,"
                 "\"fontScale\":1,\"width\":%.0f,\"height\":%.0f}",
                 system, scale, width, height);
  return zx_utf8(r, data);
}

void zx_react_prepare(ZxRuntime *r, void *host) {
  (void)host;
  char *folder = picture_folder();
  Pictures *pictures = pictures_open(r, NULL, folder);
  free(folder);
  zx_register_service(r, "react", react_service, pictures, dispose_pictures);
  zx_register_value_service(r, "react", react_values, react_host(r), free);
  zx_register_service_lifecycle(r, "react", react_window);
}
#endif
