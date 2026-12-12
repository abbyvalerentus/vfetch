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

#ifndef SRC_RENDERER_INDEXED_IMAGE_H
#define SRC_RENDERER_INDEXED_IMAGE_H

#include <stdint.h>
#include "common.h"
#include "internal/dither.h"
#include "internal/math-util.h"
#include "internal/palette.h"

typedef struct {
  int width, height;
  Palette palette;
  Dither dither;
  uint8_t *pixels;
} IndexedImage;

IndexedImage *indexed_image_new(int width,
                                int height,
                                const Palette *palette,
                                const Dither *dither);
void indexed_image_destroy(IndexedImage *indexed_image);

void indexed_image_draw_pixels(IndexedImage *indexed_image,
                               ColorSpace color_space,
                               PixelType src_pixel_type,
                               const void *src_pixels,
                               int src_width,
                               int src_height,
                               int src_rowstride,
                               int dest_width,
                               int dest_height,
                               ImageAlignment alignment,
                               float quality);

#endif /* SRC_RENDERER_INDEXED_IMAGE_H */
