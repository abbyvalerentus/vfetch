/* SPDX-License-Identifier: Unlicense */

#ifndef TESTS_TEMPORARY_STREAM_H
#define TESTS_TEMPORARY_STREAM_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "platform.h"

static FILE *temporary_stream(void) {
  const char *directory = getenv("TMPDIR");
  char *path = path_join((PathParts){
      .base = directory == NULL || *directory == '\0' ? "/tmp" : directory,
      .component = "test-stream.XXXXXX"});
  const int descriptor = temporary_file(path);
  const bool unlinked = descriptor >= 0 && unlink(path) == 0;
  free(path);
  FILE *stream = unlinked ? fdopen(descriptor, "w+b") : NULL;
  if (stream == NULL && descriptor >= 0) {
    (void)close(descriptor);
  }
  return stream;
}

#endif /* TESTS_TEMPORARY_STREAM_H */
