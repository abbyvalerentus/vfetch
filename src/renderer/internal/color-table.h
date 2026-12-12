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

#ifndef SRC_RENDERER_COLOR_TABLE_H
#define SRC_RENDERER_COLOR_TABLE_H

#include <stdint.h>
#include "internal/vector.h"

enum { COLOR_TABLE_MAX_ENTRIES = 256 };

typedef struct {
  int v[2];
  int pen;
} ColorTableEntry;

typedef struct {
  ColorTableEntry entries[COLOR_TABLE_MAX_ENTRIES];

  /* Each pen is 24 bits (B8G8R8) of color information */
  uint32_t pens[COLOR_TABLE_MAX_ENTRIES];

  int n_entries;
  unsigned int is_sorted : 1;

  Vec3i32 eigenvectors[2];
  Vec3i32 average;

  int eigen_mul[2];
} ColorTable;

void color_table_init(ColorTable *color_table);
void color_table_deinit(ColorTable *color_table);

void color_table_set_pen_color(ColorTable *color_table,
                               int pen,
                               uint32_t color);

void color_table_sort(ColorTable *color_table);
int color_table_find_nearest_pen(const ColorTable *color_table, uint32_t color);

#endif /* SRC_RENDERER_COLOR_TABLE_H */
