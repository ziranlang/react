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

  zx_value prerender = zxv_bind(two, zxv_import("./react.c", "react_static"));
  zxv_export("prerender", prerender);
  zxv_set(api, zxv_string("prerender"), prerender);

  zx_value node = zxv_bind(two, zxv_import("./react.c", "react_static_node"));
  zxv_export("prerenderToNodeStream", node);
  zxv_set(api, zxv_string("prerenderToNodeStream"), node);

  zx_value resume = zxv_bind(three, zxv_import("./react.c", "react_static_resume"));
  zxv_export("resumeAndPrerender", resume);
  zxv_set(api, zxv_string("resumeAndPrerender"), resume);

  zx_value resumeNode =
      zxv_bind(three, zxv_import("./react.c", "react_static_resume_node"));
  zxv_export("resumeAndPrerenderToNodeStream", resumeNode);
  zxv_set(api, zxv_string("resumeAndPrerenderToNodeStream"), resumeNode);

  zx_value version = zxv_call0(zxv_import("./react.c", "react_dom_version"));
  zxv_export("version", version);
  zxv_set(api, zxv_string("version"), version);

  zxv_export("default", api);
}
