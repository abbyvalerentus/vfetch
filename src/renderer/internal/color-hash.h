/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2019-2025 Hans Petter Jansson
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

#ifndef SRC_RENDERER_COLOR_HASH_H
#define SRC_RENDERER_COLOR_HASH_H

#include <limits.h>
#include <stdint.h>

enum { COLOR_HASH_N_ENTRIES = 16384 };

typedef struct {
  uint32_t map[COLOR_HASH_N_ENTRIES];
} ColorHash;

void color_hash_init(ColorHash *color_hash);
void color_hash_deinit(ColorHash *color_hash);

static inline unsigned int color_hash_calc_hash(uint32_t color) {
  enum { HASH_FOLD_SHIFT = 7 };
  color &= UINT32_MAX >> CHAR_BIT;

  return (color ^ (color >> HASH_FOLD_SHIFT) ^
          (color >> (2 * HASH_FOLD_SHIFT))) %
         COLOR_HASH_N_ENTRIES;
}

void color_hash_replace(ColorHash *color_hash, uint32_t color, uint8_t pen);

int color_hash_lookup(const ColorHash *color_hash, uint32_t color);

#endif /* SRC_RENDERER_COLOR_HASH_H */
