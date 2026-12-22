static unsigned image_request;

static zx_value image_dimensions(zx_value callbacks, zx_value size) {
  return zxv_call2(u_at(callbacks, 0), u_get(size, "width"), u_get(size, "height"));
}

static zx_value image_loaded(zx_value callbacks, zx_value data) {
  return zxv_call1(u_at(callbacks, 0), data);
}

static zx_value image_failed(zx_value callbacks, zx_value error) {
  zx_value callback = u_at(callbacks, 1);
  if (!u_is_function(callback)) {
    zxv_throw(error);
  }
  return zxv_call1(callback, error);
}

static zx_value image_failed_text(zx_value callbacks, zx_value error) {
  return zxv_call1(u_at(callbacks, 1), u_get(error, "message"));
}

static zx_value image_size(zx_value with_headers, zx_value args) {
  int headers = zxv_truth(with_headers);
  zx_value success = u_at(args, headers ? 2 : 1), failure = u_at(args, headers ? 3 : 2);
  zx_value promise = host_async(zxv_string("imageSize"),
                                headers ? zxv_list(u_at(args, 0), u_at(args, 1))
                                        : zxv_list(u_at(args, 0)));
  if (!u_is_function(success)) {
    return promise;
  }
  zxv_awaitable_react(promise, zxv_callback(image_dimensions),
                      zxv_callback(image_failed), zxv_list(success, failure));
  return zxv_undefined();
}

static zx_value image_prefetch(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value uri = u_at(args, 0), callback = u_at(args, 1);
  zx_value id = zxv_number(++image_request);
  zx_value promise = host_async(zxv_string("imagePrefetch"), zxv_list(uri, id));
  if (u_is_function(callback)) {
    zxv_call1(callback, id);
  }
  return promise;
}

static zx_value image_base64(zx_value uri, zx_value success, zx_value failure) {
  zxv_awaitable_react(host_async(zxv_string("imageBase64"), zxv_list(uri)),
                      zxv_callback(image_loaded), zxv_callback(image_failed_text),
                      zxv_list(success, failure));
  return zxv_undefined();
}

static zx_value image_static(void) {
  zx_value api = register_view("RCTImageView", zxv_callback(image));
  u_set(api, "resolveAssetSource", zxv_callback(resolve_asset));
  u_set(api, "getSize", zxv_bind(image_size, zxv_boolean(0)));
  u_set(api, "getSizeWithHeaders", zxv_bind(image_size, zxv_boolean(1)));
  u_set(api, "prefetch", zxv_bind(image_prefetch, zxv_null()));
  u_set(api, "abortPrefetch", host_method("imageAbort"));
  u_set(api, "queryCache", async_method("imageCache"));
  return api;
}

static void install_images(void) {
  u_set(native_modules, "ImageLoader",
        zxv_record(
            "getConstants", constants(zxv_object()), "getSize",
            async_method("imageSize"), "getSizeWithHeaders", async_method("imageSize"),
            "prefetchImage", async_method("imagePrefetch"), "abortRequest",
            host_method("imageAbort"), "queryCache", async_method("imageCache")));
  u_set(native_modules, "ImageStoreManager",
        zxv_record("getConstants", constants(zxv_object()), "getBase64ForTag",
                   zxv_callback(image_base64)));
  u_set(native_modules, "FrescoModule",
        zxv_record("clearSensitiveData", host_method("imageClear")));
}
