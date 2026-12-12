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

#ifndef SRC_RENDERER_KITTY_CANVAS_H
#define SRC_RENDERER_KITTY_CANVAS_H

#include "common.h"
#include "internal/color.h"
#include "support.h"
#include "term-info.h"

typedef struct {
  int width, height;
  void *rgba_image;
} KittyCanvas;

KittyCanvas *kitty_canvas_new(int width, int height);
void kitty_canvas_destroy(KittyCanvas *kitty_canvas);

void kitty_canvas_draw_all_pixels(KittyCanvas *kitty_canvas,
                                  PixelType src_pixel_type,
                                  const void *src_pixels,
                                  int src_width,
                                  int src_height,
                                  int src_rowstride,
                                  Color bg_color,
                                  Align halign,
                                  Align valign,
                                  Tuck tuck);
void kitty_canvas_build_ansi(KittyCanvas *kitty_canvas,
                             TermInfo *term_info,
                             StringBuffer *out_str,
                             int width_cells,
                             int height_cells,
                             int placement_id,
                             Passthrough passthrough);

#endif /* SRC_RENDERER_KITTY_CANVAS_H */
