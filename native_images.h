/* Pictures by address. The host loads them and keeps them; a component asks for the
 * number of one, which stands for its picture until the component lets go of it. */
static zx_value picture_watchers, picture_requests;
static unsigned image_request;

static zx_value picture_host(const char *op, zx_value args) {
  zx_value answer =
      host_answer(zxv_json_stringify(zxv_record("op", zxv_string(op), "args", args)));
  return u_is_undefined(answer)
             ? answer
             : u_get(u_get(zxv_json_parse_safe(answer), "value"), "value");
}

static void picture_forget(zx_value watcher) {
  zx_value keep = zxv_array();
  for (size_t i = 0; i < u_length(picture_watchers); i++) {
    if (!zxv_equal(u_at(picture_watchers, i), watcher)) {
      u_push(keep, u_at(picture_watchers, i));
    }
  }
  picture_watchers = keep;
}

static void picture_close(zx_value watcher) {
  zx_value id = u_get(watcher, "id");
  if (zxv_is_number(id)) {
    u_set(watcher, "id", zxv_undefined());
    picture_host("pictureClose", zxv_list(id));
  }
}

static int picture_ended(zx_value news) {
  return !u_is_undefined(u_get(news, "error")) || zxv_is_number(u_get(news, "width"));
}

/* The host knows how far each picture is. Nothing asks it while none is on its way. */
static zx_value picture_poll(zx_value state, zx_value ignored) {
  (void)state;
  (void)ignored;
  zx_value ids = zxv_array(), waiting = picture_watchers;
  for (size_t i = 0; i < u_length(waiting); i++) {
    u_push(ids, u_get(u_at(waiting, i), "id"));
  }
  zx_value news = u_length(ids) ? picture_host("pictureNews", zxv_list(ids)) : ids;
  for (size_t i = 0; i < u_length(news); i++) {
    zx_value entry = u_at(news, i), id = u_get(entry, "id");
    for (size_t j = 0; j < u_length(waiting); j++) {
      zx_value watcher = u_at(waiting, j);
      if (zxv_equal(u_get(watcher, "id"), id)) {
        if (picture_ended(entry)) {
          picture_forget(watcher);
        }
        zxv_call1(u_get(watcher, "told"), entry);
      }
    }
  }
  if (u_length(picture_watchers)) {
    after_delay(30, picture_poll, zxv_null());
  }
  return zxv_undefined();
}

/* Asks for the picture at URI and returns its number and how far it is. */
static zx_value picture_ask(zx_value uri, zx_value headers, zx_value cache) {
  zx_value news = picture_host("pictureOpen", zxv_list(uri, headers, cache));
  return u_is_object(news)
             ? news
             : zxv_record("error", zxv_string("Platform service unavailable: pictures "
                                              "by address"));
}

/* TOLD hears of the progress of picture ID and of its end, at once if NEWS tells it. */
static zx_value picture_watch(zx_value id, zx_value news, zx_value told) {
  zx_value watcher = zxv_record("told", told, "id", id);
  if (picture_ended(news)) {
    zxv_call1(told, news);
  } else {
    if (!u_length(picture_watchers)) {
      after_delay(30, picture_poll, zxv_null());
    }
    u_push(picture_watchers, watcher);
  }
  return watcher;
}

static zx_value picture_open(zx_value uri, zx_value headers, zx_value cache,
                             zx_value told) {
  zx_value news = picture_ask(uri, headers, cache);
  return picture_watch(u_get(news, "id"), news, told);
}

static zx_value resource_size(zx_value resource) {
  zx_value file = u_get(resource, "__ziranResource");
  return zxv_is_number(file) ? picture_host("pictureSize", zxv_list(file))
                             : zxv_undefined();
}

/* The Image component. It asks for its picture while it is rendered and gives the
 * picture's number to the window, which draws it as soon as it is there. Only what must
 * change with the picture, such as a default source, takes a second render. */

/* Whether the window lets a late picture appear by itself. Otherwise CSS does. */
#ifdef _WIN32
enum { WINDOW_FADES = 0 };
#else
enum { WINDOW_FADES = 1 };
#endif

static zx_value image_layout, image_ref, image_expected;
static double image_swept;

