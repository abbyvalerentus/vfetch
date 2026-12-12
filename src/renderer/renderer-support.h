/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_RENDERER_SUPPORT_H
#define SRC_RENDERER_SUPPORT_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define MIN(lhs, rhs) ((lhs) < (rhs) ? (lhs) : (rhs))
#define MAX(lhs, rhs) ((lhs) > (rhs) ? (lhs) : (rhs))
#define CLAMP(value, lo, hi) MIN(MAX((value), (lo)), (hi))
#define ABS(value) ((value) < 0 ? -(value) : (value))
#define RENDERER_ASSERT_NAME(line) RENDERER_ASSERT_AT_LINE(line)
#define RENDERER_ASSERT_AT_LINE(line) renderer_assertion_##line
#define RENDERER_STATIC_ASSERT(condition)                                      \
  typedef char RENDERER_ASSERT_NAME(__LINE__)[(condition) ? 1 : -1]
#define RENDERER_RETURN_IF_INVALID(condition)                                  \
  do {                                                                         \
    if (!(condition)) {                                                        \
      return;                                                                  \
    }                                                                          \
  } while (false)
#define RENDERER_RETURN_VALUE_IF_INVALID(condition, value)                     \
  do {                                                                         \
    if (!(condition)) {                                                        \
      return (value);                                                          \
    }                                                                          \
  } while (false)
#define RENDERER_LOG(...) ((void)fprintf(stderr, __VA_ARGS__))

bool renderer_ref_live(const int *refs);
void renderer_ref_add(int *refs);
bool renderer_ref_drop(int *refs);
void renderer_ref_copy(void *dest, const void *src, size_t size);
void *renderer_try_allocate(size_t count, size_t width);
int renderer_processors(void);
uint16_t renderer_to_le16(uint16_t value);
uint32_t renderer_to_le32(uint32_t value);
uint32_t renderer_from_be32(uint32_t value);
const char *renderer_env_get(char *const *environment, const char *key);
char *renderer_join(const char *separator, const char *const *parts);

#endif /* SRC_RENDERER_SUPPORT_H */
