/* Pictures by address. Workers read them; the window decodes them at the size it shows,
 * through the handles it knows from every image provider. Only the encoded bytes are
 * kept, in memory while a component shows them or up to a limit, and on disk. */
#include "pictures.h"
#include "../image-folders/photo.h"
#include "../json/host.h"
#include "zx/picture_file.h"
#include "zx/json.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

enum {
  WORKERS = 4,
  MEMORY_LIMIT = 32 * 1024 * 1024,
  DISK_LIMIT = 40 * 1024 * 1024,
  DISK_WRITES = 32 /* between two looks at the size of the cache on disk */
};

#ifdef _WIN32
#include <direct.h>
#define mkdir_private(path) _mkdir(path)
#else
#define mkdir_private(path) mkdir(path, 0700)
#endif

typedef enum { CACHE_DEFAULT, CACHE_RELOAD, CACHE_ONLY } CacheMode;

typedef struct Picture {
  int id, users;
  char *address, *headers;
  CacheMode mode;
  int running, done, told; /* told: the program knows how it ended */
  int cancelled;
  double loaded, total, told_loaded;
  PictureJob job;
  ZxFolderPhoto info;
  size_t known;        /* bytes after which its start told the size */
  int whole;           /* its start isn't enough */
  ZxPictureFile *file; /* where it lies, instead of its bytes */
  size_t file_size;
  unsigned long used;
  struct Picture *next, *waiting;
} Picture;

struct Pictures {
  ZxRuntime *runtime;
  void *host;
  char *folder;
  int base, next_id;
  unsigned long clock;
  Picture *first;
  pthread_mutex_t lock;
  pthread_cond_t work;
  pthread_t workers[WORKERS];
  int worker_count, idle, closing, writes;
  Picture *queue;
};

static char *copied(const char *text) {
  size_t size = strlen(text) + 1;
  char *copy = malloc(size);
  if (!copy) {
    zx_error("out of memory");
  }
  return memcpy(copy, text, size);
}

static int starts(const char *text, const char *with) {
  return !strncasecmp(text, with, strlen(with));
}

static int remote(const Picture *p) {
  return starts(p->address, "http://") || starts(p->address, "https://");
}

/* Reading, on a worker */

static __thread Pictures *working;

void picture_expects(PictureJob *job, double total) {
  Pictures *all = working;
  pthread_mutex_lock(&all->lock);
  ((Picture *)job->picture)->total = total;
  pthread_mutex_unlock(&all->lock);
}

int picture_wanted(const PictureJob *job) {
  Pictures *all = working;
  pthread_mutex_lock(&all->lock);
  int wanted = !((const Picture *)job->picture)->cancelled && !all->closing;
  pthread_mutex_unlock(&all->lock);
  return wanted;
}

static int hex_digit(int c) {
  return c >= '0' && c <= '9'   ? c - '0'
         : c >= 'a' && c <= 'f' ? c - 'a' + 10
         : c >= 'A' && c <= 'F' ? c - 'A' + 10
                                : -1;
}

char *picture_file_path(const char *address) {
  const char *from = address + 5;
  if (!strncmp(from, "//localhost/", 12)) {
    from += 11;
  } else if (!strncmp(from, "//", 2)) {
    from += 2;
  }
  char *path = malloc(strlen(from) + 1), *to = path;
  while (path && *from) {
    int high = *from == '%' ? hex_digit(from[1]) : -1,
        low = high >= 0 ? hex_digit(from[2]) : -1;
    *to++ = low >= 0 ? (char)(high * 16 + low) : *from;
    from += low >= 0 ? 3 : 1;
  }
  if (path) {
    *to = 0;
  }
  return path;
}

/* Whether the window can read P by itself. */
static int local(const Picture *p) {
#ifdef _WIN32
  (void)p;
  return 0;
#else
  return starts(p->address, "file:") || starts(p->address, "content:");
#endif
}

