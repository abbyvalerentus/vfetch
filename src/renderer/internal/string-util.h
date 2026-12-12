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

#ifndef SRC_RENDERER_STRING_UTIL_H
#define SRC_RENDERER_STRING_UTIL_H

#include <stdint.h>

extern const char ASCII_DEC_U8[256][4];

/* Will overwrite 4 bytes starting at dest. Returns a pointer to the first
 * byte after the formatted ASCII decimal number (dest + 1..3). */
char *format_dec_u8(char *dest, uint8_t n);

/* Will overwrite 4 bytes starting at dest. Returns a pointer to the first
 * byte after the formatted ASCII decimal number (dest + 1..4). */
char *format_dec_uint_0_to_9999(char *dest, unsigned int arg);

/* Will overwrite 4 bytes starting at dest. Returns a pointer to the first
 * byte after the formatted ASCII hexadecimal number (dest + 4). */
char *format_dec_u16_hex(char *dest, uint16_t arg);

#endif /* SRC_RENDERER_STRING_UTIL_H */
