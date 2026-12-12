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

#ifndef SRC_RENDERER_CANVAS_INTERNAL_H
#define SRC_RENDERER_CANVAS_INTERNAL_H

#include <stdint.h>
#include "canvas-config.h"
#include "internal/color.h"
#include "internal/dither.h"
#include "internal/palette.h"
#include "internal/private.h"
#include "placement.h"

struct CanvasCell {
  uint32_t c;

  /* Colors can be either packed RGBA or index */
  uint32_t fg_color;
  uint32_t bg_color;
};

struct Canvas {
  int refs;

  int width_pixels, height_pixels;
  Pixel *pixels;
  CanvasCell *cells;
  unsigned int have_alpha : 1;
  unsigned int needs_clear : 1;

  /* Whether to consider inverted symbols; false if using FG only */
  unsigned int consider_inverted : 1;

  /* Whether to extract symbol colors; false if using default colors */
  unsigned int extract_colors : 1;

  /* Whether to quantize colors before calculating error (slower, but
   * yields better results in palettized modes, especially 16/8) */
  unsigned int use_quantized_error : 1;

  ColorPair default_colors;
  unsigned int work_factor_int;

  /* Character to use in cells where fg color == bg color. Typically
   * space, but could be something else depending on the symbol map. */
  uint32_t blank_char;

  /* Character to use in cells where fg color == bg color and the color
   * is only legal in FG. Typically 0x2588 (solid block), but could be
   * something else depending on the symbol map. Can be zero if there is
   * no good candidate! */
  uint32_t solid_char;

  CanvasConfig config;

  /* Used when setting pixel data */
  Dither dither;

  /* This is NULL in PIXEL_MODE_SYMBOLS, otherwise one of:
   * (SixelCanvas *), (KittyCanvas *), (Iterm2Canvas *) */
  void *pixel_canvas;

  /* It's possible to have a single placement that covers the entire
   * canvas. In this case, it is stored here. */
  Placement *placement;

  /* Our palettes. Kind of a big structure, so they go last. */
  Palette fg_palette;
  Palette bg_palette;
};

#endif /* SRC_RENDERER_CANVAS_INTERNAL_H */
