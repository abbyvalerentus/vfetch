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

#ifndef SRC_RENDERER_PALETTE_H
#define SRC_RENDERER_PALETTE_H

#include <stddef.h>
#include "common.h"
#include "internal/color-table.h"
#include "internal/color.h"

typedef enum {
  PALETTE_TYPE_DYNAMIC_256,
  PALETTE_TYPE_FIXED_256,
  PALETTE_TYPE_FIXED_240,
  PALETTE_TYPE_FIXED_16,
  PALETTE_TYPE_FIXED_8,
  PALETTE_TYPE_FIXED_FGBG
} PaletteType;

typedef struct {
  PaletteType type;
  PaletteColor colors[PALETTE_INDEX_MAX];
  ColorTable table[COLOR_SPACE_MAX];
  int first_color;
  int n_colors;
  int alpha_threshold;
  int transparent_index;
} Palette;

/* Global init */
void init_palette(void);

void palette_init(Palette *palette_out, PaletteType type);
void palette_deinit(Palette *palette);

void palette_copy(const Palette *src, Palette *dest);

typedef struct {
  const void *pixels;
  size_t count;
  ColorSpace color_space;
  float quality;
} PaletteSamples;

void palette_generate(Palette *palette_out, PaletteSamples samples);

PaletteType palette_get_type(const Palette *palette);

int palette_get_first_color(const Palette *palette);
int palette_get_n_colors(const Palette *palette);

int palette_lookup_nearest(const Palette *palette,
                           ColorSpace color_space,
                           const Color *color,
                           ColorCandidates *candidates);

int palette_lookup_with_error(const Palette *palette,
                              ColorSpace color_space,
                              Color color,
                              ColorAccum *error_inout);

const Color *
palette_get_color(const Palette *palette, ColorSpace color_space, int index);
void palette_set_color(Palette *palette, int index, const Color *color);

int palette_get_alpha_threshold(const Palette *palette);
void palette_set_alpha_threshold(Palette *palette, int alpha_threshold);

int palette_get_transparent_index(const Palette *palette);
void palette_set_transparent_index(Palette *palette, int index);

#endif /* SRC_RENDERER_PALETTE_H */