/* Whether enough is there of a local picture: its size, and what follows it. */
static int start_read(Picture *p) {
  enum { BEYOND = 1 << 16 };

  if (p->whole || !local(p)) {
    return 0;
  }
  if (!p->known && !zx_photo_inspect(p->job.bytes, p->job.length, &p->info)) {
    p->known = p->job.length;
  }
  return p->known && p->job.length >= p->known + BEYOND;
}

int picture_receive(PictureJob *job, const void *bytes, size_t length) {
  Pictures *all = working;
  Picture *p = job->picture;
  if (length > ZX_FOLDER_IMAGE_BYTES - job->length) {
    snprintf(job->problem, sizeof job->problem, "Image too large");
    return 0;
  }
  size_t needed = job->length + length;
  if (needed > job->capacity) {
    size_t capacity = job->capacity ? job->capacity : 16384;
    while (capacity < needed) {
      capacity *= 2;
    }
    unsigned char *grown = realloc(job->bytes, capacity);
    if (!grown) {
      snprintf(job->problem, sizeof job->problem, "Out of memory");
      return 0;
    }
    job->bytes = grown;
    job->capacity = capacity;
  }
  memcpy(job->bytes + job->length, bytes, length);
  job->length = needed;
  pthread_mutex_lock(&all->lock);
  p->loaded = (double)needed;
  pthread_mutex_unlock(&all->lock);
  return !start_read(p) && picture_wanted(job);
}

static int digit64(int c) {
  return c >= 'A' && c <= 'Z'   ? c - 'A'
         : c >= 'a' && c <= 'z' ? c - 'a' + 26
         : c >= '0' && c <= '9' ? c - '0' + 52
         : c == '+' || c == '-' ? 62
         : c == '/' || c == '_' ? 63
                                : -1;
}

/* data:image/png;base64,... */
static int read_data(PictureJob *job) {
  const char *comma = strchr(job->address, ',');
  if (!comma || comma - job->address < 7 || strncasecmp(comma - 7, ";base64", 7)) {
    snprintf(job->problem, sizeof job->problem, "Expected a base64 image");
    return 0;
  }
  unsigned char part[3072];
  size_t used = 0;
  unsigned bits = 0;
  int count = 0;
  for (const char *at = comma + 1; *at && *at != '='; at++) {
    int digit = digit64((unsigned char)*at);
    if (digit < 0) {
      if (isspace((unsigned char)*at)) {
        continue;
      }
      snprintf(job->problem, sizeof job->problem, "Expected a base64 image");
      return 0;
    }
    bits = bits << 6 | (unsigned)digit;
    count += 6;
    if (count >= 8) {
      count -= 8;
      part[used++] = (unsigned char)(bits >> count);
      if (used == sizeof part) {
        if (!picture_receive(job, part, used)) {
          return 0;
        }
        used = 0;
      }
    }
  }
  return picture_receive(job, part, used);
}

/* The cache on disk holds each picture behind the address and headers it came from. */

static char *cache_path(const Pictures *all, const Picture *p) {
  uint64_t hash = 14695981039346656037u;
  const char *parts[] = {p->address, "\n", p->headers};
  for (int i = 0; i < 3; i++) {
    for (const char *at = parts[i]; *at; at++) {
      hash = (hash ^ (unsigned char)*at) * 1099511628211u;
    }
  }
  size_t size = strlen(all->folder) + 24;
  char *path = malloc(size);
  if (path) {
    snprintf(path, size, "%s/%016llx", all->folder, (unsigned long long)hash);
  }
  return path;
}

static int same_text(FILE *file, const char *text) {
  for (; *text; text++) {
    if (getc(file) != (unsigned char)*text) {
      return 0;
    }
  }
  return getc(file) == 0;
}

