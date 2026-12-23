/* Addresses of pictures on computers: http, https and file. */
#include "pictures.h"
#include <curl/curl.h>
#include <pthread.h>

/* Pictures that came over the network are kept here, below the user's cache folder. */
static char *picture_folder(void) {
#ifdef _WIN32
  const char *base = getenv("LOCALAPPDATA"), *rest = "/ziran/pictures";
#else
  const char *base = getenv("XDG_CACHE_HOME"), *rest = "/ziran/pictures";
  if (!base || base[0] != '/') {
    base = getenv("HOME");
    rest = "/.cache/ziran/pictures";
  }
#endif
  size_t size = base ? strlen(base) + strlen(rest) + 1 : 0;
  char *path = base && *base ? malloc(size) : NULL;
  if (path) {
    snprintf(path, size, "%s%s", base, rest);
  }
  return path;
}

/* One for each worker, so that it can use a connection again. */
static __thread CURL *transfer;

static void start_curl(void) {
  curl_global_init(CURL_GLOBAL_DEFAULT);
}

static size_t part_came(char *bytes, size_t size, size_t count, void *job) {
  return picture_receive(job, bytes, size * count) ? size * count : 0;
}

static int still_wanted(void *data, curl_off_t total, curl_off_t loaded, curl_off_t a,
                        curl_off_t b) {
  PictureJob *job = data;
  (void)loaded;
  (void)a;
  (void)b;
  picture_expects(job, total > 0 ? (double)total : -1);
  return !picture_wanted(job);
}

static struct curl_slist *header_list(const char *lines) {
  struct curl_slist *list = NULL;
  while (*lines) {
    size_t length = strcspn(lines, "\n");
    char *line = malloc(length + 2);
    if (!line) {
      break;
    }
    /* A header without a value ends with a semicolon for curl. */
    memcpy(line, lines, length);
    int empty = length > 2 && lines[length - 2] == ':';
    snprintf(line + (empty ? length - 2 : length), 2, "%s", empty ? ";" : "");
    struct curl_slist *longer = curl_slist_append(list, line);
    list = longer ? longer : list;
    free(line);
    lines += length + (lines[length] != 0);
  }
  return list;
}

static int fetch_http(PictureJob *job) {
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  pthread_once(&once, start_curl);
  if (!transfer) {
    transfer = curl_easy_init();
  }
  if (!transfer) {
    return 0;
  }
  char error[CURL_ERROR_SIZE] = "";
  struct curl_slist *headers = header_list(job->headers);
  curl_easy_reset(transfer);
  curl_easy_setopt(transfer, CURLOPT_URL, job->address);
  curl_easy_setopt(transfer, CURLOPT_PROTOCOLS_STR, "http,https");
  curl_easy_setopt(transfer, CURLOPT_REDIR_PROTOCOLS_STR, "http,https");
  curl_easy_setopt(transfer, CURLOPT_SSL_OPTIONS, (long)CURLSSLOPT_NATIVE_CA);
  curl_easy_setopt(transfer, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(transfer, CURLOPT_MAXREDIRS, 10L);
  curl_easy_setopt(transfer, CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(transfer, CURLOPT_CONNECTTIMEOUT_MS, 15000L);
  curl_easy_setopt(transfer, CURLOPT_LOW_SPEED_LIMIT, 1L);
  curl_easy_setopt(transfer, CURLOPT_LOW_SPEED_TIME, 15L);
  curl_easy_setopt(transfer, CURLOPT_FAILONERROR, 1L);
  curl_easy_setopt(transfer, CURLOPT_ACCEPT_ENCODING, "");
  curl_easy_setopt(transfer, CURLOPT_NETRC, (long)CURL_NETRC_IGNORED);
  curl_easy_setopt(transfer, CURLOPT_HTTPHEADER, headers);
  curl_easy_setopt(transfer, CURLOPT_ERRORBUFFER, error);
  curl_easy_setopt(transfer, CURLOPT_WRITEFUNCTION, part_came);
  curl_easy_setopt(transfer, CURLOPT_WRITEDATA, job);
  curl_easy_setopt(transfer, CURLOPT_NOPROGRESS, 0L);
  curl_easy_setopt(transfer, CURLOPT_XFERINFOFUNCTION, still_wanted);
  curl_easy_setopt(transfer, CURLOPT_XFERINFODATA, job);
  CURLcode result = curl_easy_perform(transfer);
  if (result != CURLE_OK && !job->problem[0]) {
    long status = 0;
    curl_easy_getinfo(transfer, CURLINFO_RESPONSE_CODE, &status);
    if (result == CURLE_HTTP_RETURNED_ERROR) {
      snprintf(job->problem, sizeof job->problem, "Unexpected HTTP code %ld", status);
    } else {
      snprintf(job->problem, sizeof job->problem, "%.150s",
               error[0] ? error : curl_easy_strerror(result));
    }
  }
  /* The handle outlives these. */
  curl_easy_setopt(transfer, CURLOPT_ERRORBUFFER, NULL);
  curl_easy_setopt(transfer, CURLOPT_HTTPHEADER, NULL);
  curl_slist_free_all(headers);
  return result == CURLE_OK;
}

static int hex_digit(int c) {
  return c >= '0' && c <= '9'   ? c - '0'
         : c >= 'a' && c <= 'f' ? c - 'a' + 10
         : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                : -1;
}

static int fetch_file(PictureJob *job) {
  const char *from = job->address + 5;
  if (!strncmp(from, "//localhost/", 12)) {
    from += 11;
  } else if (!strncmp(from, "//", 2)) {
    from += 2;
  }
  char *path = malloc(strlen(from) + 1), *to = path;
  if (!path) {
    return 0;
  }
  while (*from) {
    int high = *from == '%' ? hex_digit(from[1]) : -1,
        low = high >= 0 ? hex_digit(from[2]) : -1;
    *to++ = low >= 0 ? (char)(high * 16 + low) : *from;
    from += low >= 0 ? 3 : 1;
  }
  *to = 0;
#ifdef _WIN32
  const char *name = path[0] == '/' && path[1] && path[2] == ':' ? path + 1 : path;
#else
  const char *name = path;
#endif
  FILE *file = fopen(name, "rb");
  free(path);
  if (!file) {
    snprintf(job->problem, sizeof job->problem, "No such file");
    return 0;
  }
  char part[16384];
  size_t length;
  int wanted = 1;
  while (wanted && (length = fread(part, 1, sizeof part, file)) > 0) {
    wanted = picture_receive(job, part, length);
  }
  int whole = wanted && !ferror(file);
  fclose(file);
  return whole;
}

int picture_fetch(void *host, PictureJob *job) {
  (void)host;
  if (!strncasecmp(job->address, "file:", 5)) {
    return fetch_file(job);
  }
  if (!strncasecmp(job->address, "http://", 7) ||
      !strncasecmp(job->address, "https://", 8)) {
    return fetch_http(job);
  }
  snprintf(job->problem, sizeof job->problem, "Unsupported image address");
  return 0;
}

void picture_worker_ends(void *host) {
  (void)host;
  if (transfer) {
    curl_easy_cleanup(transfer);
    transfer = NULL;
  }
}