/* A program may render an image and never mount it. Its picture goes a while later. */
static void image_expect(zx_value loader) {
  enum { SWEEP = 1000, LOST = 5000 };

  double now = zxv_now();
  if (now - image_swept > SWEEP) {
    zx_value keep = zxv_array();
    for (size_t i = 0; i < u_length(image_expected); i++) {
      zx_value other = u_at(image_expected, i);
      if (zxv_truth(u_get(other, "mounted"))) {
        continue;
      }
      if (now - u_num(other, "time") > LOST) {
        picture_close(other);
        u_set(other, "news", zxv_undefined());
      } else {
        u_push(keep, other);
      }
    }
    image_expected = keep;
    image_swept = now;
  }
  u_number(loader, "time", now);
  u_push(image_expected, loader);
}

static void image_ask_for(zx_value loader) {
  zx_value source = u_get(loader, "source"),
           news = picture_ask(u_get(loader, "uri"), u_get(source, "headers"),
                              u_get(source, "cache"));
  u_set(loader, "id", u_get(news, "id"));
  u_set(loader, "news", news);
}

static void tell_image(zx_value loader, const char *name, zx_value event) {
  zx_value handler = u_get(u_get(u_get(loader, "props"), "current"), name);
  if (u_is_function(handler)) {
    zx_value told = target_event(zxv_string(name), event, EVENT_DIRECT),
             view = u_get(loader, "view");
    event_views(told, view, view);
    zxv_call1(handler, told);
  }
}

static void image_done(zx_value loader, zx_value size) {
  tell_image(loader, "onLoad",
             zxv_record("source", zxv_record("uri", u_get(loader, "uri"), "width",
                                             u_get(size, "width"), "height",
                                             u_get(size, "height"))));
  tell_image(loader, "onLoadEnd", zxv_object());
}

static zx_value image_told(zx_value loader, zx_value args) {
  zx_value news = u_at(args, 0), error = u_get(news, "error");
  if (!picture_ended(news)) {
    zx_value total = u_get(news, "total");
    if (u_value_number(total) > 0) {
      tell_image(loader, "onProgress",
                 zxv_record("loaded", u_get(news, "loaded"), "total", total));
    }
    return zxv_undefined();
  }
  if (!zxv_truth(u_get(loader, "shown"))) {
    zxv_call1(u_get(loader, "show"),
              zxv_record("key", u_get(loader, "key"), "id", u_get(news, "id"), "error",
                         error, "quick", u_get(loader, "quick")));
  } else {
    zxv_call0(react_paint);
  }
  if (u_is_undefined(error)) {
    image_done(loader, news);
  } else {
    /* As on Android, where onLoadEnd only comes after a picture. */
    tell_image(loader, "onError", zxv_record("error", error));
  }
  return zxv_undefined();
}

static zx_value image_leaves(zx_value watcher, zx_value ignored) {
  (void)ignored;
  picture_forget(watcher);
  picture_close(watcher);
  return zxv_undefined();
}

static zx_value image_begins(zx_value loader, zx_value ignored) {
  (void)ignored;
  tell_image(loader, "onLoadStart", zxv_object());
  zx_value resource = u_get(loader, "resource");
  if (u_is_object(resource)) {
    zx_value size = resource_size(resource);
    image_done(loader, u_is_object(size) ? size : zxv_object());
    return zxv_undefined();
  }
  zx_value news = u_get(loader, "news");
  u_set(loader, "mounted", zxv_boolean(1));
  if (u_is_undefined(news)) {
    /* It was unmounted before, so the number in the window is no longer its own. */
    image_ask_for(loader);
    u_set(loader, "shown", zxv_boolean(0));
    news = u_get(loader, "news");
    u_set(loader, "quick", zxv_boolean(picture_ended(news)));
  } else if (!picture_ended(news)) {
    news = picture_host("pictureNow", zxv_list(u_get(loader, "id")));
  }
  u_set(loader, "news", zxv_undefined());
  return zxv_bind(image_leaves, picture_watch(u_get(loader, "id"), news,
                                              zxv_bind(image_told, loader)));
}

