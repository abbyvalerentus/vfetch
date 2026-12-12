/* SPDX-License-Identifier: Unlicense */

#include "renderer-support.h"
#include <limits.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "support.h"

static pthread_mutex_t *renderer_ref_lock(void) {
  static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
  return &mutex;
}

bool renderer_ref_live(const int *refs) {
  pthread_mutex_t *mutex = renderer_ref_lock();
  (void)pthread_mutex_lock(mutex);
  const bool live = *refs > 0;
  (void)pthread_mutex_unlock(mutex);
  return live;
}

void renderer_ref_add(int *refs) {
  pthread_mutex_t *mutex = renderer_ref_lock();
  (void)pthread_mutex_lock(mutex);
  if (*refs == INT_MAX) {
    abort();
  }
  if (*refs > 0) {
    ++*refs;
  }
  (void)pthread_mutex_unlock(mutex);
}

bool renderer_ref_drop(int *refs) {
  pthread_mutex_t *mutex = renderer_ref_lock();
  (void)pthread_mutex_lock(mutex);
  bool last = false;
  if (*refs > 0) {
    --*refs;
    last = *refs == 0;
  }
  (void)pthread_mutex_unlock(mutex);
  return last;
}

/* The source may contain live reference counts, including embedded objects. */
void renderer_ref_copy(void *dest, const void *src, size_t size) {
  pthread_mutex_t *mutex = renderer_ref_lock();
  (void)pthread_mutex_lock(mutex);
  memcpy(dest, src, size);
  (void)pthread_mutex_unlock(mutex);
}

void *renderer_try_allocate(size_t count, size_t width) {
  if (width == 0U || count > SIZE_MAX / width) {
    return NULL;
  }
  return malloc(count * width);
}

int renderer_processors(void) {
  const long processors = sysconf(_SC_NPROCESSORS_ONLN);
  if (processors <= 0L) {
    return 1;
  }
  return processors > INT_MAX ? INT_MAX : (int)processors;
}

uint16_t renderer_to_le16(uint16_t value) {
  const unsigned char bytes[] = {(unsigned char)value,
                                 (unsigned char)(value >> 8U)};
  uint16_t encoded = 0U;
  memcpy(&encoded, bytes, sizeof(encoded));
  return encoded;
}

uint32_t renderer_to_le32(uint32_t value) {
  const unsigned char bytes[] = {(unsigned char)value,
                                 (unsigned char)(value >> 8U),
                                 (unsigned char)(value >> 16U),
                                 (unsigned char)(value >> 24U)};
  uint32_t encoded = 0U;
  memcpy(&encoded, bytes, sizeof(encoded));
  return encoded;
}

uint32_t renderer_from_be32(uint32_t value) {
  unsigned char bytes[sizeof(value)] = {0U};
  memcpy(bytes, &value, sizeof(bytes));
  uint32_t decoded = 0U;
  for (size_t index = 0; index < sizeof(bytes); ++index) {
    decoded = (decoded << CHAR_BIT) | bytes[index];
  }
  return decoded;
}

const char *renderer_env_get(char *const *environment, const char *key) {
  if (environment != NULL) {
    const size_t length = strlen(key);
    for (size_t index = 0U; environment[index] != NULL; ++index) {
      const char *entry = environment[index];
      if (strncmp(entry, key, length) == 0 && entry[length] == '=') {
        return &entry[length + 1U];
      }
    }
  }
  return NULL;
}

char *renderer_join(const char *separator, const char *const *parts) {
  StringBuffer *joined = string_new(NULL);
  for (size_t index = 0U; parts[index] != NULL; ++index) {
    if (index != 0U) {
      (void)string_append(joined, separator);
    }
    (void)string_append(joined, parts[index]);
  }
  return string_release(joined, false);
}
