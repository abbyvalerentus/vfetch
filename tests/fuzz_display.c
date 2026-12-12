/* SPDX-License-Identifier: Unlicense */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "display_identification.h"
#include "fuzz.h"
#include "support.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  StringBuffer *name = string_new("");
  const unsigned int inches = read_display_identification(name, data, size);
  enum { MAX_NAME_LENGTH = 13, MAX_DIAGONAL_INCHES = 143 };
  assert(name->len <= MAX_NAME_LENGTH);
  assert(inches <= MAX_DIAGONAL_INCHES);
  (void)string_release(name, true);
  return 0;
}