/* An image whose program waits for it, or that comes from an address. */
static zx_value loading_image(zx_value props) {
  zx_value source = image_source(props), uri = u_get(source, "uri"),
           resource = image_resource(source), key = zxv_undefined(),
           latest = zxv_call1(image_ref, zxv_null()),
           hook = zxv_call1(state_hook, zxv_null()), state = u_at(hook, 0);
  int own = u_is_object(resource);
  key = own ? zxv_json_stringify(resource)
            : zxv_json_stringify(
                  zxv_list(uri, u_get(source, "headers"), u_get(source, "cache")));
  u_set(latest, "current", props);
  zx_value inner = zxv_object(), shown = resource, loader = u_get(latest, "loader");
  merge(inner, props);
  if (!u_is_object(loader) || !zxv_equal(u_get(loader, "key"), key)) {
    loader = zxv_record("props", latest, "source", source, "uri", uri, "resource",
                        resource, "key", key, "show", u_at(hook, 1));
    u_set(latest, "loader", loader);
    if (!own) {
      image_ask_for(loader);
      image_expect(loader);
    }
  }
  zxv_call2(image_layout, zxv_bind(image_begins, loader), zxv_list(key));
  if (!own) {
    zx_value news = u_get(loader, "news");
    double fades = image_fade(props, zxv_undefined());
    int told = u_is_object(state) && zxv_equal(u_get(state, "key"), key),
        loaded = told && u_is_undefined(u_get(state, "error"));
    zx_value until =
        u_is_object(state) ? zxv_undefined() : u_read(props, "loadingIndicatorSource");
    if (!u_is_object(until) && !zxv_is_number(until)) {
      until = u_read(props, "defaultSource");
    }
    until = image_resource(numbered_resource(until));
    if (u_is_undefined(u_get(loader, "shown"))) {
      int there = picture_ended(news) && u_is_undefined(u_get(news, "error"));
      u_set(loader, "quick", zxv_boolean(there));
      u_set(loader, "shown",
            zxv_boolean(there || (!picture_ended(news) && !u_is_object(until) &&
                                  (WINDOW_FADES || !fades))));
    }
    shown = loaded ? zxv_record("__ziranImage", u_get(state, "id"))
            : zxv_truth(u_get(loader, "shown"))
                ? zxv_record("__ziranImage", u_get(loader, "id"))
                : until;
    if (loaded && fades && !zxv_truth(u_get(state, "quick"))) {
      u_set(inner, "fades", zxv_number(fades));
    }
  }
  u_set(inner, "shown", u_is_object(shown) ? shown : zxv_null());
  zx_value node = image(inner);
  u_set(loader, "view", u_get(node, "props"));
  return node;
}

/* The functions of Image */

static zx_value image_answered(zx_value request, zx_value args) {
  zx_value news = u_at(args, 0), error = u_get(news, "error"),
           result = u_get(request, "result"), kind = u_get(request, "kind"),
           number = u_get(request, "number");
  if (!picture_ended(news)) {
    return zxv_undefined();
  }
  if (!u_is_undefined(number)) {
    zxv_set(picture_requests, zxv_to_string(number), zxv_undefined());
  }
  if (!u_is_undefined(error)) {
    zxv_awaitable_settle(result, zxv_error(error), 1);
  } else {
    zx_value id = zxv_list(u_get(news, "id"));
    zxv_awaitable_settle(
        result,
        u_is(kind, "size")
            ? zxv_record("width", u_get(news, "width"), "height", u_get(news, "height"))
        : u_is(kind, "base64") ? picture_host("pictureBase64", id)
                               : zxv_boolean(1),
        0);
  }
  if (zxv_is_number(u_get(news, "id"))) {
    picture_host("pictureClose", zxv_list(u_get(news, "id")));
  }
  return zxv_undefined();
}

static zx_value image_ask(const char *kind, zx_value uri, zx_value headers) {
  zx_value result = zxv_awaitable_new(),
           request = zxv_record("result", result, "kind", zxv_string(kind)),
           resource = react_resource(uri),
           size = u_is(zxv_string(kind), "size") && u_is_object(resource)
                      ? resource_size(resource)
                      : zxv_undefined();
  if (u_is_object(size)) {
    return settled(size);
  }
  if (!zxv_is_string(uri)) {
    zxv_awaitable_settle(result, zxv_error(zxv_string("Expected an image address")), 1);
    return result;
  }
  picture_open(uri, headers, zxv_undefined(), zxv_bind(image_answered, request));
  return result;
}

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
  zx_value promise =
      image_ask("size", u_at(args, 0), headers ? u_at(args, 1) : zxv_undefined());
  if (!u_is_function(success)) {
    return promise;
  }
  zxv_awaitable_react(promise, zxv_callback(image_dimensions),
                      zxv_callback(image_failed), zxv_list(success, failure));
  return zxv_undefined();
}

