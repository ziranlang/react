#ifndef ZIRAN_REACT_PICTURES_H
#define ZIRAN_REACT_PICTURES_H

#include "zx/runtime.h"
#include <stddef.h>

typedef struct Pictures Pictures;

/* What a worker reads: an address and its header lines, one "Name: value" each. */
typedef struct PictureJob {
  const char *address, *headers;
  unsigned char *bytes;
  size_t length, capacity;
  char problem[160];
  void *picture;
} PictureJob;

/* HOST is what the platform needs to open addresses, or NULL. */
Pictures *pictures_open(ZxRuntime *, void *host, const char *cache_folder);
void pictures_close(Pictures *);
/* Answers a request about pictures; returns 0 for any other. */
int pictures_request(Pictures *, ZxValue request, ZxValue *result);

/* The path that a file: address names, from malloc, or NULL. */
char *picture_file_path(const char *address);

/* For the platform, on a worker. Reads an address that isn't data: and returns 0 with a
 * problem written when it can't. */
int picture_fetch(void *host, PictureJob *);
/* For the platform, on a worker that stops. */
void picture_worker_ends(void *host);
/* The address answers with TOTAL bytes, or a number below 0 if it doesn't say. */
void picture_expects(PictureJob *, double total);
/* Whether somebody still waits for the picture. */
int picture_wanted(const PictureJob *);
/* Takes the next bytes. Returns 0 when nobody wants them any more or they are too many.
 */
int picture_receive(PictureJob *, const void *bytes, size_t length);

#endif
