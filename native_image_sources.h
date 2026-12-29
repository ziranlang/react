/* Android's Image resolves srcSet before src and source. The optional density
 * belongs to the URI, not to the layout size of the view. */
#include <stdlib.h>
#include <string.h>

static zx_value image_candidate(zx_value props, zx_value uri, double density) {
  return zxv_record("uri", uri, "scale", zxv_number(density), "width",
                    u_read(props, "width"), "height", u_read(props, "height"));
}

static zx_value image_candidates(zx_value props, zx_value set, zx_value src) {
  zx_value list = zxv_array();
  int normal = 0;
  char *text = zxv_utf8(set);
  const char *spaces = " \t\r\n\v\f";
  for (char *item = text; item && *item;) {
    char *next = strchr(item, ',');
    if (next) {
      *next++ = 0;
    }
    char *uri = item + strspn(item, spaces);
    size_t length = strcspn(uri, spaces);
    char *scale = uri + length;
    scale += strspn(scale, spaces);
    size_t count = strcspn(scale, spaces);
    double density = 1;
    if (count) {
      char *end;
      density = strtod(scale, &end);
      if (scale[count - 1] != 'x' || end == scale || isnan(density)) {
        length = 0;
      }
    }
    if (length) {
      normal |= density == 1;
      u_push(list, image_candidate(props, zxv_string_from_utf8(uri, (unsigned)length),
                                   density));
    }
    item = next;
  }
  free(text);
  if (!normal && zxv_is_string(src)) {
    u_push(list, image_candidate(props, src, 1));
  }
  return list;
}

static zx_value image_headers(zx_value props, zx_value source) {
  if (!u_is_object(source) || !zxv_is_string(u_get(source, "uri"))) {
    return source;
  }
  zx_value policy = u_read(props, "referrerPolicy");
  int credentials = u_is(u_read(props, "crossOrigin"), "use-credentials");
  if (!credentials && !zxv_is_string(policy)) {
    return source;
  }
  zx_value out = zxv_object(), headers = zxv_object();
  if (credentials) {
    u_set(headers, "Access-Control-Allow-Credentials", zxv_string("true"));
  }
  if (zxv_is_string(policy)) {
    u_set(headers, "Referrer-Policy", policy);
  }
  merge(headers, u_get(source, "headers"));
  merge(out, source);
  u_set(out, "headers", headers);
  return out;
}
