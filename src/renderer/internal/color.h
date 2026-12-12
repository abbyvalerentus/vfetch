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

#ifndef SRC_RENDERER_COLOR_H
#define SRC_RENDERER_COLOR_H

#include <stdbool.h>
#include <stdint.h>
#include "common.h"
#include "support.h"

enum {
  PALETTE_INDEX_TRANSPARENT = 256,
  PALETTE_INDEX_FG = 257,
  PALETTE_INDEX_BG = 258
};

enum { PALETTE_INDEX_MAX = 259 };

/* Color space agnostic */
typedef struct {
  uint8_t ch[4];
} Color;

/* BG/FG indexes must be 0 and 1 respectively, corresponding to
 * coverage bitmap values */
enum { COLOR_PAIR_BG = 0, COLOR_PAIR_FG = 1 };

typedef struct {
  Color colors[2];
} ColorPair;

typedef struct {
  union {
    uint32_t u32;
    Color col;
  } u;
} ColorConv;

Color color8_fetch_from_rgba8(const void *conversion_data);

void color8_store_to_rgba8(Color col, void *conversion_data);

static inline Color color8_from_u32(uint32_t u32) {
  ColorConv conversion;
  conversion.u.u32 = u32;
  return conversion.u.col;
}

static inline uint32_t color8_to_u32(Color col) {
  ColorConv conversion;
  conversion.u.col = col;
  return conversion.u.u32;
}

ATTR_CONST Color color_average_2(Color color_a, Color color_b);

typedef struct {
  Color col[COLOR_SPACE_MAX];
} PaletteColor;

typedef struct {
  int16_t ch[4];
} ColorAccum;

typedef struct {
  Color col;
} Pixel;

/* Color selection candidate pair */

typedef struct {
  int16_t index[2];
  int error[2];
} ColorCandidates;

/* Internal API */

uint32_t pack_color(const Color *color);
void unpack_color(uint32_t packed, Color *color_out);

#define COLOR_ACCUM_ADD(d, s)                                                  \
  do {                                                                         \
    (d)->ch[0] += (s)->ch[0];                                                  \
    (d)->ch[1] += (s)->ch[1];                                                  \
    (d)->ch[2] += (s)->ch[2];                                                  \
    (d)->ch[3] += (s)->ch[3];                                                  \
  } while (false)

#define COLOR_DIFF_FAST(col_a, col_b)                                          \
  ((((int)(col_b)->ch[0] - (int)(col_a)->ch[0]) *                              \
    ((int)(col_b)->ch[0] - (int)(col_a)->ch[0])) +                             \
   (((int)(col_b)->ch[1] - (int)(col_a)->ch[1]) *                              \
    ((int)(col_b)->ch[1] - (int)(col_a)->ch[1])) +                             \
   (((int)(col_b)->ch[2] - (int)(col_a)->ch[2]) *                              \
    ((int)(col_b)->ch[2] - (int)(col_a)->ch[2])))

void color_accum_div_scalar(ColorAccum *accum, int scalar);

void color_rgb_to_din99d(const Color *rgb, Color *din99);

#endif /* SRC_RENDERER_COLOR_H */
