/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2020-2025 Hans Petter Jansson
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

#ifndef SRC_RENDERER_PIXOPS_H
#define SRC_RENDERER_PIXOPS_H

#include <stdbool.h>
#include <stdint.h>
#include "common.h"
#include "internal/color.h"
#include "internal/dither.h"
#include "internal/palette.h"

typedef struct {
  const Palette *palette;
  const Dither *dither;
  ColorSpace color_space;
  bool preprocessing_enabled;
  int work_factor;
  PixelType src_pixel_type;
  const void *src_pixels;
  int src_width;
  int src_height;
  int src_rowstride;
  Pixel *dest_pixels;
  int dest_width;
  int dest_height;
  int cell_width;
  int cell_height;
  Align halign;
  Align valign;
  Tuck tuck;
} SymbolPixelRequest;

void prepare_pixel_data_for_symbols(SymbolPixelRequest request);

void sort_pixel_index_by_channel(uint8_t *index,
                                 const Pixel *pixels,
                                 int channel);

#endif /* SRC_RENDERER_PIXOPS_H */