static int read_cached(const Pictures *all, Picture *p) {
  char *path = all->folder ? cache_path(all, p) : NULL;
  FILE *file = path ? fopen(path, "rb") : NULL;
  int found = file && same_text(file, p->address) && same_text(file, p->headers);
  unsigned char part[16384];
  size_t length;
  while (found && (length = fread(part, 1, sizeof part, file)) > 0) {
    found = picture_receive(&p->job, part, length);
  }
  if (file) {
    found = found && !ferror(file);
    fclose(file);
  }
  free(path);
  if (!found) {
    p->job.length = 0;
  }
  return found && p->job.length;
}

typedef struct {
  char name[20];
  off_t size;
  time_t time;
} CacheFile;

static int older(const void *a, const void *b) {
  time_t x = ((const CacheFile *)a)->time, y = ((const CacheFile *)b)->time;
  return (x > y) - (x < y);
}

/* Drops the oldest files until the rest fits. */
static void trim_cache(const char *folder) {
  DIR *directory = opendir(folder);
  CacheFile *files = NULL;
  size_t count = 0, room = 0;
  double sum = 0;
  struct dirent *entry;
  char path[4096];
  while (directory && (entry = readdir(directory))) {
    struct stat info;
    if (strlen(entry->d_name) != 16 ||
        snprintf(path, sizeof path, "%s/%s", folder, entry->d_name) >=
            (int)sizeof path ||
        stat(path, &info) || !S_ISREG(info.st_mode)) {
      continue;
    }
    if (count == room) {
      room = room ? room * 2 : 64;
      CacheFile *grown = realloc(files, room * sizeof *files);
      if (!grown) {
        break;
      }
      files = grown;
    }
    files[count] = (CacheFile){.size = info.st_size, .time = info.st_mtime};
    memcpy(files[count++].name, entry->d_name, 17);
    sum += (double)info.st_size;
  }
  if (directory) {
    closedir(directory);
  }
  if (sum > DISK_LIMIT) {
    qsort(files, count, sizeof *files, older);
    for (size_t i = 0; i < count && sum > DISK_LIMIT * 3.0 / 4; i++) {
      snprintf(path, sizeof path, "%s/%s", folder, files[i].name);
      if (!unlink(path)) {
        sum -= (double)files[i].size;
      }
    }
  }
  free(files);
}

static void make_folder(const char *path) {
  char part[4096];
  if (strlen(path) >= sizeof part) {
    return;
  }
  for (size_t i = 0; path[i]; i++) {
    if (i && path[i] == '/') {
      part[i] = 0;
      mkdir_private(part);
    }
    part[i] = path[i];
    part[i + 1] = 0;
  }
  mkdir_private(part);
}

/* A picture that can't be kept is loaded again next time. */
static void write_cached(Pictures *all, const Picture *p) {
  char *path = all->folder ? cache_path(all, p) : NULL;
  if (!path) {
    return;
  }
  size_t size = strlen(path) + 40;
  char *part = malloc(size);
  if (part) {
    snprintf(part, size, "%s.%d.%d", path, (int)getpid(), p->id);
    FILE *file = fopen(part, "wb");
    if (!file && errno == ENOENT) {
      make_folder(all->folder);
      file = fopen(part, "wb");
    }
    int written = file && fwrite(p->address, 1, strlen(p->address) + 1, file) &&
                  fwrite(p->headers, 1, strlen(p->headers) + 1, file) &&
                  fwrite(p->job.bytes, 1, p->job.length, file) == p->job.length;
    if (file && fclose(file)) {
      written = 0;
    }
    if (file && (!written || rename(part, path))) {
      unlink(part);
    }
  }
  free(part);
  free(path);
  pthread_mutex_lock(&all->lock);
  int trim = all->writes++ % DISK_WRITES == 0;
  pthread_mutex_unlock(&all->lock);
  if (trim) {
    trim_cache(all->folder);
  }
}

static int inspected(Picture *p) {
  const char *problem = zx_photo_inspect(p->job.bytes, p->job.length, &p->info);
  if (problem && !p->job.problem[0]) {
    snprintf(p->job.problem, sizeof p->job.problem,
             strcmp(problem, "size") ? "Unknown image format" : "Image too large");
  }
  return !problem;
}

