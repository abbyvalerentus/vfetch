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

#include "internal/color-table.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "internal/pca.h"
#include "renderer-support.h"

enum {
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
  PACKED_BYTE_3_SHIFT = 3 * CHAR_BIT,
};

#define POW2(x) ((x) * (x))

enum { FIXED_MUL_BIG_SHIFT = 14 };
#define FIXED_MUL_BIG (1 << (FIXED_MUL_BIG_SHIFT))

enum { FIXED_MUL = 32 };
#define FIXED_MUL_F ((float)(FIXED_MUL))

static int compare_entries(const void *first, const void *second) {
  const ColorTableEntry *first_entry = first;
  const ColorTableEntry *second_entry = second;

  return first_entry->v[0] - second_entry->v[0];
}

static int scalar_project_vec3i32(const Vec3i32 *point,
                                  const Vec3i32 *axis,
                                  int32_t axis_multiplier) {
  int64_t distance = vec3i32_dot_64(point, axis);

  /* I replaced the following (a division, three multiplications and
   * two additions) with a multiplication and a right shift:
   *
   * d / (POW2 (b->v [0]) + POW2 (b->v [1]) + POW2 (b->v [2]))
   *
   * The result is multiplied by FIXED_MUL for increased precision. */

  return (int)((distance * axis_multiplier) / (FIXED_MUL_BIG / FIXED_MUL));
}

static int color_diff(uint32_t first, uint32_t second) {
  int diff = 0;
  int count = 0;

  count = ((int)(second & UINT8_MAX) - (int)(first & UINT8_MAX)) * FIXED_MUL;
  diff = count * count;
  count = ((int)((second >> CHAR_BIT) & UINT8_MAX) -
           (int)((first >> CHAR_BIT) & UINT8_MAX)) *
          FIXED_MUL;
  diff += count * count;
  count = ((int)((second >> PACKED_BYTE_2_SHIFT) & UINT8_MAX) -
           (int)((first >> PACKED_BYTE_2_SHIFT) & UINT8_MAX)) *
          FIXED_MUL;
  diff += count * count;

  return diff;
}

static void
project_color(const ColorTable *color_table, uint32_t color, int *v_out) {
  Vec3i32 components;

  components.v[0] = (int32_t)(color & UINT8_MAX) * FIXED_MUL;
  components.v[1] = (int32_t)((color >> CHAR_BIT) & UINT8_MAX) * FIXED_MUL;
  components.v[2] =
      (int32_t)((color >> PACKED_BYTE_2_SHIFT) & UINT8_MAX) * FIXED_MUL;

  vec3i32_sub(&components, &components, &color_table->average);

  v_out[0] = scalar_project_vec3i32(
      &components, &color_table->eigenvectors[0], color_table->eigen_mul[0]);
  v_out[1] = scalar_project_vec3i32(
      &components, &color_table->eigenvectors[1], color_table->eigen_mul[1]);
}

static void vec3i32_fixed_point_from_vec3f32(Vec3i32 *out,
                                             const Vec3f32 *input) {
  Vec3f32 components;

  vec3f32_mul_scalar(&components, input, FIXED_MUL_F);
  vec3i32_from_vec3f32(out, &components);
}

static void do_pca(ColorTable *color_table) {
  Vec3f32 components[COLOR_TABLE_MAX_ENTRIES];
  Vec3f32 eigenvectors[2];
  Vec3f32 average;
  int element_index = 0;
  int inner_index = 0;

  for (element_index = 0, inner_index = 0;
       element_index < COLOR_TABLE_MAX_ENTRIES;
       element_index++) {
    uint32_t col = color_table->pens[element_index];

    if ((col >> PACKED_BYTE_3_SHIFT) == UINT8_MAX) {
      continue;
    }

    components[inner_index].v[0] = (float)((col & UINT8_MAX)) * FIXED_MUL_F;
    components[inner_index].v[1] =
        (float)(((col >> CHAR_BIT) & UINT8_MAX)) * FIXED_MUL_F;
    components[inner_index].v[2] =
        (float)(((col >> PACKED_BYTE_2_SHIFT) & UINT8_MAX)) * FIXED_MUL_F;
    inner_index++;
  }

  vec3f32_array_compute_pca(
      (PcaInput){.vectors = components, .count = inner_index},
      2,
      eigenvectors,
      NULL,
      &average);

  vec3i32_fixed_point_from_vec3f32(&color_table->eigenvectors[0],
                                   &eigenvectors[0]);
  vec3i32_fixed_point_from_vec3f32(&color_table->eigenvectors[1],
                                   &eigenvectors[1]);
  vec3i32_fixed_point_from_vec3f32(&color_table->average, &average);

  color_table->eigen_mul[0] = POW2(color_table->eigenvectors[0].v[0]) +
                              POW2(color_table->eigenvectors[0].v[1]) +
                              POW2(color_table->eigenvectors[0].v[2]);
  color_table->eigen_mul[0] = MAX(color_table->eigen_mul[0], 1);
  color_table->eigen_mul[0] = FIXED_MUL_BIG / color_table->eigen_mul[0];

  color_table->eigen_mul[1] = POW2(color_table->eigenvectors[1].v[0]) +
                              POW2(color_table->eigenvectors[1].v[1]) +
                              POW2(color_table->eigenvectors[1].v[2]);
  color_table->eigen_mul[1] = MAX(color_table->eigen_mul[1], 1);
  color_table->eigen_mul[1] = FIXED_MUL_BIG / color_table->eigen_mul[1];

  for (element_index = 0; element_index < color_table->n_entries;
       element_index++) {
    ColorTableEntry *entry = &color_table->entries[element_index];
    project_color(color_table, color_table->pens[entry->pen], entry->v);
  }
}

