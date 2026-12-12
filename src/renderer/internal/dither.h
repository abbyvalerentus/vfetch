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

#ifndef SRC_RENDERER_DITHER_H
#define SRC_RENDERER_DITHER_H

#include "common.h"
#include "internal/color.h"

typedef struct {
  DitherMode mode;
  float intensity;
  int grain_width_shift;
  int grain_height_shift;

  int texture_size_shift;
  unsigned int texture_size_mask;
  int *texture_data;
} Dither;

typedef struct {
  DitherMode mode;
  float intensity;
  int grain_width;
  int grain_height;
} DitherOptions;

void dither_init(Dither *dither, DitherOptions options);
void dither_deinit(Dither *dither);
void dither_copy(const Dither *src, Dither *dest);

Color dither_color(const Dither *dither, Color color, int column, int row);

#endif /* SRC_RENDERER_DITHER_H */
