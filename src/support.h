/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_SUPPORT_H
#define SRC_SUPPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __GNUC__
#  define ATTR_PRINTF_FORMAT(FMT_POS, ARG_POS)                                 \
    __attribute__((format(printf, FMT_POS, ARG_POS)))
#  define ATTR_CONST __attribute__((const))
#else
#  define ATTR_PRINTF_FORMAT(FMT_POS, ARG_POS)
#  define ATTR_CONST
#endif /* __GNUC__ */

enum { MICROSECONDS_PER_SECOND = 1000000, DECIMAL_BUFFER_SIZE = 64 };

#define MIN_VALUE(lhs, rhs) ((lhs) < (rhs) ? (lhs) : (rhs))
#define MAX_VALUE(lhs, rhs) ((lhs) > (rhs) ? (lhs) : (rhs))

typedef struct {
  char *str;
  size_t len;
  size_t capacity;
} StringBuffer;

typedef struct {
  char *message;
} ErrorDetail;

typedef struct {
  unsigned int len;
  size_t stride;
  void *data;
} DynamicArray;

typedef struct HashMap HashMap;

typedef struct {
  const HashMap *map;
  size_t next;
} HashMapIter;

enum {
  UNICODE_ALPHA = 1U,
  UNICODE_DIGIT = 2U,
  UNICODE_MARK = 4U,
  UNICODE_PRINT = 8U,
  UNICODE_WIDE = 16U,
  UNICODE_WIDE_CJK = 32U,
  UNICODE_ZERO_WIDTH = 64U,
  UNICODE_CONTROL = 128U,
  UNICODE_RIGHT_TO_LEFT = 256U
};

void *allocate_array(size_t count, size_t width, bool clear);
void *duplicate_memory(const void *source, size_t size);
char *duplicate_string(const char *source);
char *duplicate_substring(const char *source, size_t size);

StringBuffer *string_new(const char *text);
StringBuffer *string_append(StringBuffer *string, const char *text);
StringBuffer *string_append_char(StringBuffer *string, char byte);
StringBuffer *
string_append_len(StringBuffer *string, const char *text, size_t length);
StringBuffer *string_resize(StringBuffer *string, size_t length);
char *string_release(StringBuffer *string, bool release_text);
void string_append_format(StringBuffer *string, const char *format, ...)
    ATTR_PRINTF_FORMAT(2, 3);
char *format_text(const char *format, ...) ATTR_PRINTF_FORMAT(1, 2);

DynamicArray *array_new(size_t stride);
void array_append(DynamicArray *array, const void *values, unsigned int count);
void array_resize(DynamicArray *array, unsigned int count);
void array_free(DynamicArray *array);

HashMap *string_map_new(void);
HashMap *index_map_new(void (*free_value)(void *));
void *map_lookup(const HashMap *map, const char *key);
void *index_lookup(const HashMap *map, uint32_t key);
bool map_contains(const HashMap *map, const char *key);
void map_insert(HashMap *map, char *key, void *value);
void index_insert(HashMap *map, uint32_t key, void *value);
bool map_remove(HashMap *map, const char *key);
unsigned int map_size(const HashMap *map);
void map_iter_init(HashMapIter *iterator, const HashMap *map);
bool map_iter_next(HashMapIter *iterator, uint32_t *key, void **value);
const char **map_keys(const HashMap *map);
void map_free(HashMap *map);

char **string_split(const char *text, const char *delimiter, int max_parts);
size_t strings_count(char *const *strings);
void strings_free(char **strings);
char *string_strip(char *string);
bool string_has_prefix(const char *string, const char *prefix);
int ascii_compare(const char *left, const char *right);
int ascii_compare_n(const char *left, const char *right, size_t limit);
int ascii_lower(int character) ATTR_CONST;
double ascii_parse_double(const char *text, char **end);
char *
ascii_format_double(char *buffer, size_t size, int precision, double value);

void detail_set(ErrorDetail **detail, const char *format, ...)
    ATTR_PRINTF_FORMAT(2, 3);
void detail_free(ErrorDetail *detail);
void detail_clear(ErrorDetail **detail);

uint32_t utf8_codepoint(const char *text);
uint32_t utf8_read(const char *text, ptrdiff_t length);
const char *utf8_next(const char *text);
bool utf8_validate(const char *text, ptrdiff_t length, const char **end);
int utf8_encode(uint32_t codepoint, char *result);
unsigned int unicode_character_flags(uint32_t codepoint);

#endif /* SRC_SUPPORT_H */
