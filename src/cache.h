/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__CACHE_H
#define SRC__CACHE_H

#include <stdint.h>
#include <stdio.h>

typedef struct FrameMetadata {
  uint64_t offset;
  uint64_t length;
  double pts;
} FrameMetadata;

size_t validate_cache_metadata(FILE *metadata, uint64_t data_size);

#endif /* SRC__CACHE_H */