/* The window reads P itself. Its bytes were needed for its size only. */
static void name_file(Picture *p) {
  char *path =
      starts(p->address, "file:") ? picture_file_path(p->address) : copied(p->address);
  size_t size = path ? offsetof(ZxPictureFile, path) + strlen(path) + 1 : 0;
  size = size > sizeof *p->file ? size : sizeof *p->file;
  p->file = path ? calloc(1, size) : NULL;
  if (p->file) {
    p->file->length = p->total > 0 ? (size_t)p->total : 0;
    p->file->width = (int)p->info.width;
    p->file->height = (int)p->info.height;
    p->file->rounds = p->info.rounds;
    snprintf(p->file->mime, sizeof p->file->mime, "%s", p->info.mime);
    memcpy(p->file->path, path, strlen(path) + 1);
    p->file_size = size;
    free(p->job.bytes);
    p->job.bytes = NULL;
    p->job.capacity = 0;
  } else {
    snprintf(p->job.problem, sizeof p->job.problem, "Out of memory");
  }
  free(path);
}

static void read_picture(Pictures *all, Picture *p) {
  int far = remote(p), read = 0;
  if (far && p->mode != CACHE_RELOAD && read_cached(all, p) && inspected(p)) {
    return;
  }
  p->job.length = 0;
  p->job.problem[0] = 0;
  if (far && p->mode == CACHE_ONLY) {
    snprintf(p->job.problem, sizeof p->job.problem, "Image is not in the cache");
    return;
  }
  read = starts(p->address, "data:") ? read_data(&p->job)
                                     : picture_fetch(all->host, &p->job);
  if (start_read(p)) {
    if (inspected(p)) {
      name_file(p);
    }
    return;
  }
  if (!read && !p->job.problem[0]) {
    snprintf(p->job.problem, sizeof p->job.problem, "The image could not be loaded");
  }
  if (read && inspected(p) && far) {
    write_cached(all, p);
  }
}

static void release(Picture *p) {
  free(p->address);
  free(p->headers);
  free(p->job.bytes);
  free(p->file);
  free(p);
}

static void *work(void *data) {
  Pictures *all = working = data;
  pthread_mutex_lock(&all->lock);
  while (!all->closing) {
    Picture *p = all->queue;
    if (!p) {
      all->idle++;
      pthread_cond_wait(&all->work, &all->lock);
      all->idle--;
      continue;
    }
    all->queue = p->waiting;
    p->waiting = NULL;
    p->running = 1;
    pthread_mutex_unlock(&all->lock);
    read_picture(all, p);
    pthread_mutex_lock(&all->lock);
    p->running = 0;
    p->done = 1;
  }
  pthread_mutex_unlock(&all->lock);
  picture_worker_ends(all->host);
  return NULL;
}

/* The program's side */

static Picture *find(Pictures *all, int id) {
  for (Picture *p = all->first; p; p = p->next) {
    if (p->id == id) {
      return p;
    }
  }
  return NULL;
}

static int usable(const Picture *p) {
  return p->done && !p->job.problem[0];
}

/* Reads all of a local picture for a reader that wants its bytes. The program waits. */
static int read_whole(Pictures *all, Picture *p) {
  if (!p->file || p->job.bytes) {
    return p->job.bytes != NULL;
  }
  p->whole = 1;
  p->job.length = 0;
  working = all;
  pthread_mutex_unlock(&all->lock); /* only the program's thread takes pictures away */
  int well = picture_fetch(all->host, &p->job);
  pthread_mutex_lock(&all->lock);
  if (!well) {
    free(p->job.bytes);
    p->job.bytes = NULL;
    p->job.length = p->job.capacity = 0;
    p->job.problem[0] = 0; /* the window still has it */
  }
  return well;
}

