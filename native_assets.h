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

static zx_value asset_registry(void) {
  assets = zxv_array();
  return zxv_record("registerAsset", zxv_callback(register_asset), "getAssetByID",
                    zxv_callback(get_asset));
}
