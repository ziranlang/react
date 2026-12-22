/* Attribute spelling shared by the document and the server writer. React keeps
 * the source spelling of HTML names and maps SVG presentation attributes. */
static int one_of(zx_value key, const char **names, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (u_is(key, names[i])) {
      return 1;
    }
  }
  return 0;
}

static int hyphenated(zx_value key) {
  const char *names[] = {"acceptCharset",
                         "httpEquiv",
                         "accentHeight",
                         "alignmentBaseline",
                         "arabicForm",
                         "baselineShift",
                         "capHeight",
                         "clipPath",
                         "clipRule",
                         "colorInterpolation",
                         "colorInterpolationFilters",
                         "colorProfile",
                         "colorRendering",
                         "dominantBaseline",
                         "enableBackground",
                         "fillOpacity",
                         "fillRule",
                         "floodColor",
                         "floodOpacity",
                         "fontFamily",
                         "fontSize",
                         "fontSizeAdjust",
                         "fontStretch",
                         "fontStyle",
                         "fontVariant",
                         "fontWeight",
                         "glyphName",
                         "glyphOrientationHorizontal",
                         "glyphOrientationVertical",
                         "horizAdvX",
                         "horizOriginX",
                         "imageRendering",
                         "letterSpacing",
                         "lightingColor",
                         "markerEnd",
                         "markerMid",
                         "markerStart",
                         "maskType",
                         "overlinePosition",
                         "overlineThickness",
                         "paintOrder",
                         "pointerEvents",
                         "renderingIntent",
                         "shapeRendering",
                         "stopColor",
                         "stopOpacity",
                         "strikethroughPosition",
                         "strikethroughThickness",
                         "strokeDasharray",
                         "strokeDashoffset",
                         "strokeLinecap",
                         "strokeLinejoin",
                         "strokeMiterlimit",
                         "strokeOpacity",
                         "strokeWidth",
                         "textAnchor",
                         "textDecoration",
                         "textRendering",
                         "transformOrigin",
                         "underlinePosition",
                         "underlineThickness",
                         "unicodeBidi",
                         "unicodeRange",
                         "unitsPerEm",
                         "vAlphabetic",
                         "vHanging",
                         "vIdeographic",
                         "vMathematical",
                         "vectorEffect",
                         "vertAdvY",
                         "vertOriginX",
                         "vertOriginY",
                         "wordSpacing",
                         "writingMode",
                         "xHeight"};
  return one_of(key, names, u_count(names));
}

static zx_value attribute_name(zx_value key) {
  if (u_is(key, "className")) {
    return zxv_string("class");
  }
  if (u_is(key, "htmlFor")) {
    return zxv_string("for");
  }
  if (u_is(key, "xmlnsXlink")) {
    return zxv_string("xmlns:xlink");
  }
  const char *lower[] = {"tabIndex", "crossOrigin", "autoFocus"};
  if (one_of(key, lower, u_count(lower))) {
    return zxv_method0(key, "toLowerCase");
  }
  const char *linked[] = {"xlinkHref", "xlinkActuate", "xlinkArcrole", "xlinkRole",
                          "xlinkShow", "xlinkTitle",   "xlinkType",    "xmlBase",
                          "xmlLang",   "xmlSpace"};
  if (one_of(key, linked, u_count(linked))) {
    int split = u_code(key, 1) == 'l' ? 5 : 3;
    zx_value space = zxv_units(key, 0, split);
    return zxv_concat(u_suffix(space, ":"),
                      zxv_method0(zxv_units_after(key, split), "toLowerCase"));
  }
  return hyphenated(key) ? css_name(key) : key;
}

/* Boolean attributes are present or absent. Others spell true and false. */
static int boolean_name(zx_value key) {
  const char *names[] = {
      "autoFocus",   "multiple",       "muted",     "inert",
      "async",       "autoPlay",       "controls",  "credentialless",
      "default",     "defer",          "disabled",  "disablePictureInPicture",
      "loop",        "formNoValidate", "hidden",    "disableRemotePlayback",
      "noModule",    "noValidate",     "open",      "allowFullScreen",
      "playsInline", "readOnly",       "required",  "reversed",
      "scoped",      "seamless",       "itemScope", "checked",
      "selected"};
  return one_of(key, names, u_count(names));
}

static int spelled_boolean(zx_value key) {
  const char *names[] = {"contentEditable", "spellCheck",   "draggable",
                         "value",           "autoReverse",  "externalResourcesRequired",
                         "focusable",       "preserveAlpha"};
  return one_of(key, names, u_count(names)) ||
         zxv_starts_with(key, zxv_string("aria-")) ||
         zxv_starts_with(key, zxv_string("data-"));
}

/* Properties that never become attributes under their own name. */
static int reserved_name(zx_value key) {
  const char *names[] = {"key",
                         "ref",
                         "children",
                         "innerHTML",
                         "dangerouslySetInnerHTML",
                         "defaultValue",
                         "defaultChecked",
                         "suppressContentEditableWarning",
                         "suppressHydrationWarning"};
  return one_of(key, names, u_count(names));
}

static zx_value safe_url(zx_value value) {
  value = zxv_to_string(value);
  /* Browsers ignore control characters and blanks around and inside a scheme. */
  const char *scheme = "javascript:";
  size_t matched = 0;
  for (size_t i = 0; i < u_length(value); i++) {
    unsigned code = u_code(value, i);
    if (code <= ' ' && (matched == 0 || code == '\t' || code == '\n' || code == '\r')) {
      continue;
    }
    if (code >= 'A' && code <= 'Z') {
      code += 'a' - 'A';
    }
    if (code != (unsigned char)scheme[matched]) {
      return value;
    }
    if (!scheme[++matched]) {
      return zxv_string("javascript:throw new Error('React has blocked a javascript: "
                        "URL as a security precaution.')");
    }
  }
  return value;
}

/* The attribute text for a property, or undefined when it must be absent. */
static zx_value attribute_value(zx_value key, zx_value value) {
  if (missing(value) || u_is_function(value)) {
    return zxv_undefined();
  }
  int boolean = u_is(zxv_typeof(value), "boolean");
  if (u_is(key, "style")) {
    return u_is_object(value) ? style_text(value) : value;
  }
  if (boolean_name(key)) {
    return zxv_truth(value) ? zxv_string("") : zxv_undefined();
  }
  if (u_is(key, "capture") || u_is(key, "download")) {
    return !boolean           ? zxv_to_string(value)
           : zxv_truth(value) ? zxv_string("")
                              : zxv_undefined();
  }
  if (boolean) {
    return spelled_boolean(key) ? zxv_to_string(value) : zxv_undefined();
  }
  const char *counts[] = {"cols", "rows", "size", "span"};
  if (one_of(key, counts, u_count(counts)) && zxv_is_number(value) &&
      !(zxv_as_number(value) >= 1)) {
    return zxv_undefined();
  }
  if (u_is(key, "src") || u_is(key, "href")) {
    return zxv_is_string(value) && !u_length(value) ? zxv_undefined() : safe_url(value);
  }
  if (u_is(key, "action") || u_is(key, "formAction") || u_is(key, "xlinkHref")) {
    return safe_url(value);
  }
  return zxv_to_string(value);
}