static int source(void *host, int id, const unsigned char **bytes, size_t *length,
                  const char **mime, int *edge) {
  Pictures *all = host;
  pthread_mutex_lock(&all->lock);
  Picture *p = find(all, id);
  int ready = p && usable(p), named = ready && p->file && *edge == ZX_PICTURE_FILES;
  ready = named || (ready && read_whole(all, p));
  if (ready) {
    p->used = ++all->clock;
    *bytes = named ? (const unsigned char *)p->file : p->job.bytes;
    *length = named ? p->file_size : p->job.length;
    *mime = named ? ZX_PICTURE_FILE : p->info.mime;
    *edge = 0;
  }
  pthread_mutex_unlock(&all->lock);
  return ready;
}

/* The bytes had the head of a picture, but the rest is broken. */
static void decoded(void *host, int id, int well) {
  Pictures *all = host;
  if (well) {
    return;
  }
  pthread_mutex_lock(&all->lock);
  Picture *p = find(all, id);
  if (p && usable(p)) {
    snprintf(p->job.problem, sizeof p->job.problem, "The image could not be decoded");
    p->told = 0;
  }
  pthread_mutex_unlock(&all->lock);
}

/* Drops pictures that nobody shows: the failed and cancelled ones, and the longest
 * unused ones until the rest fits. KEEP is the limit in bytes. */
static void trim_memory(Pictures *all, double keep) {
  pthread_mutex_lock(&all->lock);
  for (;;) {
    double sum = 0;
    Picture **oldest = NULL;
    for (Picture **at = &all->first; *at;) {
      Picture *p = *at;
      if (!p->users && p->done && (p->cancelled || p->job.problem[0])) {
        *at = p->next;
        release(p);
        continue;
      }
      if (!p->users && p->done) {
        sum += p->job.bytes ? (double)p->job.length : 0;
        if (!oldest || p->used < (*oldest)->used) {
          oldest = at;
        }
      }
      at = &p->next;
    }
    if (!oldest || sum <= keep) {
      break;
    }
    Picture *p = *oldest;
    *oldest = p->next;
    release(p);
  }
  pthread_mutex_unlock(&all->lock);
}

static ZxValue field(ZxRuntime *r, ZxValue object, const char *name) {
  return object.type == ZX_OBJECT ? zx_get(r, object, zx_utf8(r, name)) : zx_void();
}

static ZxValue item(ZxValue list, size_t index) {
  return list.type == ZX_ARRAY && index < list.heap->length ? list.heap->items[index]
                                                            : zx_void();
}

static char *text_of(ZxRuntime *r, ZxValue value) {
  size_t length;
  char *text = value.type == ZX_STRING ? zx_to_utf8_bytes(r, value, &length) : NULL;
  if (text && strlen(text) != length) {
    free(text);
    text = NULL;
  }
  return text;
}

/* Header lines from an object of names and values. */
static char *header_lines(ZxRuntime *r, ZxValue headers) {
  char *lines = copied("");
  if (headers.type != ZX_OBJECT) {
    return lines;
  }
  ZxValue names = zx_object_keys(r, headers);
  ZxRoots roots = {r->roots, &names, 1};
  r->roots = &roots;
  for (size_t i = 0; i < names.heap->length; i++) {
    char *name = text_of(r, item(names, i)),
         *value = text_of(r, zx_get(r, headers, item(names, i)));
    if (name && value && *name && !strpbrk(name, "\r\n:") && !strpbrk(value, "\r\n")) {
      size_t size = strlen(lines) + strlen(name) + strlen(value) + 4;
      char *longer = malloc(size);
      if (!longer) {
        zx_error("out of memory");
      }
      snprintf(longer, size, "%s%s: %s\n", lines, name, value);
      free(lines);
      lines = longer;
    }
    free(name);
    free(value);
  }
  r->roots = roots.parent;
  return lines;
}

