/* SPDX-License-Identifier: Unlicense */

#include "support.h"
#include <limits.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
  INITIAL_STRING_CAPACITY = 32,
  STRING_HASH_SEED = 5381U,
  STRING_HASH_MULTIPLIER = 33U,
  MAP_BUCKET_MULTIPLIER = 11U,
  MAP_MIN_CAPACITY = 8U,
  MAP_MIN_MODULUS = 7U,
  MAP_RESIZE_LOAD_DIVISOR = 16U,
  UTF8_ASCII_LIMIT = 0x80U,
  UTF8_TWO_BYTE_LEAD_MIN = 0xC2U,
  UTF8_TWO_BYTE_LEAD_MAX = 0xDFU,
  UTF8_THREE_BYTE_LEAD_MIN = 0xE0U,
  UTF8_THREE_BYTE_LEAD_MAX = 0xEFU,
  UTF8_FOUR_BYTE_LEAD_MIN = 0xF0U,
  UTF8_FOUR_BYTE_LEAD_MAX = 0xF4U,
  UTF8_CONTINUATION_MASK = 0xC0U,
  UTF8_CONTINUATION_PREFIX = 0x80U,
  UTF8_CONTINUATION_PAYLOAD_MASK = 0x3FU,
  UTF8_CONTINUATION_PAYLOAD_BITS = 6U,
  UTF8_THREE_BYTE_MIN = 0x800U,
  UTF8_FOUR_BYTE_MIN = 0x10000U,
  UNICODE_SCALAR_MAX = 0x10FFFFU,
  UNICODE_SURROGATE_MIN = 0xD800U,
  UNICODE_SURROGATE_MAX = 0xDFFFU,
};

typedef struct {
  uint32_t hash;
  uint32_t index;
  char *key;
  void *value;
} HashMapEntry;

struct HashMap {
  HashMapEntry *entries;
  size_t capacity;
  uint32_t modulus;
  unsigned int size;
  unsigned int used;
  void (*free_value)(void *);
};

void *allocate_array(size_t count, size_t width, bool clear) {
  if (width != 0U && count > SIZE_MAX / width) {
    abort();
  }
  const size_t bytes = count * width;
  if (bytes == 0U) {
    return NULL;
  }
  void *memory = clear ? calloc(count, width) : malloc(bytes);
  if (memory == NULL) {
    abort();
  }
  return memory;
}

static void *resize_memory(void *memory, size_t bytes) {
  void *updated = realloc(memory, bytes);
  if (updated == NULL && bytes != 0U) {
    abort();
  }
  return updated;
}

void *duplicate_memory(const void *source, size_t size) {
  if (source == NULL || size == 0U) {
    return NULL;
  }
  return memcpy(allocate_array(size, 1U, false), source, size);
}

char *duplicate_substring(const char *source, size_t size) {
  if (source == NULL) {
    return NULL;
  }
  if (size == SIZE_MAX) {
    abort();
  }
  size_t count = 0U;
  while (count < size && source[count] != '\0') {
    ++count;
  }
  char *copy = allocate_array(count + 1U, 1U, false);
  memcpy(copy, source, count);
  copy[count] = '\0';
  return copy;
}

char *duplicate_string(const char *source) {
  return source == NULL ? NULL : duplicate_memory(source, strlen(source) + 1U);
}

static void reserve_string(StringBuffer *string, size_t length) {
  if (length == SIZE_MAX) {
    abort();
  }
  if (length < string->capacity) {
    return;
  }
  size_t capacity =
      string->capacity == 0U ? INITIAL_STRING_CAPACITY : string->capacity;
  while (capacity <= length && capacity <= SIZE_MAX / 2U) {
    capacity *= 2U;
  }
  if (capacity <= length) {
    capacity = length + 1U;
  }
  string->str = resize_memory(string->str, capacity);
  string->capacity = capacity;
}

StringBuffer *string_new(const char *text) {
  StringBuffer *string = allocate_array(1U, sizeof(*string), true);
  return string_append(string, text == NULL ? "" : text);
}

StringBuffer *
string_append_len(StringBuffer *string, const char *text, size_t length) {
  if (length > SIZE_MAX - string->len) {
    abort();
  }
  const size_t end = string->len + length;
  reserve_string(string, end);
  if (length != 0U) {
    memcpy(&string->str[string->len], text, length);
  }
  string->str[end] = '\0';
  string->len = end;
  return string;
}

