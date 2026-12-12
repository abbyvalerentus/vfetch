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

#ifndef SRC_RENDERER_CANVAS_H
#define SRC_RENDERER_CANVAS_H

#include <stdint.h>
#include "canvas-config.h"
#include "common.h"
#include "support.h"
#include "term-info.h"

typedef struct Canvas Canvas;

typedef struct {
  int column;
  int row;
} CellPosition;

typedef struct {
  int foreground;
  int background;
} CellColors;

Canvas *canvas_new(const CanvasConfig *config);
Canvas *canvas_new_similar(Canvas *orig);
void canvas_unref(Canvas *canvas);

const CanvasConfig *canvas_peek_config(Canvas *canvas);

void canvas_draw_all_pixels(Canvas *canvas,
                            PixelType src_pixel_type,
                            const uint8_t *src_pixels,
                            int src_width,
                            int src_height,
                            int src_rowstride);

StringBuffer *canvas_print(Canvas *canvas, TermInfo *term_info);

void canvas_print_rows(Canvas *canvas,
                       TermInfo *term_info,
                       StringBuffer ***array_out,
                       int *array_len_out);

int canvas_set_char_at(Canvas *canvas,
                       CellPosition position,
                       uint32_t code_point);

void canvas_get_colors_at(
    Canvas *canvas, int column, int row, int *fg_out, int *bg_out);

void canvas_set_colors_at(Canvas *canvas,
                          CellPosition position,
                          CellColors colors);

#endif /* SRC_RENDERER_CANVAS_H */