static void start_worker(Pictures *all) {
  if (!all->idle && all->worker_count < WORKERS &&
      !pthread_create(&all->workers[all->worker_count], NULL, work, all)) {
    all->worker_count++;
  }
  if (!all->worker_count) {
    pthread_mutex_unlock(&all->lock);
    zx_error("cannot start a thread for pictures");
  }
  pthread_cond_signal(&all->work);
}

static void set(ZxRuntime *r, ZxValue object, const char *name, ZxValue value) {
  zx_set(r, object, zx_utf8(r, name), value);
}

/* What the program hears of a picture: its number, and how far it is or how it ended.
 */
static ZxValue news(Pictures *all, Picture *p) {
  ZxRuntime *r = all->runtime;
  ZxValue out = zx_object(r, NULL, NULL, 0);
  ZxRoots roots = {r->roots, &out, 1};
  r->roots = &roots;
  set(r, out, "id", zx_number(p->id));
  if (!p->done) {
    set(r, out, "loaded", zx_number(p->loaded));
    set(r, out, "total", zx_number(p->total));
    p->told_loaded = p->loaded;
  } else {
    p->told = 1;
    if (p->job.problem[0]) {
      set(r, out, "error", zx_utf8(r, p->job.problem));
    } else {
      set(r, out, "width", zx_number(p->info.width));
      set(r, out, "height", zx_number(p->info.height));
      set(r, out, "size",
          zx_number(p->file && p->total > 0 ? p->total : (double)p->job.length));
    }
  }
  r->roots = roots.parent;
  return out;
}

/* How far a picture is, for a new watcher. The others still hear of it. */
static ZxValue news_now(Pictures *all, ZxValue id) {
  pthread_mutex_lock(&all->lock);
  Picture *p = id.type == ZX_NUMBER ? find(all, (int)id.number) : NULL;
  ZxValue out = zx_void();
  if (p) {
    const int told = p->told;
    const double loaded = p->told_loaded;
    out = news(all, p);
    p->told = told;
    p->told_loaded = loaded;
  }
  pthread_mutex_unlock(&all->lock);
  return out;
}

static ZxValue open_picture(Pictures *all, ZxValue args) {
  ZxRuntime *r = all->runtime;
  char *address = text_of(r, item(args, 0)), *cache = text_of(r, item(args, 2));
  if (!address) {
    free(cache);
    return zx_void();
  }
  char *headers = header_lines(r, item(args, 1));
  CacheMode mode = !cache                             ? CACHE_DEFAULT
                   : !strcmp(cache, "reload")         ? CACHE_RELOAD
                   : !strcmp(cache, "only-if-cached") ? CACHE_ONLY
                                                      : CACHE_DEFAULT;
  free(cache);
  pthread_mutex_lock(&all->lock);
  Picture *p = all->first;
  while (p && (strcmp(p->address, address) || strcmp(p->headers, headers) ||
               p->cancelled || (p->done && p->job.problem[0]) || mode == CACHE_RELOAD ||
               (!p->users && !remote(p)))) {
    p = p->next;
  }
  if (p) {
    free(address);
    free(headers);
  } else {
    p = calloc(1, sizeof *p);
    if (!p || all->next_id >= ZX_IMAGE_SPAN - 1) {
      zx_error("too many pictures");
    }
    *p = (Picture){.id = all->base + ++all->next_id,
                   .address = address,
                   .headers = headers,
                   .mode = mode,
                   .total = -1,
                   .job = {.address = address, .headers = headers, .picture = p},
                   .next = all->first};
    all->first = p;
    Picture **last = &all->queue;
    while (*last) {
      last = &(*last)->waiting;
    }
    *last = p;
    start_worker(all);
  }
  p->users++;
  p->used = ++all->clock;
  ZxValue out = news(all, p);
  pthread_mutex_unlock(&all->lock);
  return out;
}

