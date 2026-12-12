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

#ifndef SRC_RENDERER_BASE64_H
#define SRC_RENDERER_BASE64_H

#include <stddef.h>
#include <stdint.h>
#include "support.h"

typedef struct {
  /* We turn 3-byte groups into 4-character base64 groups, so we
   * may need to buffer up to 2 bytes between batches */
  uint8_t buf[2];
  int buf_len;
} Base64;

void base64_init(Base64 *base64);
void base64_deinit(Base64 *base64);

void base64_encode(Base64 *base64,
                   StringBuffer *output,
                   const void *input,
                   size_t in_len);
void base64_encode_end(Base64 *base64, StringBuffer *output);

#endif /* SRC_RENDERER_BASE64_H */
