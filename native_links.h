/* The addresses in a text that `dataDetectorType` turns into links, as Android's
 * Linkify finds them. The places that `all` also looks for there need a service of the
 * phone. */
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

enum { LINK_WEB = 1, LINK_MAIL = 2, LINK_PHONE = 4 };

/* A name of LENGTH bytes at TEXT that ends in a known domain. */
static int link_host(const char *text, size_t length) {
  static const char *const domains[] = {
      "com",  "org",   "net",  "edu",  "gov",   "mil",    "int",    "info", "biz",
      "name", "mobi",  "app",  "dev",  "shop",  "online", "site",   "xyz",  "blog",
      "tech", "page",  "run",  "club", "store", "cloud",  "design", "live", "news",
      "wiki", "world", "work", "zone", "email", "agency", "studio", "games"};
  size_t label = 0, dot = 0;
  for (size_t i = 0; i < length; i++) {
    if (text[i] == '.') {
      if (i == label || text[i - 1] == '-') {
        return 0;
      }
      dot = i;
      label = i + 1;
    } else if (!isalnum((unsigned char)text[i]) && !(text[i] & 0x80) &&
               (text[i] != '-' || i == label)) {
      return 0;
    }
  }
  const char *last = text + label;
  const size_t size = length - label;
  if (!dot || size < 2 || !isalpha((unsigned char)last[0]) ||
      !isalpha((unsigned char)last[1])) {
    return 0;
  }
  /* Every country has two letters. */
  int known = size == 2;
  for (size_t i = 0; !known && i < u_count(domains); i++) {
    known = strlen(domains[i]) == size && !strncasecmp(last, domains[i], size);
  }
  return known;
}

/* What the word of LENGTH bytes at TEXT leads to: LINK_WEB, LINK_MAIL or 0. NAMED is
 * set for an address that has its scheme. */
static int link_word(const char *text, size_t length, int *named) {
  static const char *const schemes[] = {"http://", "https://", "rtsp://", "ftp://"};
  const char *sign = memchr(text, '@', length);
  *named = 0;
  for (size_t i = 0; i < u_count(schemes); i++) {
    const size_t size = strlen(schemes[i]);
    if (length > size && !strncasecmp(text, schemes[i], size)) {
      *named = 1;
      return isalnum((unsigned char)text[size]) || (text[size] & 0x80) ? LINK_WEB : 0;
    }
  }
  if (sign) {
    for (const char *s = text; s < sign; s++) {
      if (!isalnum((unsigned char)*s) && !strchr("+._%-", *s)) {
        return 0;
      }
    }
    const size_t before = (size_t)(sign - text) + 1;
    return before > 1 && link_host(sign + 1, length - before) ? LINK_MAIL : 0;
  }
  size_t host = 0;
  while (host < length && !strchr("/?#:", text[host])) {
    host++;
  }
  return link_host(text, host) ? LINK_WEB : 0;
}

/* The length of the telephone number at TEXT, or 0. */
static size_t link_number(const char *text) {
  size_t end = 0, digits = 0, first = 0, groups = 1;
  const int abroad = *text == '+';
  for (size_t i = (size_t)abroad; text[i]; i++) {
    if (isdigit((unsigned char)text[i])) {
      digits++;
      end = i + 1;
      first += groups == 1;
    } else if (!strchr(" -.()/", text[i]) ||
               (i && text[i] == ' ' && text[i - 1] == ' ')) {
      break;
    } else if (i && isdigit((unsigned char)text[i - 1])) {
      groups++;
    }
  }
  /* 2026-12-30 is a day. */
  const int day = digits == 8 && groups == 3 && first == 4;
  return digits >= 7 && digits <= 15 && !day && !isalpha((unsigned char)text[end]) ? end
                                                                                   : 0;
}

static zx_value link_open(zx_value address, zx_value args) {
  (void)args;
  return link_url(zxv_string("openURL"), zxv_list(address));
}