static void close_picture(Pictures *all, ZxValue id) {
  pthread_mutex_lock(&all->lock);
  Picture *p = id.type == ZX_NUMBER ? find(all, (int)id.number) : NULL;
  if (p && p->users > 0 && !--p->users && !p->done) {
    p->cancelled = 1;
    for (Picture **at = &all->queue; *at; at = &(*at)->waiting) {
      if (*at == p) {
        *at = p->waiting;
        p->done = 1;
        break;
      }
    }
  }
  pthread_mutex_unlock(&all->lock);
  trim_memory(all, MEMORY_LIMIT);
}

/* Which of these pictures got further since the program last heard of them. */
static ZxValue all_news(Pictures *all, ZxValue ids) {
  ZxRuntime *r = all->runtime;
  ZxValue out = zx_array(r, NULL, 0);
  ZxRoots roots = {r->roots, &out, 1};
  r->roots = &roots;
  pthread_mutex_lock(&all->lock);
  for (size_t i = 0; ids.type == ZX_ARRAY && i < ids.heap->length; i++) {
    ZxValue id = ids.heap->items[i];
    Picture *p = id.type == ZX_NUMBER ? find(all, (int)id.number) : NULL;
    if (p && (p->done ? !p->told : p->loaded != p->told_loaded)) {
      zx_array_push(r, out, news(all, p));
    }
  }
  pthread_mutex_unlock(&all->lock);
  r->roots = roots.parent;
  return out;
}

static ZxValue base64(Pictures *all, ZxValue id) {
  static const char digits[] =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  pthread_mutex_lock(&all->lock);
  Picture *p = id.type == ZX_NUMBER ? find(all, (int)id.number) : NULL;
  const PictureJob *job = p && usable(p) && read_whole(all, p) ? &p->job : NULL;
  char *text = job ? malloc((job->length + 2) / 3 * 4 + 1) : NULL;
  if (text) {
    char *out = text;
    const unsigned char *b = job->bytes;
    for (size_t i = 0; i < job->length; i += 3) {
      size_t left = job->length - i;
      unsigned bits = (unsigned)b[i] << 16 | (left > 1 ? (unsigned)b[i + 1] << 8 : 0) |
                      (left > 2 ? b[i + 2] : 0);
      *out++ = digits[bits >> 18];
      *out++ = digits[bits >> 12 & 63];
      *out++ = left > 1 ? digits[bits >> 6 & 63] : '=';
      *out++ = left > 2 ? digits[bits & 63] : '=';
    }
    *out = 0;
  }
  pthread_mutex_unlock(&all->lock);
  ZxValue result = text ? zx_utf8(all->runtime, text) : zx_null();
  free(text);
  return result;
}

/* {address: "memory" | "disk"} for the pictures that need no network. */
static ZxValue cached(Pictures *all, ZxValue addresses) {
  ZxRuntime *r = all->runtime;
  ZxValue out = zx_object(r, NULL, NULL, 0);
  ZxRoots roots = {r->roots, &out, 1};
  r->roots = &roots;
  for (size_t i = 0; addresses.type == ZX_ARRAY && i < addresses.heap->length; i++) {
    ZxValue name = addresses.heap->items[i];
    char *address = text_of(r, name);
    if (!address) {
      continue;
    }
    const char *where = NULL;
    pthread_mutex_lock(&all->lock);
    for (Picture *p = all->first; p && !where; p = p->next) {
      where =
          usable(p) && !*p->headers && !strcmp(p->address, address) ? "memory" : NULL;
    }
    pthread_mutex_unlock(&all->lock);
    Picture wanted = {.address = address, .headers = (char *)""};
    if (!where && all->folder && remote(&wanted)) {
      char *path = cache_path(all, &wanted);
      FILE *file = path ? fopen(path, "rb") : NULL;
      if (file) {
        where = same_text(file, address) ? "disk" : NULL;
        fclose(file);
      }
      free(path);
    }
    if (where) {
      zx_set(r, out, name, zx_utf8(r, where));
    }
    free(address);
  }
  r->roots = roots.parent;
  return out;
}

