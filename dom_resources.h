/* Use the rendering root's own document, including roots in iframes. Outside
 * render the browser host owns the ambient document. Resource identity lives
 * in the document, so multiple roots also share server-inserted hints. */
static zx_value resource_document(void) {
  if (u_is_object(active)) {
    zx_value root = u_get(active, "dom");
    if (u_is_object(root)) {
      return u_get(u_get(root, "container"), "ownerDocument");
    }
  }
  return zxv_call1(zxv_value_service("react"), zxv_string("document"));
}

zx_value react_browser(zx_value reason) {
  zx_value window = u_get(resource_document(), "defaultView");
  zx_value tag =
      zxv_method1(u_get(window, "Symbol"), "for", zxv_string("react.recoverable"));
  return zxv_record("$$typeof", tag, "_reason", reason);
}

static zx_value resource_attr(zx_value node, const char *name) {
  return zxv_method1(node, "getAttribute", zxv_string(name));
}

static void resource_set(zx_value node, const char *name, zx_value value) {
  if (zxv_is_string(value)) {
    zxv_method2(node, "setAttribute", zxv_string(name), value);
  }
}

static int same_attr(zx_value a, zx_value b, const char *name) {
  return zxv_equal(resource_attr(a, name), resource_attr(b, name));
}

static zx_value resource(zx_value href, zx_value options, const char *kind) {
  if (!zxv_is_string(href) || !u_length(href)) {
    return zxv_undefined();
  }
  if (missing(options)) {
    options = zxv_object();
  }
  zx_value rel = zxv_string(kind), as = u_get(options, "as");
  int module = u_is(rel, "module"), script = module || u_is(rel, "script");
  int preload = u_is(rel, "preload"), module_preload = u_is(rel, "modulepreload");
  if ((preload && !zxv_is_string(as)) ||
      (module && !missing(as) && !u_is(as, "script"))) {
    return zxv_undefined();
  }
  zx_value doc = resource_document();
  if (!u_is_object(doc)) {
    return zxv_undefined();
  }
  zx_value head = u_get(doc, "head");
  if (missing(head)) {
    return zxv_undefined();
  }
  zx_value tag = zxv_string(script ? "script" : "link");
  zx_value element = zxv_method1(doc, "createElement", tag);
  if (script) {
    resource_set(element, "async", zxv_string(""));
    if (module) {
      resource_set(element, "type", zxv_string("module"));
    }
    resource_set(element, "src", href);
  } else {
    resource_set(element, "rel", rel);
    if (preload || (module_preload && !u_is(as, "script"))) {
      resource_set(element, "as", as);
    }
    if (u_is(rel, "stylesheet")) {
      zx_value precedence = u_get(options, "precedence");
      resource_set(element, "data-precedence",
                   zxv_is_string(precedence) ? precedence : zxv_string("default"));
    }
    if (preload && u_is(as, "image")) {
      resource_set(element, "imagesrcset", u_get(options, "imageSrcSet"));
      resource_set(element, "imagesizes", u_get(options, "imageSizes"));
    }
    if (missing(resource_attr(element, "imagesrcset"))) {
      resource_set(element, "href", href);
    }
  }
  zx_value origin = u_get(options, "crossOrigin");
  if (u_is(as, "font") || zxv_is_string(origin)) {
    resource_set(element, "crossorigin",
                 !u_is(as, "font") && u_is(origin, "use-credentials") ? origin
                                                                      : zxv_string(""));
  }
  if (!u_is(rel, "preconnect") && !u_is(rel, "dns-prefetch")) {
    resource_set(element, "integrity", u_get(options, "integrity"));
    resource_set(element, "nonce", u_get(options, "nonce"));
    resource_set(element, "fetchpriority", u_get(options, "fetchPriority"));
    if (preload || module_preload) {
      resource_set(element, "type", u_get(options, "type"));
      resource_set(element, "referrerpolicy", u_get(options, "referrerPolicy"));
      resource_set(element, "media", u_get(options, "media"));
    }
  }
  zx_value existing = zxv_method1(head, "getElementsByTagName", tag);
  for (size_t i = 0; i < u_num(existing, "length"); i++) {
    zx_value old = u_at(existing, i);
    if (script ? same_attr(old, element, "src") && same_attr(old, element, "type")
               : same_attr(old, element, "rel") && same_attr(old, element, "href") &&
                     same_attr(old, element, "as") &&
                     same_attr(old, element, "imagesrcset") &&
                     same_attr(old, element, "imagesizes") &&
                     (!u_is(rel, "preconnect") ||
                      same_attr(old, element, "crossorigin"))) {
      return zxv_undefined();
    }
  }
  zxv_method1(head, "appendChild", element);
  return zxv_undefined();
}

zx_value react_preconnect(zx_value href, zx_value options) {
  return resource(href, options, "preconnect");
}

zx_value react_prefetch_dns(zx_value href) {
  return resource(href, zxv_undefined(), "dns-prefetch");
}

zx_value react_preload(zx_value href, zx_value options) {
  return resource(href, options, "preload");
}

zx_value react_preload_module(zx_value href, zx_value options) {
  return resource(href, options, "modulepreload");
}

zx_value react_preinit(zx_value href, zx_value options) {
  if (missing(options)) {
    return zxv_undefined();
  }
  zx_value as = u_get(options, "as");
  if (u_is(as, "style")) {
    return resource(href, options, "stylesheet");
  }
  if (u_is(as, "script")) {
    return resource(href, options, "script");
  }
  return zxv_undefined();
}

zx_value react_preinit_module(zx_value href, zx_value options) {
  return resource(href, options, "module");
}
