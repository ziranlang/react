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
      "export interface SvgProps { width?: number | string; height?: number | "
      "string; viewBox?: string; fill?: string; stroke?: string; strokeWidth?: "
      "number | string; children?: any; [name: string]: any; }\n"
      "export declare const Svg: (props: SvgProps) => any;\n"
      "export declare const G: (props: SvgProps) => any;\n"
      "export declare const Path: (props: SvgProps) => any;\n"
      "export declare const Rect: (props: SvgProps) => any;\n"
      "export declare const Circle: (props: SvgProps) => any;\n"
      "export declare const Ellipse: (props: SvgProps) => any;\n"
      "export declare const Line: (props: SvgProps) => any;\n"
      "export declare const Polyline: (props: SvgProps) => any;\n"
      "export declare const Polygon: (props: SvgProps) => any;\n"
      "export declare const Text: (props: SvgProps) => any;\n"
      "export declare const TSpan: (props: SvgProps) => any;\n"
      "export declare const Defs: (props: SvgProps) => any;\n"
      "export declare const ClipPath: (props: SvgProps) => any;\n"
      "export declare const LinearGradient: (props: SvgProps) => any;\n"
      "export declare const RadialGradient: (props: SvgProps) => any;\n"
      "export declare const Stop: (props: SvgProps) => any;\n"
      "export declare const Use: (props: SvgProps) => any;\n"
      "export declare const Symbol: (props: SvgProps) => any;\n"
      "export declare const Image: (props: SvgProps) => any;\n"
      "export declare const Mask: (props: SvgProps) => any;\n");
  zx_value svg = zxv_bind(svg_element, zxv_string("svg"));
  zxv_export("default", svg);
  zxv_export("Svg", svg);
  zxv_export("G", zxv_bind(svg_element, zxv_string("g")));
  zxv_export("Path", zxv_bind(svg_element, zxv_string("path")));
  zxv_export("Rect", zxv_bind(svg_element, zxv_string("rect")));
  zxv_export("Circle", zxv_bind(svg_element, zxv_string("circle")));
  zxv_export("Ellipse", zxv_bind(svg_element, zxv_string("ellipse")));
  zxv_export("Line", zxv_bind(svg_element, zxv_string("line")));
  zxv_export("Polyline", zxv_bind(svg_element, zxv_string("polyline")));
  zxv_export("Polygon", zxv_bind(svg_element, zxv_string("polygon")));
  zxv_export("Text", zxv_bind(svg_element, zxv_string("text")));
  zxv_export("TSpan", zxv_bind(svg_element, zxv_string("tspan")));
  zxv_export("Defs", zxv_bind(svg_element, zxv_string("defs")));
  zxv_export("ClipPath", zxv_bind(svg_element, zxv_string("clipPath")));
  zxv_export("LinearGradient", zxv_bind(svg_element, zxv_string("linearGradient")));
  zxv_export("RadialGradient", zxv_bind(svg_element, zxv_string("radialGradient")));
  zxv_export("Stop", zxv_bind(svg_element, zxv_string("stop")));
  zxv_export("Use", zxv_bind(svg_element, zxv_string("use")));
  zxv_export("Symbol", zxv_bind(svg_element, zxv_string("symbol")));
  zxv_export("Image", zxv_bind(svg_element, zxv_string("image")));
  zxv_export("Mask", zxv_bind(svg_element, zxv_string("mask")));
}