/* The size of a picture that comes with the app. */
static ZxValue resource_size(Pictures *all, ZxValue index) {
  ZxRuntime *r = all->runtime;
  ZxFolderPhoto info;
  if (index.type != ZX_NUMBER || index.number < 0 ||
      index.number >= r->program.resource_count) {
    return zx_null();
  }
  const ZxResource *resource = &r->program.resources[(uint32_t)index.number];
  if (zx_photo_inspect(resource->bytes, resource->length, &info)) {
    return zx_null();
  }
  ZxValue keys[] = {zx_utf8(r, "width"), zx_utf8(r, "height")};
  ZxValue values[] = {zx_number(info.width), zx_number(info.height)};
  return zx_object(r, keys, values, 2);
}

int pictures_request(Pictures *all, ZxValue request, ZxValue *result) {
  static const char head[] = "{\"op\":\"picture";
  if (request.type != ZX_STRING || request.heap->length < sizeof head) {
    return 0;
  }
  for (size_t i = 0; i < sizeof head - 1; i++) {
    if (request.heap->text[i] != (unsigned char)head[i]) {
      return 0;
    }
  }
  ZxRuntime *r = all->runtime;
  ZxValue values[] = {ziran_json_host_read(r, request).value, zx_void(), zx_void()};
  ZxRoots roots = {r->roots, values, 3};
  r->roots = &roots;
  char *op = text_of(r, field(r, values[0], "op"));
  ZxValue args = field(r, values[0], "args");
  values[1] = zx_null();
  if (!op) {
    values[1] = zx_void();
  } else if (!strcmp(op, "pictureOpen")) {
    values[1] = open_picture(all, args);
  } else if (!strcmp(op, "pictureNews")) {
    values[1] = all_news(all, item(args, 0));
  } else if (!strcmp(op, "pictureNow")) {
    values[1] = news_now(all, item(args, 0));
  } else if (!strcmp(op, "pictureClose")) {
    close_picture(all, item(args, 0));
  } else if (!strcmp(op, "pictureBase64")) {
    values[1] = base64(all, item(args, 0));
  } else if (!strcmp(op, "pictureCached")) {
    values[1] = cached(all, item(args, 0));
  } else if (!strcmp(op, "pictureSize")) {
    values[1] = resource_size(all, item(args, 0));
  } else if (!strcmp(op, "pictureClear")) {
    trim_memory(all, 0);
  }
  free(op);
  values[2] = zx_object(r, NULL, NULL, 0);
  set(r, values[2], "value", values[1]);
  ZiranJsonHostResult written = ziran_json_host_write(r, values[2]);
  r->roots = roots.parent;
  if (written.error) {
    zx_error("picture reply: %s", written.error);
  }
  *result = written.value;
  return 1;
}

Pictures *pictures_open(ZxRuntime *r, void *host, const char *cache_folder) {
  Pictures *all = calloc(1, sizeof *all);
  if (!all) {
    zx_error("cannot allocate the pictures service");
  }
  all->runtime = r;
  all->host = host;
  all->folder = cache_folder ? copied(cache_folder) : NULL;
  pthread_mutex_init(&all->lock, NULL);
  pthread_cond_init(&all->work, NULL);
  all->base = zx_image_provider(r, source, decoded, all);
  return all;
}

void pictures_close(Pictures *all) {
  pthread_mutex_lock(&all->lock);
  all->closing = 1;
  pthread_cond_broadcast(&all->work);
  pthread_mutex_unlock(&all->lock);
  for (int i = 0; i < all->worker_count; i++) {
    pthread_join(all->workers[i], NULL);
  }
  zx_image_provider_close(all->runtime, all);
  while (all->first) {
    Picture *p = all->first;
    all->first = p->next;
    release(p);
  }
  pthread_mutex_destroy(&all->lock);
  pthread_cond_destroy(&all->work);
  free(all->folder);
  free(all);
}