/* A picture that is asked for ahead stays in the cache. NUMBER is how the program can
 * give it up again. */
static zx_value image_ahead(zx_value uri, zx_value number) {
  zx_value result = zxv_awaitable_new(),
           request = zxv_record("result", result, "kind", zxv_string("ahead"), "number",
                                number);
  zxv_set(picture_requests, zxv_to_string(number), request);
  u_set(request, "watcher",
        picture_open(uri, zxv_undefined(), zxv_undefined(),
                     zxv_bind(image_answered, request)));
  return result;
}

static zx_value image_prefetch(zx_value ignored, zx_value args) {
  (void)ignored;
  zx_value callback = u_at(args, 1), id = zxv_number(++image_request);
  zx_value promise = image_ahead(u_at(args, 0), id);
  if (u_is_function(callback)) {
    zxv_call1(callback, id);
  }
  return promise;
}

/* The names of the query and its view are for a log that React Native lacks, too. */
static zx_value image_prefetch_named(zx_value ignored, zx_value args) {
  return image_prefetch(ignored, zxv_list(u_at(args, 0), u_at(args, 3)));
}

static zx_value prefetch_numbered(zx_value ignored, zx_value args) {
  (void)ignored;
  return image_ahead(u_at(args, 0), u_at(args, 1));
}

static zx_value image_abort(zx_value number) {
  zx_value request = zxv_get(picture_requests, zxv_to_string(number));
  if (u_is_object(request)) {
    zxv_set(picture_requests, zxv_to_string(number), zxv_undefined());
    image_leaves(u_get(request, "watcher"), zxv_undefined());
    zxv_awaitable_settle(u_get(request, "result"),
                         zxv_error(zxv_string("The image request was cancelled")), 1);
  }
  return zxv_undefined();
}

static zx_value image_cache(zx_value addresses) {
  zx_value found = picture_host("pictureCached", zxv_list(addresses));
  return settled(u_is_object(found) ? found : zxv_object());
}

static zx_value images_clear(void) {
  picture_host("pictureClear", zxv_array());
  return zxv_undefined();
}

static zx_value image_base64(zx_value uri, zx_value success, zx_value failure) {
  zxv_awaitable_react(image_ask("base64", uri, zxv_undefined()),
                      zxv_callback(image_loaded), zxv_callback(image_failed_text),
                      zxv_list(success, failure));
  return zxv_undefined();
}

static zx_value image_static(void) {
  picture_watchers = zxv_array();
  image_expected = zxv_array();
  picture_requests = zxv_object();
  image_layout = zxv_import("./react.c", "react_layout");
  image_ref = zxv_import("./react.c", "react_ref");
  image_loader = zxv_call1(wrap_component, zxv_callback(loading_image));
  zx_value api = register_view("RCTImageView", zxv_callback(image));
  u_set(api, "resolveAssetSource", zxv_callback(resolve_asset));
  u_set(api, "getSize", zxv_bind(image_size, zxv_boolean(0)));
  u_set(api, "getSizeWithHeaders", zxv_bind(image_size, zxv_boolean(1)));
  u_set(api, "prefetch", zxv_bind(image_prefetch, zxv_null()));
  u_set(api, "prefetchWithMetadata", zxv_bind(image_prefetch_named, zxv_null()));
  u_set(api, "abortPrefetch", zxv_callback(image_abort));
  u_set(api, "queryCache", zxv_callback(image_cache));
  return api;
}

static void install_images(void) {
  u_set(native_modules, "ImageLoader",
        zxv_record("getConstants", constants(zxv_object()), "getSize",
                   zxv_bind(image_size, zxv_boolean(0)), "getSizeWithHeaders",
                   zxv_bind(image_size, zxv_boolean(1)), "prefetchImage",
                   zxv_bind(prefetch_numbered, zxv_null()), "abortRequest",
                   zxv_callback(image_abort), "queryCache", zxv_callback(image_cache)));
  u_set(native_modules, "ImageStoreManager",
        zxv_record("getConstants", constants(zxv_object()), "getBase64ForTag",
                   zxv_callback(image_base64)));
  u_set(native_modules, "FrescoModule",
        zxv_record("clearSensitiveData", zxv_callback(images_clear)));
}
