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

#include "internal/string-util.h"
#include <limits.h>
#include <string.h>
#include "renderer-support.h"

/* Generate a const table of the ASCII decimal numbers 0..255, avoiding leading
 * zeroes. Each entry is exactly 4 bytes. The strings are not zero-terminated;
 * instead their lengths are stored in the 4th byte, potentially leaving a gap
 * between the string and the length.
 *
 * This allows us to fetch a string using fixed-length memcpy() followed by
 * incrementing the target pointer. We copy all four bytes (32 bits) in the
 * hope that the compiler will generate register-wide loads and stores where
 * alignment is not an issue.
 *
 * The idea is to speed up printing for decimal numbers in this range (common
 * with palette indexes and color channels) at the cost of exactly 1kiB in the
 * executable.
 *
 * We require C99 due to __VA_ARGS__ and designated init but use no extensions.
 */

#define GEN_1(len, ...) {__VA_ARGS__, [3] = len}

#define GEN_10(len, ...)                                                       \
  GEN_1(len, __VA_ARGS__, '0'), GEN_1(len, __VA_ARGS__, '1'),                  \
      GEN_1(len, __VA_ARGS__, '2'), GEN_1(len, __VA_ARGS__, '3'),              \
      GEN_1(len, __VA_ARGS__, '4'), GEN_1(len, __VA_ARGS__, '5'),              \
      GEN_1(len, __VA_ARGS__, '6'), GEN_1(len, __VA_ARGS__, '7'),              \
      GEN_1(len, __VA_ARGS__, '8'), GEN_1(len, __VA_ARGS__, '9')

#define GEN_100(len, ...)                                                      \
  GEN_10(len, __VA_ARGS__, '0'), GEN_10(len, __VA_ARGS__, '1'),                \
      GEN_10(len, __VA_ARGS__, '2'), GEN_10(len, __VA_ARGS__, '3'),            \
      GEN_10(len, __VA_ARGS__, '4'), GEN_10(len, __VA_ARGS__, '5'),            \
      GEN_10(len, __VA_ARGS__, '6'), GEN_10(len, __VA_ARGS__, '7'),            \
      GEN_10(len, __VA_ARGS__, '8'), GEN_10(len, __VA_ARGS__, '9')

const char ASCII_DEC_U8[256][4] = {
    /* 0-9 */
    GEN_1(1, '0'),
    GEN_1(1, '1'),
    GEN_1(1, '2'),
    GEN_1(1, '3'),
    GEN_1(1, '4'),
    GEN_1(1, '5'),
    GEN_1(1, '6'),
    GEN_1(1, '7'),
    GEN_1(1, '8'),
    GEN_1(1, '9'),

    /* 10-99 */
    GEN_10(2, '1'),
    GEN_10(2, '2'),
    GEN_10(2, '3'),
    GEN_10(2, '4'),
    GEN_10(2, '5'),
    GEN_10(2, '6'),
    GEN_10(2, '7'),
    GEN_10(2, '8'),
    GEN_10(2, '9'),

    /* 100-199 */
    GEN_100(3, '1'),

    /* 200-249 */
    GEN_10(3, '2', '0'),
    GEN_10(3, '2', '1'),
    GEN_10(3, '2', '2'),
    GEN_10(3, '2', '3'),
    GEN_10(3, '2', '4'),

    /* 250-255 */
    GEN_1(3, '2', '5', '0'),
    GEN_1(3, '2', '5', '1'),
    GEN_1(3, '2', '5', '2'),
    GEN_1(3, '2', '5', '3'),
    GEN_1(3, '2', '5', '4'),
    GEN_1(3, '2', '5', '5')};

char *format_dec_uint_0_to_9999(char *dest, unsigned int arg) {
  enum { MAX_DECIMAL_ARGUMENT = 9999, DECIMAL_RADIX = 10 };
  unsigned int number = 0;
  unsigned int divisor = 0;
  uint32_t reg = 0U;
  int element_index = 0;

  divisor = MIN(arg, (unsigned int)MAX_DECIMAL_ARGUMENT);

  /* Reduce argument one decimal digit at a time and shift their
   * ASCII equivalents into a register. The register can usually be
   * written to memory all at once. memcpy() will do that if possible
   * while keeping us safe from potential alignment issues.
   *
   * We take advantage of the fact that registers are backwards on
   * x86 to reverse the result. renderer_to_le32() will be a no-op there.
   * On BE archs, it will manually reverse using a bswap.
   *
   * With -O2 -fno-inline, this is approx. 15 times faster than sprintf()
   * in my tests. */

  do {
    number = divisor / DECIMAL_RADIX;
    reg <<= CHAR_BIT;
    reg |= '0' + (divisor % DECIMAL_RADIX);
    divisor = number;
    element_index++;
  } while (divisor != 0);

  reg = renderer_to_le32(reg);
  memcpy(dest, &reg, sizeof(reg));
  return dest + element_index;
}

static const char HEX_DIGITS[] = "0123456789abcdef";

char *format_dec_u16_hex(char *dest, uint16_t arg) {
  enum { HEX_DIGIT_BITS = 4, HEX_MASK = (1 << HEX_DIGIT_BITS) - 1 };
  *(dest++) = HEX_DIGITS[(arg >> (3 * HEX_DIGIT_BITS)) & HEX_MASK];
  *(dest++) = HEX_DIGITS[(arg >> (2 * HEX_DIGIT_BITS)) & HEX_MASK];
  *(dest++) = HEX_DIGITS[(arg >> HEX_DIGIT_BITS) & HEX_MASK];
  *(dest++) = HEX_DIGITS[arg & HEX_MASK];
  return dest;
}

char *format_dec_u8(char *dest, uint8_t n) {
  memcpy(dest, &ASCII_DEC_U8[n][0], 4);
  return dest + ASCII_DEC_U8[n][3];
}
