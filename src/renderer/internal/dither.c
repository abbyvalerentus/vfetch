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

#include "internal/dither.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "internal/noise.h"
#include "internal/private.h"
#include "renderer-support.h"
#include "support.h"

enum {
  BAYER_DIM_SHIFT = 4,
  BAYER_DIM = 1 << BAYER_DIM_SHIFT,
  BAYER_AREA = BAYER_DIM * BAYER_DIM,
};

static const float NOISE_INTENSITY_SCALE = 0.1F;

static int calc_grain_shift(int size) {
  enum { LARGEST_GRAIN = 8 };
  switch (size) {
    case 1:
      return 0;
    case 2:
      return 1;
    case 4:
      return 2;
    case LARGEST_GRAIN:
      return 3;
    default:
      abort();
  }

  return 0;
}

void dither_init(Dither *dither, DitherOptions options) {
  memset(dither, 0, sizeof(*dither));

  dither->mode = options.mode;
  dither->intensity = options.intensity;
  dither->grain_width_shift = calc_grain_shift(options.grain_width);
  dither->grain_height_shift = calc_grain_shift(options.grain_height);

  if (options.mode == DITHER_MODE_ORDERED) {
    dither->texture_size_shift = BAYER_DIM_SHIFT;
    dither->texture_size_mask = BAYER_DIM - 1;
    dither->texture_data = gen_bayer_matrix(
        (BayerMatrixSpec){.size = BAYER_DIM, .magnitude = options.intensity});
  } else if (options.mode == DITHER_MODE_NOISE) {
    dither->texture_size_shift = NOISE_TEXTURE_DIM_SHIFT;
    dither->texture_size_mask = NOISE_TEXTURE_DIM - 1;
    dither->texture_data =
        gen_noise_matrix(dither->intensity * NOISE_INTENSITY_SCALE);
  } else if (options.mode == DITHER_MODE_DIFFUSION) {
    dither->intensity = MIN(dither->intensity, 1.0F);
  }
}

void dither_deinit(Dither *dither) {
  free(dither->texture_data);
  dither->texture_data = NULL;
}

void dither_copy(const Dither *src, Dither *dest) {
  memcpy(dest, src, sizeof(*dest));
  if (dest->texture_data) {
    size_t sample_count =
        dest->mode == DITHER_MODE_NOISE ? NOISE_TEXTURE_ARRAY_LEN : BAYER_AREA;
    dest->texture_data = duplicate_memory(
        src->texture_data, sample_count * sizeof(*src->texture_data));
  }
}

Color dither_color(const Dither *dither, Color color, int column, int row) {
  size_t texture_index =
      (((unsigned int)((row >> dither->grain_height_shift)) &
        dither->texture_size_mask)
       << dither->texture_size_shift) +
      ((unsigned int)((column >> dither->grain_width_shift)) &
       dither->texture_size_mask);
  bool ordered = dither->mode == DITHER_MODE_ORDERED;
  if (!ordered && dither->mode != DITHER_MODE_NOISE) {
    abort();
  }

  size_t offset =
      ordered ? texture_index : texture_index * NOISE_TEXTURE_N_CHANNELS;
  const int *texture = &dither->texture_data[offset];
  for (size_t channel = 0; channel < NOISE_TEXTURE_N_CHANNELS; channel++) {
    int16_t texture_mod = (int16_t)texture[ordered ? 0U : channel];
    int16_t component = (int16_t)(color.ch[channel] + texture_mod);
    color.ch[channel] = (uint8_t)CLAMP(component, 0, UINT8_MAX);
  }

  return color;
}