StringBuffer *string_append(StringBuffer *string, const char *text) {
  return string_append_len(string, text, strlen(text));
}

StringBuffer *string_append_char(StringBuffer *string, char byte) {
  return string_append_len(string, &byte, 1U);
}

StringBuffer *string_resize(StringBuffer *string, size_t length) {
  reserve_string(string, length);
  string->str[length] = '\0';
  string->len = length;
  return string;
}

char *string_release(StringBuffer *string, bool release_text) {
  if (string == NULL) {
    return NULL;
  }
  char *text = string->str;
  free(string);
  if (release_text) {
    free(text);
    return NULL;
  }
  return text;
}

static char *format_string(const char *format, va_list args)
    ATTR_PRINTF_FORMAT(1, 0);

static char *format_string(const char *format, va_list args) {
  va_list copy;
  va_copy(copy, args);
  const int length = vsnprintf(NULL, 0U, format, copy);
  va_end(copy);
  if (length < 0) {
    return duplicate_string("");
  }
  const size_t size = (size_t)length + 1U;
  char *text = allocate_array(size, 1U, false);
  (void)vsnprintf(text, size, format, args);
  return text;
}

void string_append_format(StringBuffer *string, const char *format, ...) {
  va_list args;
  va_start(args, format);
  char *text = format_string(format, args);
  va_end(args);
  (void)string_append(string, text);
  free(text);
}

char *format_text(const char *format, ...) {
  va_list args;
  va_start(args, format);
  char *text = format_string(format, args);
  va_end(args);
  return text;
}

DynamicArray *array_new(size_t stride) {
  DynamicArray *array = allocate_array(1U, sizeof(*array), true);
  array->stride = stride;
  return array;
}

void array_resize(DynamicArray *array, unsigned int count) {
  if (array->stride == 0U || (size_t)count > SIZE_MAX / array->stride) {
    abort();
  }
  if (count == 0U) {
    free(array->data);
    array->data = NULL;
  } else {
    array->data = resize_memory(array->data, (size_t)count * array->stride);
  }
  array->len = count;
}

void array_append(DynamicArray *array, const void *values, unsigned int count) {
  if (count == 0U) {
    return;
  }
  if (values == NULL || count > UINT_MAX - array->len) {
    abort();
  }
  const unsigned int offset = array->len;
  array_resize(array, array->len + count);
  if (array->data == NULL) {
    abort();
  }
  unsigned char *bytes = array->data;
  memcpy(bytes + ((size_t)offset * array->stride),
         values,
         (size_t)count * array->stride);
}

void array_free(DynamicArray *array) {
  free(array->data);
  free(array);
}

static uint32_t hash_key(const char *key, uint32_t index) {
  if (key != NULL) {
    index = STRING_HASH_SEED;
    for (const unsigned char *byte = (const unsigned char *)key; *byte != 0U;
         ++byte) {
      index = (index * STRING_HASH_MULTIPLIER) + *byte;
    }
  }
  return index < 2U ? 2U : index;
}

static size_t first_bucket(const HashMap *map, uint32_t hash) {
  return (size_t)((hash * MAP_BUCKET_MULTIPLIER) % map->modulus);
}

static size_t
find_entry(const HashMap *map, const char *key, uint32_t index, uint32_t hash) {
  const size_t mask = map->capacity - 1U;
  size_t offset = first_bucket(map, hash);
  size_t available = map->capacity;
  size_t step = 0U;
  while (map->entries[offset].hash != 0U) {
    const HashMapEntry *entry = &map->entries[offset];
    if (entry->hash == hash &&
        ((key == NULL && entry->index == index) ||
         (key != NULL && strcmp(key, entry->key) == 0))) {
      return offset;
    }
    if (available == map->capacity && entry->hash == 1U) {
      available = offset;
    }
    ++step;
    offset = (offset + step) & mask;
  }
  return available == map->capacity ? offset : available;
}

