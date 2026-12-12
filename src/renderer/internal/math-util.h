/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2021-2025 Hans Petter Jansson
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

#ifndef SRC_RENDERER_MATH_UTIL_H
#define SRC_RENDERER_MATH_UTIL_H

#include "canvas-config.h"
#include "common.h"

#define SQUARE(n) ((n) * (n))

typedef struct {
  Align horizontal;
  Align vertical;
  Tuck tuck;
} ImageAlignment;

typedef struct {
  Dimensions source;
  Dimensions destination;
  ImageAlignment alignment;
} ImageLayout;

typedef struct {
  int x;
  int y;
  int width;
  int height;
} PixelRect;

PixelRect tuck_and_align(ImageLayout layout);

int round_up_to_multiple_of(int value, int minimum);

#endif /* SRC_RENDERER_MATH_UTIL_H */
