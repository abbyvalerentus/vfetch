/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2021-2025 Hans Petter Jansson
 *
 * This file is part of Chafa, a program that shows pictures on text terminals.
 *
 * Chafa is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published
 * by the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Chafa is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with Chafa.  If not, see <http://www.gnu.org/licenses/>. */

#include "internal/base64.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "support.h"

enum {
  GROUP_BYTES = 3,
  GROUP_CHARACTERS = 4,
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
  BASE64_SYMBOL_BITS = 6,
  BASE64_SYMBOL_MASK = (1 << BASE64_SYMBOL_BITS) - 1,
};

static const char BASE64_DICT[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                  "abcdefghijklmnopqrstuvwxyz"
                                  "0123456789+/";

void base64_init(Base64 *base64) {
  memset(base64, 0, sizeof(*base64));
}

void base64_deinit(Base64 *base64) {
  memset(base64, 0, sizeof(*base64));
  base64->buf_len = -1;
}

static void encode_group(char *output, const uint8_t *input) {
  const uint32_t bytes = ((uint32_t)input[0] << PACKED_BYTE_2_SHIFT) |
                         ((uint32_t)input[1] << CHAR_BIT) | input[2];
  output[0] =
      BASE64_DICT[(bytes >> (3 * BASE64_SYMBOL_BITS)) & BASE64_SYMBOL_MASK];
  output[1] =
      BASE64_DICT[(bytes >> (2 * BASE64_SYMBOL_BITS)) & BASE64_SYMBOL_MASK];
  output[2] = BASE64_DICT[(bytes >> BASE64_SYMBOL_BITS) & BASE64_SYMBOL_MASK];
  output[3] = BASE64_DICT[bytes & BASE64_SYMBOL_MASK];
}

void base64_encode(Base64 *base64,
                   StringBuffer *output,
                   const void *input,
                   size_t in_len) {
  const uint8_t *in_u8 = input;
  if (base64->buf_len < 0 || in_len == 0U) {
    return;
  }
  const size_t buffered = (size_t)base64->buf_len;
  const size_t groups =
      (in_len / GROUP_BYTES) +
      ((in_len % GROUP_BYTES) + buffered >= GROUP_BYTES ? 1U : 0U);
  if (groups == 0U) {
    memcpy(base64->buf + base64->buf_len, in_u8, in_len);
    base64->buf_len += (int)in_len;
    return;
  }
  const size_t offset = output->len;
  if (groups > (SIZE_MAX - offset) / GROUP_CHARACTERS) {
    abort();
  }
  (void)string_resize(output, offset + (groups * GROUP_CHARACTERS));
  char *destination = output->str + offset;

  if (buffered != 0U) {
    const size_t needed = GROUP_BYTES - buffered;
    uint8_t group[GROUP_BYTES];
    memcpy(group, base64->buf, buffered);
    memcpy(group + buffered, in_u8, needed);
    encode_group(destination, group);
    destination += GROUP_CHARACTERS;
    in_u8 += needed;
    in_len -= needed;
  }
  while (in_len >= GROUP_BYTES) {
    encode_group(destination, in_u8);
    destination += GROUP_CHARACTERS;
    in_u8 += GROUP_BYTES;
    in_len -= GROUP_BYTES;
  }
  memcpy(base64->buf, in_u8, in_len);
  base64->buf_len = (int)in_len;
}

void base64_encode_end(Base64 *base64, StringBuffer *output) {
  if (base64->buf_len > 0) {
    const size_t buffered = (size_t)base64->buf_len;
    uint8_t group[GROUP_BYTES] = {0};
    char encoded[GROUP_CHARACTERS];
    memcpy(group, base64->buf, buffered);
    encode_group(encoded, group);
    for (size_t index = buffered + 1U; index < sizeof(encoded); ++index) {
      encoded[index] = '=';
    }
    (void)string_append_len(output, encoded, sizeof(encoded));
  }
  base64->buf_len = 0;
}