static void resize_map(HashMap *map) {
  static const uint32_t modulus[] = {
      1U,          2U,          3U,        7U,         13U,        31U,
      61U,         127U,        251U,      509U,       1021U,      2039U,
      4093U,       8191U,       16381U,    32749U,     65521U,     131071U,
      262139U,     524287U,     1048573U,  2097143U,   4194301U,   8388593U,
      16777213U,   33554393U,   67108859U, 134217689U, 268435399U, 536870909U,
      1073741789U, 2147483647U,
  };
  const size_t old_capacity = map->capacity;
  const size_t target = (size_t)map->size + (map->size / 3U);
  size_t capacity = MAP_MIN_CAPACITY;
  size_t shift = 3U;
  while (capacity <= target) {
    if (capacity > SIZE_MAX / 2U ||
        shift + 1U >= sizeof(modulus) / sizeof(modulus[0])) {
      abort();
    }
    capacity *= 2U;
    ++shift;
  }
  const size_t working_capacity = MAX_VALUE(capacity, old_capacity);
  HashMapEntry *working =
      allocate_array(working_capacity, sizeof(*working), true);
  memcpy(working, map->entries, old_capacity * sizeof(*working));
  free(map->entries);
  bool *placed = allocate_array(working_capacity, sizeof(*placed), true);
  map->entries = working;
  map->capacity = capacity;
  map->modulus = modulus[shift];
  const size_t mask = capacity - 1U;
  for (size_t index = 0U; index < old_capacity; ++index) {
    if (placed[index]) {
      continue;
    }

    HashMapEntry moving = working[index];
    working[index] = (HashMapEntry){0};
    while (moving.hash >= 2U) {
      size_t destination = first_bucket(map, moving.hash);
      size_t step = 0U;
      while (placed[destination]) {
        destination = (destination + ++step) & mask;
      }
      placed[destination] = true;
      const HashMapEntry displaced = working[destination];
      working[destination] = moving;
      moving = displaced;
    }
  }
  free(placed);
  map->used = map->size;
}

static void update_map_capacity(HashMap *map) {
  if ((map->capacity > MAP_MIN_CAPACITY && map->capacity / 4U > map->size) ||
      map->capacity <=
          (size_t)map->used + (map->used / MAP_RESIZE_LOAD_DIVISOR)) {
    resize_map(map);
  }
}

HashMap *index_map_new(void (*free_value)(void *)) {
  HashMap *map = allocate_array(1U, sizeof(*map), true);
  map->capacity = MAP_MIN_CAPACITY;
  map->modulus = MAP_MIN_MODULUS;
  map->entries = allocate_array(map->capacity, sizeof(*map->entries), true);
  map->free_value = free_value;
  return map;
}

HashMap *string_map_new(void) {
  return index_map_new(free);
}

static const HashMapEntry *
lookup(const HashMap *map, const char *key, uint32_t index) {
  const uint32_t hash = hash_key(key, index);
  const HashMapEntry *entry = &map->entries[find_entry(map, key, index, hash)];
  return entry->hash >= 2U ? entry : NULL;
}

void *map_lookup(const HashMap *map, const char *key) {
  const HashMapEntry *entry = lookup(map, key, 0U);
  return entry == NULL ? NULL : entry->value;
}

void *index_lookup(const HashMap *map, uint32_t key) {
  const HashMapEntry *entry = lookup(map, NULL, key);
  return entry == NULL ? NULL : entry->value;
}

bool map_contains(const HashMap *map, const char *key) {
  return lookup(map, key, 0U) != NULL;
}

static void free_entry(const HashMap *map, const HashMapEntry *entry) {
  free(entry->key);
  if (map->free_value != NULL) {
    map->free_value(entry->value);
  }
}

static void insert_entry(HashMap *map, char *key, uint32_t index, void *value) {
  const uint32_t hash = hash_key(key, index);
  HashMapEntry *entry = &map->entries[find_entry(map, key, index, hash)];
  if (entry->hash >= 2U) {
    free_entry(map, entry);
  } else {
    ++map->size;
    if (entry->hash == 0U) {
      ++map->used;
    }
  }
  *entry =
      (HashMapEntry){.hash = hash, .index = index, .key = key, .value = value};
  update_map_capacity(map);
}

void map_insert(HashMap *map, char *key, void *value) {
  insert_entry(map, key, 0U, value);
}

void index_insert(HashMap *map, uint32_t key, void *value) {
  insert_entry(map, NULL, key, value);
}

bool map_remove(HashMap *map, const char *key) {
  HashMapEntry *entry =
      &map->entries[find_entry(map, key, 0U, hash_key(key, 0U))];
  if (entry->hash < 2U) {
    return false;
  }
  free_entry(map, entry);
  *entry = (HashMapEntry){.hash = 1U};
  --map->size;
  update_map_capacity(map);
  return true;
}

