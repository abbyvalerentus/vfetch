/* SPDX-License-Identifier: Unlicense */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fuzz.h"
#include "src/cache.h"
#include "temporary_stream.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  enum { MAX_INPUT_BYTES = 4096 };
  uint64_t payload = 0;
  if (size < sizeof(payload) || size > MAX_INPUT_BYTES) {
    return 0;
  }
  memcpy(&payload, data, sizeof(payload));
  const size_t metadata_size = size - sizeof(payload);
  FILE *stream = temporary_stream();
  if (!stream) {
    abort();
  }
  if (fwrite(data + sizeof(payload), 1U, metadata_size, stream) !=
          metadata_size ||
      fseek(stream, 0L, SEEK_SET) != 0) {
    abort();
  }
  size_t frames = validate_cache_metadata(stream, payload);
  if (frames != 0 && (metadata_size != frames * sizeof(FrameMetadata))) {
    abort();
  }
  if (fclose(stream) != 0) {
    abort();
  }
  return 0;
}
