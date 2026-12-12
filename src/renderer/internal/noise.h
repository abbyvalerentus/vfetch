/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2025 Hans Petter Jansson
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

#ifndef SRC_RENDERER_NOISE_H
#define SRC_RENDERER_NOISE_H

enum {
  NOISE_TEXTURE_DIM_SHIFT = 6,
  NOISE_TEXTURE_DIM = 1 << NOISE_TEXTURE_DIM_SHIFT,
  NOISE_TEXTURE_N_CHANNELS = 3,
  NOISE_TEXTURE_N_PIXELS = NOISE_TEXTURE_DIM * NOISE_TEXTURE_DIM,
  NOISE_TEXTURE_ARRAY_LEN = NOISE_TEXTURE_N_PIXELS * NOISE_TEXTURE_N_CHANNELS,
};

int *gen_noise_matrix(float magnitude);

#endif /* SRC_RENDERER_NOISE_H */
