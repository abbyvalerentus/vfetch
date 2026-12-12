/* SPDX-License-Identifier: Unlicense AND MIT */

#include "display_identification.h"
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "support.h"

enum {
  BASE_BLOCK_LENGTH = 128,
  FIRST_DESCRIPTOR = 54,
  DESCRIPTOR_SIZE = 18,
  DESCRIPTOR_COUNT = 4,
  NAME_TAG = 0xfc,
  NAME_OFFSET = 5,
  MILLIMETERS_PER_CENTIMETER = 10
};

static bool valid_base_block(const uint8_t *bytes, size_t length) {
  static const uint8_t header[] = {0, 255, 255, 255, 255, 255, 255, 0};
  if (length < BASE_BLOCK_LENGTH || length % BASE_BLOCK_LENGTH != 0 ||
      memcmp(bytes, header, sizeof(header)) != 0) {
    return false;
  }
  unsigned int checksum = 0;
  for (size_t index = 0; index < BASE_BLOCK_LENGTH; ++index) {
    checksum += bytes[index];
  }
  enum { CHECKSUM_MASK = 0xff };
  return (checksum & CHECKSUM_MASK) == 0;
}

/* EDID model and size extraction follow upstream 2.72.0. */
static void append_display_name(StringBuffer *name, const uint8_t *bytes) {
  for (size_t index = 0; index < DESCRIPTOR_COUNT; ++index) {
    const uint8_t *descriptor =
        bytes + FIRST_DESCRIPTOR + (index * DESCRIPTOR_SIZE);
    if (descriptor[0] == 0 && descriptor[1] == 0 && descriptor[3] == NAME_TAG) {
      char label[DESCRIPTOR_SIZE - NAME_OFFSET + 1] = {0};
      for (size_t offset = NAME_OFFSET; offset < DESCRIPTOR_SIZE; ++offset) {
        const uint8_t character = descriptor[offset];
        if (character < ' ' || character > '~') {
          break;
        }
        label[offset - NAME_OFFSET] = (char)character;
      }
      char *trimmed = string_strip(label);
      if (*trimmed) {
        string_append(name, trimmed);
        return;
      }
    }
  }
  enum { VENDOR = 8, PRODUCT = 10, VENDOR_FIELD_MASK = 31, BYTE_SHIFT = 8 };
  const unsigned int vendor =
      ((unsigned int)bytes[VENDOR] << BYTE_SHIFT) | bytes[VENDOR + 1];
  const unsigned int product =
      ((unsigned int)bytes[PRODUCT + 1] << BYTE_SHIFT) | bytes[PRODUCT];
  enum { FIRST_LETTER_SHIFT = 10, SECOND_LETTER_SHIFT = 5 };
  const unsigned int letters[] = {
      (vendor >> FIRST_LETTER_SHIFT) & VENDOR_FIELD_MASK,
      (vendor >> SECOND_LETTER_SHIFT) & VENDOR_FIELD_MASK,
      vendor & VENDOR_FIELD_MASK};
  char vendor_name[(sizeof(letters) / sizeof(letters[0])) + 1] = {0};
  for (size_t index = 0; index < sizeof(letters) / sizeof(letters[0]);
       ++index) {
    if (!letters[index] || letters[index] > 'Z' - 'A' + 1U) {
      return;
    }
    vendor_name[index] = (char)('A' + letters[index] - 1U);
  }
  string_append_format(name, "%s%04X", vendor_name, product);
}

unsigned int read_display_identification(StringBuffer *name,
                                         const uint8_t *bytes,
                                         size_t length) {
  if (!valid_base_block(bytes, length)) {
    return 0;
  }
  append_display_name(name, bytes);
  enum {
    WIDTH_CM = 21,
    HEIGHT_CM = 22,
    WIDTH_MM = 66,
    HEIGHT_MM = 67,
    SIZE_HIGH_BITS = 68,
    HIGH_WIDTH_SHIFT = 4,
    HIGH_HEIGHT_SHIFT = 8
  };
  const int width = bytes[WIDTH_CM] * MILLIMETERS_PER_CENTIMETER;
  const int height = bytes[HEIGHT_CM] * MILLIMETERS_PER_CENTIMETER;
  if (!width || !height) {
    return 0;
  }
  const int detail_width =
      ((bytes[SIZE_HIGH_BITS] & 0xf0) << HIGH_WIDTH_SHIFT) + bytes[WIDTH_MM];
  const int detail_height =
      ((bytes[SIZE_HIGH_BITS] & 0x0f) << HIGH_HEIGHT_SHIFT) + bytes[HEIGHT_MM];
  const bool use_detail =
      abs(detail_width - width) < MILLIMETERS_PER_CENTIMETER &&
      abs(detail_height - height) < MILLIMETERS_PER_CENTIMETER;
  const double millimeters_per_inch = 25.4;
  const double inches = round(hypot(use_detail ? detail_width : width,
                                    use_detail ? detail_height : height) /
                              millimeters_per_inch);
  return (unsigned int)inches;
}
