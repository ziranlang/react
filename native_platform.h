/* The host reports device metrics. Viewport sizes already use logical units. */
static zx_value native_modules;

static zx_value system_info(void) {
  zx_value reply = zxv_call1(zxv_service("react"), zxv_string("metrics"));
  if (zxv_is_string(reply)) {
    zx_value result = zxv_json_parse_safe(reply);
    if (zxv_truth(u_get(result, "ok"))) {
      return u_get(result, "value");
    }
  }
  zxv_throw(zxv_error(zxv_string("Device metrics are unavailable")));
  return zxv_undefined();
}

static zx_value select_platform(zx_value os, zx_value args) {
  zx_value values = u_at(args, 0);
  zx_value result = zxv_get(values, os);
  if (u_is_undefined(result) && !u_is(os, "web")) {
    result = u_get(values, "native");
  }
  return u_is_undefined(result) ? u_get(values, "default") : result;
}

static zx_value platform(void) {
  native_modules = zxv_object();
  zx_value info = system_info(), os = u_get(info, "os");
  return zxv_record("OS", os, "Version", u_get(info, "version"), "select",
                    zxv_bind(select_platform, os), "isTV", zxv_boolean(0));
}

static zx_value dimensions(zx_value name) {
  zx_value info = system_info();
  zx_value size = info;
  if (u_is(name, "window")) {
    /* Modules may read window dimensions before the first ZX view mounts. */
    size = u_is_object(u_get(info, "window")) ? u_get(info, "window") : zxv_viewport();
  }
  if (!u_is(name, "window") && !u_is(name, "screen")) {
    zxv_throw(zxv_error(zxv_string("Unknown display")));
  }
  return zxv_record("width", u_get(size, "width"), "height", u_get(size, "height"),
                    "scale", u_get(info, "scale"), "fontScale",
                    u_get(info, "fontScale"));
}

static zx_value window_size(void) {
  return dimensions(zxv_string("window"));
}

static double scale(void) {
  return u_num(system_info(), "scale");
}

static double font_scale(void) {
  return u_num(system_info(), "fontScale");
}

static double physical_size(double size) {
  return floor(size * scale() + 0.5);
}

static double round_size(double size) {
  double density = scale();
  return floor(size * density + 0.5) / density;
}

static void start_detecting(void) {
}

static zx_value pixel_ratio(void) {
  return zxv_record(
      "get", zxv_callback(scale), "getFontScale", zxv_callback(font_scale),
      "getPixelSizeForLayoutSize", zxv_callback(physical_size), "roundToNearestPixel",
      zxv_callback(round_size), "startDetecting", zxv_callback(start_detecting));
}

static zx_value lookup(zx_value name) {
  zx_value entry = zxv_get(native_modules, name);
  return u_is_undefined(entry) ? zxv_null() : entry;
}

static zx_value require_module(zx_value name) {
  zx_value entry = lookup(name);
  if (u_is_null(entry)) {
    zxv_throw(zxv_error(zxv_concat(zxv_string("Missing native module: "), name)));
  }
  return entry;
}

static zx_value registry(void) {
  return zxv_record("get", zxv_callback(lookup), "getEnforcing",
                    zxv_callback(require_module));
}
