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

#ifndef SRC_RENDERER_WORK_CELL_H
#define SRC_RENDERER_WORK_CELL_H

#include <stdint.h>
#include "internal/color.h"
#include "internal/private.h"

typedef struct WorkCell WorkCell;

struct WorkCell {
  Pixel pixels[SYMBOL_N_PIXELS];
  uint8_t pixels_sorted_index[4][SYMBOL_N_PIXELS];
  uint8_t have_pixels_sorted_by_channel[4];
  int dominant_channel;
};

/* Currently unused */
typedef enum {
  PICK_CONSIDER_INVERTED = (1 << 0),
  PICK_HAVE_ALPHA = (1 << 1)
} PickFlags;

void work_cell_init(WorkCell *wcell,
                    const Pixel *src_image,
                    int src_width,
                    int cell_x,
                    int cell_y);

void work_cell_get_mean_colors_for_symbol(const WorkCell *wcell,
                                          const Symbol *sym,
                                          ColorPair *color_pair_out);
void work_cell_get_median_colors_for_symbol(WorkCell *wcell,
                                            const Symbol *sym,
                                            ColorPair *color_pair_out);
void work_cell_get_contrasting_color_pair(WorkCell *wcell,
                                          ColorPair *color_pair_out);
void work_cell_calc_mean_color(const WorkCell *wcell, Color *color_out);
uint64_t work_cell_to_bitmap(const WorkCell *wcell,
                             const ColorPair *color_pair);

#endif /* SRC_RENDERER_WORK_CELL_H */
