/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2018-2025 Hans Petter Jansson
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

#include "render-util.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "internal/private.h"
#include "renderer-support.h"
#include "support.h"

/**
 * SECTION:chafa-util
 * @title: Miscellaneous
 * @short_description: Potentially useful functions
 *
 * Miscellaneous functions that may be useful to Chafa users.
 **/

/* --- Internal; not part of public API --- */

int *gen_bayer_matrix(BayerMatrixSpec spec) {
  assert(spec.size == 2 || spec.size == 4 || spec.size == 8 || spec.size == 16);

  enum { QUADRANT_COUNT = 4 };
  const int quadrant_rank[2][2] = {{0, 2}, {3, 1}};
  const size_t side = (size_t)spec.size;
  const size_t area = side * side;
  const float max_value = (float)area;
  int *matrix = allocate_array(area, sizeof(*matrix), false);
  if (matrix == NULL) {
    return NULL;
  }

  for (size_t index = 0; index < area; index++) {
    size_t column = index % side;
    size_t row = index / side;
    int rank = 0;

    /* Smaller quadrants contribute the higher base-four digits of the rank. */
    for (size_t size = side; size > 1; size /= 2) {
      rank = (rank * QUADRANT_COUNT) + quadrant_rank[row % 2][column % 2];
      row /= 2;
      column /= 2;
    }

    /* Recenter around 0 and scale so magnitude == 1.0 => -128..127 */
    const float sample = (((float)rank - max_value / 2.0F) *
                          (256.0F / max_value) * spec.magnitude) +
                         0.5F;
    matrix[index] = (int)CLAMP(sample, (float)INT16_MIN, (float)INT16_MAX);
  }

  return matrix;
}

int portable_pop_count(uint64_t value) {
  const uint64_t pairs = UINT64_C(0x5555555555555555);
  const uint64_t nibbles = UINT64_C(0x3333333333333333);
  const uint64_t bytes = UINT64_C(0x0F0F0F0F0F0F0F0F);
  const uint64_t byte_sum = UINT64_C(0x0101010101010101);
  value -= (value >> 1U) & pairs;
  value = (value & nibbles) + ((value >> 2U) & nibbles);
  value = (value + (value >> 4U)) & bytes;
  return (int)((value * byte_sum) >> ((sizeof(value) - 1U) * CHAR_BIT));
}