unsigned int map_size(const HashMap *map) {
  return map->size;
}

void map_iter_init(HashMapIter *iterator, const HashMap *map) {
  *iterator = (HashMapIter){.map = map, .next = 0U};
}

bool map_iter_next(HashMapIter *iterator, uint32_t *key, void **value) {
  while (iterator->next < iterator->map->capacity) {
    const HashMapEntry *entry = &iterator->map->entries[iterator->next++];
    if (entry->hash >= 2U) {
      *key = entry->index;
      *value = entry->value;
      return true;
    }
  }
  return false;
}

const char **map_keys(const HashMap *map) {
  const char **keys =
      (const char **)allocate_array(map->size, sizeof(*keys), false);
  size_t count = 0U;
  for (size_t offset = 0U; offset < map->capacity; ++offset) {
    if (map->entries[offset].hash >= 2U) {
      keys[count++] = map->entries[offset].key;
    }
  }
  return keys;
}

void map_free(HashMap *map) {
  for (size_t offset = 0U; offset < map->capacity; ++offset) {
    if (map->entries[offset].hash >= 2U) {
      free_entry(map, &map->entries[offset]);
    }
  }
  free(map->entries);
  free(map);
}

char **string_split(const char *text, const char *delimiter, int max_parts) {
  if (*text == '\0') {
    return (char **)allocate_array(1U, sizeof(char *), true);
  }
  const size_t stride = strlen(delimiter);
  const size_t limit = max_parts > 0 ? (size_t)max_parts : SIZE_MAX;
  size_t count = 1U;
  for (const char *match = stride == 0U ? NULL : strstr(text, delimiter);
       match != NULL && count < limit;
       match = strstr(match + stride, delimiter)) {
    ++count;
  }
  char **parts = (char **)allocate_array(count + 1U, sizeof(*parts), true);
  for (size_t index = 0U; index + 1U < count; ++index) {
    const char *match = strstr(text, delimiter);
    parts[index] = duplicate_substring(text, (size_t)(match - text));
    text = match + stride;
  }
  parts[count - 1U] = duplicate_string(text);
  return parts;
}

size_t strings_count(char *const *strings) {
  size_t count = 0U;
  if (strings != NULL) {
    while (strings[count] != NULL) {
      ++count;
    }
  }
  return count;
}

void strings_free(char **strings) {
  if (strings != NULL) {
    for (size_t index = 0U; strings[index] != NULL; ++index) {
      free(strings[index]);
    }
    free((void *)strings);
  }
}

static bool ascii_space(char byte) {
  return byte == ' ' || (byte >= '\t' && byte <= '\r');
}

char *string_strip(char *string) {
  const char *start = string;
  while (ascii_space(*start)) {
    ++start;
  }
  size_t length = strlen(start);
  while (length > 0U && ascii_space(start[length - 1U])) {
    --length;
  }
  memmove(string, start, length);
  string[length] = '\0';
  return string;
}

bool string_has_prefix(const char *string, const char *prefix) {
  return strncmp(string, prefix, strlen(prefix)) == 0;
}

int ascii_lower(int character) {
  return character >= 'A' && character <= 'Z' ? character + ('a' - 'A')
                                              : character;
}

int ascii_compare_n(const char *left, const char *right, size_t limit) {
  for (size_t index = 0U; index < limit; ++index) {
    const int difference = ascii_lower((unsigned char)left[index]) -
                           ascii_lower((unsigned char)right[index]);
    if (difference != 0 || left[index] == '\0') {
      return difference;
    }
  }
  return 0;
}

int ascii_compare(const char *left, const char *right) {
  return ascii_compare_n(left, right, SIZE_MAX);
}

double ascii_parse_double(const char *text, char **end) {
  /* The application leaves the process in its initial C locale. */
  return strtod(text, end);
}

char *
ascii_format_double(char *buffer, size_t size, int precision, double value) {
  const int written = snprintf(buffer, size, "%.*f", precision, value);
  return written < 0 ? NULL : buffer;
}

void detail_set(ErrorDetail **detail, const char *format, ...) {
  if (detail == NULL || *detail != NULL) {
    return;
  }
  ErrorDetail *error = allocate_array(1U, sizeof(*error), false);
  va_list args;
  va_start(args, format);
  error->message = format_string(format, args);
  va_end(args);
  *detail = error;
}

