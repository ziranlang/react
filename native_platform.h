/* The host reports device metrics. Viewport sizes already use logical units. */
static zx_value native_modules;

/* React Native's own code asks the modules of the phone. A program can replace what is
 * in there, so the same way is taken here. */
static zx_value ask_module(const char *module, const char *name, zx_value args) {
  zx_value ask = u_get(u_get(native_modules, module), name);
  return u_is_function(ask) ? zxv_call(ask, args) : zxv_undefined();
}

static zx_value rn_version(void);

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
                    zxv_bind(select_platform, os), "constants",
                    zxv_record("Version", u_get(info, "version"), "isTesting",
                               zxv_boolean(0), "isDisableAnimations", zxv_boolean(0),
                               "reactNativeVersion", rn_version()),
                    "isTesting", zxv_boolean(0), "isDisableAnimations", zxv_boolean(0),
                    "isTV", zxv_boolean(0));
}

static zx_value fixed_dimensions;

static zx_value measured(zx_value name) {
  zx_value info = system_info();
  zx_value size = info;
  if (u_is(name, "window")) {
    /* Modules may read window dimensions before the first ZX view mounts. */
    size = u_is_object(u_get(info, "window")) ? u_get(info, "window") : zxv_viewport();
  }
  if (!u_is(name, "window") && !u_is(name, "screen")) {
    zxv_throw(zxv_error(
        zxv_concat(zxv_string("No dimension set for key "), zxv_to_string(name))));
  }
  return zxv_record("width", u_get(size, "width"), "height", u_get(size, "height"),
                    "scale", u_get(info, "scale"), "fontScale",
                    u_get(info, "fontScale"));
}

static zx_value dimensions(zx_value name) {
  zx_value fixed = fixed_dimensions, size = measured(name);
  if (!u_is_object(fixed)) {
    return size;
  }
  zx_value host = zxv_record("window", measured(zxv_string("window")), "screen",
                             measured(zxv_string("screen")));
  if (!zxv_equal(zxv_json_stringify(host), u_get(fixed, "host"))) {
    fixed_dimensions = zxv_undefined();
    return size;
  }
  return zxv_get(fixed, name);
}

static zx_value window_size(void) {
  return dimensions(zxv_string("window"));
}

static double scale(void) {
  return u_num(window_size(), "scale");
}

/* What stays while the program runs, for Android restarts it for a new font size. A
 * question to Java for every text would cost more than drawing the text. */
static double fixed_info(const char *name, double *known) {
  if (*known == 0) {
    *known = u_num(system_info(), name);
  }
  return *known;
}

static double font_scale(void) {
  if (u_is_object(fixed_dimensions)) {
    return u_num(window_size(), "fontScale");
  }
  static double known;
  return fixed_info("fontScale", &known);
}

static double pixel_density(void) {
  static double known;
  return zxv_truth(android_host) ? fixed_info("scale", &known) : 0;
}

static double system_version(void) {
  static double known;
  return fixed_info("version", &known);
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
    zx_value message = zxv_concat(
        zxv_string("TurboModuleRegistry.getEnforcing(...): '"),
        zxv_concat(name,
                   zxv_string("' could not be found. Verify that a module by this "
                              "name is registered in the native binary.")));
    zxv_throw(zxv_error(message));
  }
  return entry;
}

static zx_value registry(void) {
  return zxv_record("get", zxv_callback(lookup), "getEnforcing",
                    zxv_callback(require_module));
}