static void link_push(zx_value out, const char *text, size_t length, int kind,
                      int named) {
  zx_value words = zxv_string_from_utf8(text, (unsigned)length), address = words;
  if (kind == LINK_PHONE) {
    address = zxv_string("tel:");
    for (size_t i = 0; i < length; i++) {
      if (isdigit((unsigned char)text[i]) || text[i] == '+') {
        address = zxv_concat(address, zxv_string_from_utf8(text + i, 1));
      }
    }
  } else if (!named) {
    address = zxv_concat(zxv_string(kind == LINK_MAIL ? "mailto:" : "http://"), words);
  }
  /* The color of links in the theme that React Native's apps start with. */
  zx_value style = zxv_record("color", zxv_string("#009688"), "textDecorationLine",
                              zxv_string("underline"));
  u_push(out, u_element(plain_text,
                        zxv_record("key", zxv_number(u_length(out)), "onPress",
                                   zxv_bind(link_open, address), "style", style),
                        u_children(words)));
}

/* Whether the last bracket of the LENGTH bytes at TEXT has its other half there. */
static int link_closes(const char *text, size_t length) {
  int open = 0;
  for (size_t i = 0; i < length; i++) {
    open += text[i] == '(' ? 1 : text[i] == ')' ? -1 : 0;
  }
  return open >= 0;
}

/* Adds WORDS to OUT, with a text of its own for each address of KINDS. */
static void link_text(zx_value out, zx_value words, int kinds) {
  char *text = zxv_utf8(words);
  size_t told = 0, i = 0;
  while (text && text[i]) {
    size_t end = i;
    int named = 0, kind = 0;
    if ((kinds & LINK_PHONE) && strchr("+(0123456789", text[i])) {
      end = i + link_number(text + i);
      kind = end > i ? LINK_PHONE : 0;
    }
    if (!kind) {
      while (strchr("(<[\"'", text[i]) && text[i]) {
        i++;
      }
      for (end = i; text[end] && !strchr(" \t\r\n<>\"", text[end]);) {
        end++;
      }
      while (end > i && strchr(".,;:!?')]", text[end - 1]) &&
             !(text[end - 1] == ')' && link_closes(text + i, end - i))) {
        end--;
      }
      kind = end > i ? link_word(text + i, end - i, &named) & kinds : 0;
    }
    if (kind) {
      if (i > told) {
        u_push(out, zxv_string_from_utf8(text + told, (unsigned)(i - told)));
      }
      link_push(out, text + i, end - i, kind, named);
      told = end;
    }
    i = end;
    /* On to the next word, or to the number that may follow a bracket. */
    while (text[i] && !strchr(" \t\r\n<>\"(", text[i])) {
      i++;
    }
    while (text[i] && strchr(" \t\r\n<>\"", text[i])) {
      i++;
    }
    if (text[i] == '(' && i == end && !kind) {
      i++;
    }
  }
  if (!told) {
    u_push(out, words);
  } else if (text[told]) {
    u_push(out, zxv_string(text + told));
  }
  free(text);
}

/* The children of a text with links. Texts and numbers that follow each other are one.
 */
static zx_value link_content(zx_value props) {
  zx_value type = u_read(props, "dataDetectorType"), children = content(props);
  int kinds = u_is(type, "link")          ? LINK_WEB
              : u_is(type, "email")       ? LINK_MAIL
              : u_is(type, "phoneNumber") ? LINK_PHONE
              : u_is(type, "all")         ? LINK_WEB | LINK_MAIL | LINK_PHONE
                                          : 0;
  if (!kinds) {
    return children;
  }
  zx_value out = zxv_array(), words = zxv_undefined();
  for (size_t i = 0; i <= u_length(children); i++) {
    zx_value child = u_at(children, i);
    if (zxv_is_string(child) || zxv_is_number(child)) {
      child = zxv_to_string(child);
      words = u_is_undefined(words) ? child : zxv_concat(words, child);
      continue;
    }
    if (!u_is_undefined(words)) {
      link_text(out, words, kinds);
      words = zxv_undefined();
    }
    if (i < u_length(children)) {
      u_push(out, child);
    }
  }
  return out;
}