static bool refine_pen_choice(const ColorTable *color_table,
                              unsigned int want_color,
                              const int *components,
                              int inner_index,
                              int *best_pen,
                              int64_t *best_diff) {
  const ColorTableEntry *current_pen = &color_table->entries[inner_index];
  int64_t first_distance = 0;
  int64_t second_distance = 0;
  int64_t nearest_distance = 0;

  first_distance = POW2((int64_t)current_pen->v[0] - components[0]);

  if (first_distance <= *best_diff) {
    /* TODO: When using int32_t, the POW2 multiplication can result in overflow.
     * Our workaround is to use int64_t for best_diff, a, b and d. This probably
     * slows us down, though (we should measure). Is there a better fix? */
    second_distance = POW2((int64_t)current_pen->v[1] - components[1]);

    if (second_distance <= *best_diff) {
      nearest_distance =
          color_diff(color_table->pens[current_pen->pen], want_color);

      if (nearest_distance <= *best_diff) {
        *best_pen = inner_index;
        *best_diff = nearest_distance;
      }
    }
  } else {
    return false;
  }

  return true;
}

void color_table_init(ColorTable *color_table) {
  color_table->n_entries = 0;
  color_table->is_sorted = true;

  memset(color_table->pens, UINT8_MAX, sizeof(color_table->pens));
}

void color_table_deinit(ColorTable *color_table) {
  (void)color_table;
}

void color_table_set_pen_color(ColorTable *color_table,
                               int pen,
                               uint32_t color) {
  assert(pen >= 0);
  assert(pen < COLOR_TABLE_MAX_ENTRIES);

  color_table->pens[pen] = color & (UINT32_MAX >> CHAR_BIT);
  color_table->is_sorted = false;
}

void color_table_sort(ColorTable *color_table) {
  int element_index = 0;
  int inner_index = 0;

  if (color_table->is_sorted) {
    return;
  }

  for (element_index = 0, inner_index = 0;
       element_index < COLOR_TABLE_MAX_ENTRIES;
       element_index++) {
    ColorTableEntry *entry = NULL;

    if (color_table->pens[element_index] == UINT32_MAX) {
      continue;
    }

    entry = &color_table->entries[inner_index++];
    entry->pen = element_index;
  }

  color_table->n_entries = inner_index;

  do_pca(color_table);

  qsort(color_table->entries,
        (size_t)(color_table->n_entries),
        sizeof(ColorTableEntry),
        compare_entries);
  color_table->is_sorted = true;
}

int color_table_find_nearest_pen(const ColorTable *color_table,
                                 uint32_t want_color) {
  int64_t best_diff = INT64_MAX;
  int best_pen = 0;
  int components[2];
  int element_index = 0;
  int inner_index = 0;
  int middle = 0;

  assert(color_table->n_entries > 0);
  assert(color_table->is_sorted);

  project_color(color_table, want_color, components);

  /* Binary search for first vector component */

  element_index = 0;
  inner_index = color_table->n_entries;

  while (element_index != inner_index) {
    int count = element_index + ((inner_index - element_index) / 2);

    if (components[0] > color_table->entries[count].v[0]) {
      element_index = count + 1;
    } else {
      inner_index = count;
    }
  }

  middle = inner_index;

  /* Left scan for closer match */

  for (inner_index = MIN(middle, color_table->n_entries - 1); inner_index >= 0;
       inner_index--) {
    if (!refine_pen_choice(color_table,
                           want_color,
                           components,
                           inner_index,
                           &best_pen,
                           &best_diff)) {
      break;
    }
  }

  /* Right scan for closer match */

  for (inner_index = middle + 1; inner_index < color_table->n_entries;
       inner_index++) {
    if (!refine_pen_choice(color_table,
                           want_color,
                           components,
                           inner_index,
                           &best_pen,
                           &best_diff)) {
      break;
    }
  }

  return color_table->entries[best_pen].pen;
}
