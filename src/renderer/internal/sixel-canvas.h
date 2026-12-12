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

#ifndef SRC_RENDERER_SIXEL_CANVAS_H
#define SRC_RENDERER_SIXEL_CANVAS_H

#include "canvas-config.h"
#include "common.h"
#include "internal/dither.h"
#include "internal/indexed-image.h"
#include "internal/palette.h"
#include "support.h"
#include "term-info.h"

typedef struct {
  int width, height;
  ColorSpace color_space;
  IndexedImage *image;
} SixelCanvas;

SixelCanvas *sixel_canvas_new(Dimensions dimensions,
                              ColorSpace color_space,
                              const Palette *palette,
                              const Dither *dither);
void sixel_canvas_destroy(SixelCanvas *sixel_canvas);

void sixel_canvas_draw_all_pixels(SixelCanvas *sixel_canvas,
                                  PixelType src_pixel_type,
                                  const void *src_pixels,
                                  int src_width,
                                  int src_height,
                                  int src_rowstride,
                                  Align halign,
                                  Align valign,
                                  Tuck tuck,
                                  float quality);
void sixel_canvas_build_ansi(SixelCanvas *sixel_canvas,
                             TermInfo *term_info,
                             StringBuffer *out_str,
                             Passthrough passthrough);

#endif /* SRC_RENDERER_SIXEL_CANVAS_H */
