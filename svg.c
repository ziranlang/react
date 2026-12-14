#include "../ui/components.h"

/* Emit vector nodes directly into the ZX scene. */
static zx_value svg_element(zx_value tag, zx_value args) {
  zx_value props = u_at(args, 0), children = u_get(props, "children"),
           attrs = zxv_object(), keys = zxv_keys(props);
  for (size_t i = 0; i < u_length(keys); i++) {
    zx_value key = u_at(keys, i), value = zxv_get(props, key);
    if (u_is(key, "children")) {
      continue;
    }
    if (u_is(key, "strokeWidth")) {
      key = zxv_string("stroke-width");
    }
    if (u_is(key, "strokeLinecap")) {
      key = zxv_string("stroke-linecap");
    }
    if (u_is(key, "strokeLinejoin")) {
      key = zxv_string("stroke-linejoin");
    }
    if (u_is(key, "onPress")) {
      key = zxv_string("onClick");
    }
    if (u_is(key, "points") && zxv_is_array(value)) {
      value = zxv_method1(value, "join", zxv_string(" "));
    }
    zxv_set(attrs, key, value);
  }
  return u_element(tag, attrs,
                   zxv_is_array(children) ? children : u_children(children));
}

static void zx_module_init(void) {
  zxv_type_source(
      "import type {Element} from 'ziran';",
      "export interface SvgProps "
      "{width?:number|string;height?:number|string;viewBox?:string;fill?:string;stroke?"
      ":string;strokeWidth?:number|string;children?:unknown;[name:string]:unknown}",
      "type Shape=(props:SvgProps)=>Element|null;");
  zx_value svg = zxv_bind(svg_element, zxv_string("svg"));
  zxv_export("default", svg, "Shape");
  zxv_export("Svg", svg, "Shape");
  zxv_export("G", zxv_bind(svg_element, zxv_string("g")), "Shape");
  zxv_export("Path", zxv_bind(svg_element, zxv_string("path")), "Shape");
  zxv_export("Rect", zxv_bind(svg_element, zxv_string("rect")), "Shape");
  zxv_export("Circle", zxv_bind(svg_element, zxv_string("circle")), "Shape");
  zxv_export("Ellipse", zxv_bind(svg_element, zxv_string("ellipse")), "Shape");
  zxv_export("Line", zxv_bind(svg_element, zxv_string("line")), "Shape");
  zxv_export("Polyline", zxv_bind(svg_element, zxv_string("polyline")), "Shape");
  zxv_export("Polygon", zxv_bind(svg_element, zxv_string("polygon")), "Shape");
  zxv_export("Text", zxv_bind(svg_element, zxv_string("text")), "Shape");
  zxv_export("TSpan", zxv_bind(svg_element, zxv_string("tspan")), "Shape");
  zxv_export("Defs", zxv_bind(svg_element, zxv_string("defs")), "Shape");
  zxv_export("ClipPath", zxv_bind(svg_element, zxv_string("clipPath")), "Shape");
  zxv_export("LinearGradient", zxv_bind(svg_element, zxv_string("linearGradient")),
             "Shape");
  zxv_export("RadialGradient", zxv_bind(svg_element, zxv_string("radialGradient")),
             "Shape");
  zxv_export("Stop", zxv_bind(svg_element, zxv_string("stop")), "Shape");
  zxv_export("Use", zxv_bind(svg_element, zxv_string("use")), "Shape");
  zxv_export("Symbol", zxv_bind(svg_element, zxv_string("symbol")), "Shape");
  zxv_export("Image", zxv_bind(svg_element, zxv_string("image")), "Shape");
  zxv_export("Mask", zxv_bind(svg_element, zxv_string("mask")), "Shape");
}