void detail_free(ErrorDetail *detail) {
  if (detail != NULL) {
    free(detail->message);
    free(detail);
  }
}

void detail_clear(ErrorDetail **detail) {
  detail_free(*detail);
  *detail = NULL;
}

static unsigned int utf8_length(unsigned char lead) {
  if (lead < UTF8_ASCII_LIMIT) {
    return 1U;
  }
  if (lead >= UTF8_TWO_BYTE_LEAD_MIN && lead <= UTF8_TWO_BYTE_LEAD_MAX) {
    return 2U;
  }
  if (lead >= UTF8_THREE_BYTE_LEAD_MIN && lead <= UTF8_THREE_BYTE_LEAD_MAX) {
    return 3U;
  }
  return lead >= UTF8_FOUR_BYTE_LEAD_MIN && lead <= UTF8_FOUR_BYTE_LEAD_MAX
             ? 4U
             : 0U;
}

uint32_t utf8_read(const char *text, ptrdiff_t length) {
  if (length == 0) {
    return UINT32_MAX - 1U;
  }
  const unsigned char lead = (unsigned char)*text;
  const unsigned int width = utf8_length(lead);
  if (width == 0U) {
    return UINT32_MAX;
  }
  if (width == 1U) {
    return lead == 0U && length > 0 ? UINT32_MAX - 1U : lead;
  }
  if (length > 0 && (size_t)length < width) {
    return UINT32_MAX - 1U;
  }
  uint32_t result = lead & ((UTF8_ASCII_LIMIT - 1U) >> width);
  for (unsigned int index = 1U; index < width; ++index) {
    const unsigned char byte = (unsigned char)text[index];
    if (byte == 0U) {
      return UINT32_MAX - 1U;
    }
    if ((byte & UTF8_CONTINUATION_MASK) != UTF8_CONTINUATION_PREFIX) {
      return UINT32_MAX;
    }
    result = (result << UTF8_CONTINUATION_PAYLOAD_BITS) |
             (byte & UTF8_CONTINUATION_PAYLOAD_MASK);
  }
  static const uint32_t minimum[] = {
      0U, 0U, UTF8_ASCII_LIMIT, UTF8_THREE_BYTE_MIN, UTF8_FOUR_BYTE_MIN};
  if (result < minimum[width] || result > UNICODE_SCALAR_MAX ||
      (result >= UNICODE_SURROGATE_MIN && result <= UNICODE_SURROGATE_MAX)) {
    return UINT32_MAX;
  }
  return result;
}

uint32_t utf8_codepoint(const char *text) {
  return utf8_read(text, -1);
}

const char *utf8_next(const char *text) {
  const unsigned int width = utf8_length((unsigned char)*text);
  return text + (width == 0U ? 1U : width);
}

bool utf8_validate(const char *text, ptrdiff_t length, const char **end) {
  while ((length < 0 && *text != '\0') || length > 0) {
    if (utf8_read(text, length) > UNICODE_SCALAR_MAX) {
      if (end != NULL) {
        *end = text;
      }
      return false;
    }
    const char *next = utf8_next(text);
    if (length > 0) {
      length -= next - text;
    }
    text = next;
  }
  if (end != NULL) {
    *end = text;
  }
  return true;
}

int utf8_encode(uint32_t codepoint, char *result) {
  if (codepoint < UTF8_ASCII_LIMIT) {
    result[0] = (char)codepoint;
    return 1;
  }
  int count = 2;
  if (codepoint >= UTF8_FOUR_BYTE_MIN) {
    count = 4;
  } else if (codepoint >= UTF8_THREE_BYTE_MIN) {
    count = 3;
  }
  for (int index = count - 1; index > 0; --index) {
    result[index] = (char)(UTF8_CONTINUATION_PREFIX |
                           (codepoint & UTF8_CONTINUATION_PAYLOAD_MASK));
    codepoint >>= UTF8_CONTINUATION_PAYLOAD_BITS;
  }
  const unsigned int prefix =
      ((unsigned int)UINT8_MAX
       << ((unsigned int)CHAR_BIT - (unsigned int)count)) &
      (unsigned int)UINT8_MAX;
  result[0] = (char)(prefix | codepoint);
  return count;
}
