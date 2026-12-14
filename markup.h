#include "ui/html/document.h"
#include "zx/json.h"

/* Emit only document content. A page cannot create a ZX window, dispatch
 * commands or install event handlers by spelling an app tag in its markup. */
static ZxValue markup_elements(ZxRuntime *r, const HtmlNode *parent, unsigned depth) {
  if (depth > 64) {
    return zx_void();
  }
  static const char *const tags[] = {
      "div",   "span",   "p",     "h1",         "h2", "h3", "h4",  "h5",
      "h6",    "strong", "em",    "b",          "i",  "s",  "u",   "small",
      "br",    "pre",    "code",  "blockquote", "ul", "ol", "li",  "hr",
      "table", "thead",  "tbody", "tr",         "td", "th", "sub", "sup"};
  ZxValue held[4] = {zx_array(r, NULL, 0)};
  ZxRoots guard = {r->roots, held, 4};
  r->roots = &guard;
  for (const HtmlNode *child = parent->first_child; child;
       child = child->next_sibling) {
    if (child->type == HTML_TEXT) {
      held[1] = zx_utf8_bytes(r, child->data, child->data_length);
    } else if (child->type == HTML_ELEMENT && child->ns == HTML_NS_HTML) {
      const char *name = child->name;
      if (!strcmp(name, "head") || !strcmp(name, "script") || !strcmp(name, "style") ||
          !strcmp(name, "template") || !strcmp(name, "iframe") ||
          !strcmp(name, "object") || html_element_attribute(child, "hidden")) {
        continue;
      }
      const char *tag = "div";
      for (size_t i = 0; i < sizeof tags / sizeof tags[0]; i++) {
        if (!strcmp(name, tags[i])) {
          tag = tags[i];
          break;
        }
      }
      held[2] = markup_elements(r, child, depth + 1);
      if (held[2].type != ZX_ARRAY) {
        held[0] = zx_void();
        break;
      }
      held[3] = zx_object(r, NULL, NULL, 0);
      const char *style = html_element_attribute(child, "style");
      if (style) {
        zx_set(r, held[3], zx_utf8(r, "style"), zx_utf8(r, style));
      }
      ZxValue keys[] = {zx_utf8(r, "tag"), zx_utf8(r, "props"), zx_utf8(r, "children")};
      ZxValue values[] = {zx_utf8(r, tag), held[3], held[2]};
      held[1] = zx_object(r, keys, values, 3);
    } else {
      continue;
    }
    zx_set(r, held[0], zx_number(held[0].heap->length), held[1]);
  }
  r->roots = guard.parent;
  return held[0];
}
