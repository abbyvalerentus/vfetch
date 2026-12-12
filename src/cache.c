/* SPDX-License-Identifier: Unlicense */

#include "cache.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>

size_t validate_cache_metadata(FILE *metadata, uint64_t data_size) {
  uint64_t offset = 0;
  double last_pts = -1.0;
  size_t count = 0;
  FrameMetadata frame = {0};
  size_t bytes = 0;
  while ((bytes = fread(&frame, 1, sizeof(frame), metadata)) != 0) {
    if (bytes != sizeof(frame) || frame.offset != offset || frame.length == 0 ||
        frame.length > data_size - offset || !isfinite(frame.pts) ||
        frame.pts < 0.0 || frame.pts <= last_pts) {
      return 0;
    }
    offset += frame.length;
    last_pts = frame.pts;
    count++;
  }
  return !ferror(metadata) && offset == data_size ? count : 0;
}
