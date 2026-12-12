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

#include "internal/color-hash.h"
#include <limits.h>

void color_hash_init(ColorHash *color_hash) {
  unsigned int element_index = 0;
  uint32_t inner_index = 0;

  /* Initialize with invalid entries */

  for (element_index = 0, inner_index = 0; element_index < COLOR_HASH_N_ENTRIES;
       element_index++) {
    while (color_hash_calc_hash(inner_index) == element_index) {
      inner_index++;
      inner_index &= UINT32_MAX >> CHAR_BIT;
    }

    color_hash->map[element_index] = inner_index << CHAR_BIT;
  }
}

void color_hash_deinit(ColorHash *color_hash) {
  (void)color_hash;
}

int color_hash_lookup(const ColorHash *color_hash, uint32_t color) {
  unsigned int index = color_hash_calc_hash(color);
  uint32_t entry = color_hash->map[index];

  if ((entry >> CHAR_BIT) == (color & (UINT32_MAX >> CHAR_BIT))) {
    return (int)(entry & UINT8_MAX);
  }

  return -1;
}

void color_hash_replace(ColorHash *color_hash, uint32_t color, uint8_t pen) {
  unsigned int index = color_hash_calc_hash(color);
  uint32_t entry = (color << CHAR_BIT) | pen;

  color_hash->map[index] = entry;
}
