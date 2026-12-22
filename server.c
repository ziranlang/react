#include <ziran_value.h>

/* Options are optional in every entry point; C functions have a fixed count. */
static zx_value two(zx_value callback, zx_value args) {
  return zxv_call2(callback, zxv_get(args, zxv_number(0)),
                   zxv_get(args, zxv_number(1)));
}

static zx_value three(zx_value callback, zx_value args) {
  return zxv_call3(callback, zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)),
                   zxv_get(args, zxv_number(2)));
}

static void zx_module_init(void) {
  zx_value api = zxv_object();

  zx_value toString = zxv_bind(two, zxv_import("./react.c", "react_server_string"));
  zxv_export("renderToString", toString);
  zxv_set(api, zxv_string("renderToString"), toString);

  zx_value markup = zxv_bind(two, zxv_import("./react.c", "react_server_markup"));
  zxv_export("renderToStaticMarkup", markup);
  zxv_set(api, zxv_string("renderToStaticMarkup"), markup);

  zx_value pipe = zxv_bind(two, zxv_import("./react.c", "react_server_pipe"));
  zxv_export("renderToPipeableStream", pipe);
  zxv_set(api, zxv_string("renderToPipeableStream"), pipe);

  zx_value stream = zxv_bind(two, zxv_import("./react.c", "react_server_stream"));
  zxv_export("renderToReadableStream", stream);
  zxv_set(api, zxv_string("renderToReadableStream"), stream);

  zx_value resume = zxv_bind(three, zxv_import("./react.c", "react_server_resume"));
  zxv_export("resume", resume);
  zxv_set(api, zxv_string("resume"), resume);

  zx_value resumePipe =
      zxv_bind(three, zxv_import("./react.c", "react_server_resume_pipe"));
  zxv_export("resumeToPipeableStream", resumePipe);
  zxv_set(api, zxv_string("resumeToPipeableStream"), resumePipe);

  zx_value version = zxv_call0(zxv_import("./react.c", "react_dom_version"));
  zxv_export("version", version);
  zxv_set(api, zxv_string("version"), version);

  zxv_export("default", api);
}
