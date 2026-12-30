/* Packager asset IDs are one-based and local to the loaded module. */
static zx_value assets;

static zx_value register_asset(zx_value asset) {
  u_push(assets, asset);
  return zxv_number(u_length(assets));
}

static zx_value get_asset(zx_value id) {
  double index = u_value_number(id);
  if (!zxv_is_number(id) || !(index >= 1 && index <= u_length(assets)) ||
      floor(index) != index) {
    return zxv_undefined();
  }
  return u_at(assets, (size_t)index - 1);
}

/* An imported file is a resource of the app. React Native code passes assets on
 * as a URI, so each resource gets a name that leads back to it. */
static zx_value resources;

/* The name that Android's resources give a file: its folders and its own name in small
 * letters, without the folder that all assets are in. */
static zx_value asset_name(zx_value asset) {
  zx_value folder = u_get(asset, "httpServerLocation"),
           path = zxv_is_string(folder) ? folder : zxv_string(""),
           name = zxv_string("");
  path = zxv_concat(path, zxv_concat(zxv_string("/"), u_get(asset, "name")));
  path = zxv_method0(path, "toLowerCase");
  zx_value parts = zxv_method1(path, "split", zxv_string("/"));
  int first = 1;
  for (size_t i = 0; i < u_length(parts); i++) {
    zx_value part = u_at(parts, i);
    if (u_is(part, "") || (first && u_is(part, "assets"))) {
      first = first && u_is(part, "");
      continue;
    }
    first = 0;
    name = u_is(name, "") ? part : zxv_concat(name, zxv_concat(zxv_string("_"), part));
  }
  return name;
}

/* Describe a registered asset with the scale that suits this screen. */
static zx_value packager_asset(zx_value asset) {
  if (u_is_undefined(asset)) {
    return zxv_null();
  }
  zx_value result = zxv_object(), scales = u_get(asset, "scales"),
           resolver = u_get(asset, "resolver");
  if (!is_nothing(resolver) && !u_is(resolver, "android") &&
      !u_is(resolver, "generic")) {
    zx_value text = zxv_string("Don't know how to get asset via provided resolver: ");
    text =
        zxv_concat(zxv_concat(text, zxv_to_string(resolver)), zxv_string("\nAsset: "));
    zxv_throw(zxv_error(zxv_concat(text, zxv_json_stringify(asset))));
    return zxv_undefined();
  }
  merge(result, asset);
  double picked = 1;
  for (size_t i = 0; i < u_length(scales); i++) {
    picked = u_at_number(scales, i);
    if (picked >= scale()) {
      break;
    }
  }
  u_number(result, "scale", picked);
  u_set(result, "uri", asset_name(asset));
  return result;
}

/* The compiler numbers the files that an app declares as numbers from here. */
static zx_value numbered_resource(zx_value source) {
  const double first = 1073741824;
  return zxv_is_number(source) && u_value_number(source) >= first
             ? zxv_record("__ziranResource", zxv_number(u_value_number(source) - first))
             : source;
}

static zx_value resolve_asset(zx_value source) {
  source = numbered_resource(source);
  if (zxv_is_number(source)) {
    return packager_asset(get_asset(source));
  }
  zx_value index =
      u_is_object(source) ? u_get(source, "__ziranResource") : zxv_undefined();
  if (!zxv_is_number(index)) {
    return source;
  }
  zx_value uri = zxv_concat(zxv_string("resource_"), zxv_to_string(index));
  zxv_set(resources, uri, source);
  return zxv_record("__packager_asset", zxv_boolean(1), "uri", uri, "scale",
                    zxv_number(1));
}

/* The resource that URI names, or undefined for any other address. */
zx_value react_resource(zx_value uri) {
  return zxv_is_string(uri) ? zxv_get(resources, uri) : zxv_undefined();
}

static zx_value asset_registry(void) {
  assets = zxv_array();
  resources = zxv_object();
  return zxv_record("registerAsset", zxv_callback(register_asset), "getAssetByID",
                    zxv_callback(get_asset));
}
