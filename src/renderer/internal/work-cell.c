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

#include "internal/work-cell.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "internal/pixops.h"
#include "internal/private.h"
#include "renderer-support.h"
#include "symbol-map.h"

static void accum_to_color(const ColorAccum *accum, Color *color) {
  int element_index = 0;

  for (element_index = 0; element_index < 4; element_index++) {
    color->ch[element_index] = (uint8_t)(accum->ch[element_index]);
  }
}

/* pixels_out must point to SYMBOL_N_PIXELS-element array */
static void fetch_canvas_pixel_block(const Pixel *src_image,
                                     int src_width,
                                     Pixel *pixels_out,
                                     int cell_x,
                                     int cell_y) {
  const Pixel *first_row =
      src_image + ((ptrdiff_t)cell_y * SYMBOL_HEIGHT_PIXELS * src_width) +
      ((ptrdiff_t)cell_x * SYMBOL_WIDTH_PIXELS);

  for (int row = 0; row < SYMBOL_HEIGHT_PIXELS; ++row) {
    memcpy(&pixels_out[(size_t)row * SYMBOL_WIDTH_PIXELS],
           first_row + ((ptrdiff_t)row * src_width),
           SYMBOL_WIDTH_PIXELS * sizeof(Pixel));
  }
}

/* Symbol channel totals must fit in the accumulator. */
RENDERER_STATIC_ASSERT(SYMBOL_N_PIXELS *UINT8_MAX <= INT16_MAX);

static void extract_cell_mean_colors_plain(const Pixel *block,
                                           ColorAccum *accums,
                                           const uint8_t *cov) {
  for (int pixel = 0; pixel < SYMBOL_N_PIXELS; ++pixel) {
    ColorAccum *accum = &accums[cov[pixel]];
    const Color *color = &block[pixel].col;
    for (size_t channel = 0; channel < sizeof(color->ch) / sizeof(color->ch[0]);
         ++channel) {
      accum->ch[channel] = (int16_t)(accum->ch[channel] + color->ch[channel]);
    }
  }
}

void work_cell_get_mean_colors_for_symbol(const WorkCell *wcell,
                                          const Symbol *sym,
                                          ColorPair *color_pair_out) {
  const uint8_t *covp = (uint8_t *)&sym->coverage[0];
  ColorAccum accums[2] = {0};

  extract_cell_mean_colors_plain(wcell->pixels, accums, covp);

  if (sym->fg_weight > 1) {
    color_accum_div_scalar(&accums[1], sym->fg_weight);
  }

  if (sym->bg_weight > 1) {
    color_accum_div_scalar(&accums[0], sym->bg_weight);
  }

  accum_to_color(&accums[0], &color_pair_out->colors[COLOR_PAIR_BG]);
  accum_to_color(&accums[1], &color_pair_out->colors[COLOR_PAIR_FG]);
}

void work_cell_calc_mean_color(const WorkCell *wcell, Color *color_out) {
  ColorAccum accum = {0};
  const Pixel *block = wcell->pixels;
  int element_index = 0;

  for (element_index = 0; element_index < SYMBOL_N_PIXELS; element_index++) {
    COLOR_ACCUM_ADD(&accum, &block->col);
    block++;
  }

  color_accum_div_scalar(&accum, SYMBOL_N_PIXELS);
  accum_to_color(&accum, color_out);
}

uint64_t work_cell_to_bitmap(const WorkCell *wcell,
                             const ColorPair *color_pair) {
  uint64_t bitmap = 0;
  const Pixel *block = wcell->pixels;
  int element_index = 0;

  for (element_index = 0; element_index < SYMBOL_N_PIXELS; element_index++) {
    int error[2];

    bitmap <<= 1;

    /* FIXME: What to do about alpha? */
    error[0] =
        COLOR_DIFF_FAST(&block[element_index].col, &color_pair->colors[0]);
    error[1] =
        COLOR_DIFF_FAST(&block[element_index].col, &color_pair->colors[1]);

    if (error[0] > error[1]) {
      bitmap |= 1;
    }
  }

  return bitmap;
}

/* Get cell's pixels sorted by a specific channel. Sorts on demand and caches
 * the results. */
static const uint8_t *work_cell_get_sorted_pixels(WorkCell *wcell,
                                                  int channel) {
  uint8_t *index = NULL;

  index = &wcell->pixels_sorted_index[channel][0];

  if (wcell->have_pixels_sorted_by_channel[channel]) {
    return index;
  }

  sort_pixel_index_by_channel(index, wcell->pixels, channel);
  wcell->have_pixels_sorted_by_channel[channel] = true;
  return index;
}

void work_cell_init(WorkCell *wcell,
                    const Pixel *src_image,
                    int src_width,
                    int cell_x,
                    int cell_y) {
  memset(wcell->have_pixels_sorted_by_channel,
         0,
         sizeof(wcell->have_pixels_sorted_by_channel));
  fetch_canvas_pixel_block(src_image, src_width, wcell->pixels, cell_x, cell_y);
  wcell->dominant_channel = -1;
}

static int work_cell_get_dominant_channel(WorkCell *wcell) {
  const uint8_t *sorted_pixels[4];
  int best_range = 0;
  int best_ch = 0;
  int element_index = 0;

  if (wcell->dominant_channel >= 0) {
    return wcell->dominant_channel;
  }

  for (element_index = 0; element_index < 4; element_index++) {
    sorted_pixels[element_index] =
        work_cell_get_sorted_pixels(wcell, element_index);
  }

  best_range = wcell->pixels[sorted_pixels[0][SYMBOL_N_PIXELS - 1]].col.ch[0] -
               wcell->pixels[sorted_pixels[0][0]].col.ch[0];
  best_ch = 0;

  for (element_index = 1; element_index < 4; element_index++) {
    int range =
        wcell->pixels[sorted_pixels[element_index][SYMBOL_N_PIXELS - 1]]
            .col.ch[element_index] -
        wcell->pixels[sorted_pixels[element_index][0]].col.ch[element_index];

    if (range > best_range) {
      best_range = range;
      best_ch = element_index;
    }
  }

  wcell->dominant_channel = best_ch;
  return wcell->dominant_channel;
}

static void work_cell_get_dominant_channels_for_symbol(WorkCell *wcell,
                                                       const Symbol *sym,
                                                       int *bg_ch_out,
                                                       int *fg_ch_out) {
  if (sym->popcount == 0) {
    *bg_ch_out = work_cell_get_dominant_channel(wcell);
    *fg_ch_out = -1;
    return;
  }
  if (sym->popcount == SYMBOL_N_PIXELS) {
    *bg_ch_out = -1;
    *fg_ch_out = work_cell_get_dominant_channel(wcell);
    return;
  }

  int best_channel[2] = {0};
  int best_range[2] = {-1, -1};

  for (size_t channel = 0; channel < sizeof(wcell->pixels[0].col.ch);
       ++channel) {
    int min_value[2] = {UINT8_MAX, UINT8_MAX};
    int max_value[2] = {0};

    for (int pixel = 0; pixel < SYMBOL_N_PIXELS; ++pixel) {
      int pen = sym->coverage[pixel] != 0 ? COLOR_PAIR_FG : COLOR_PAIR_BG;
      int value = wcell->pixels[pixel].col.ch[channel];
      min_value[pen] = MIN(min_value[pen], value);
      max_value[pen] = MAX(max_value[pen], value);
    }

    for (int pen = 0; pen < 2; ++pen) {
      int range = max_value[pen] - min_value[pen];
      if (range > best_range[pen]) {
        best_range[pen] = range;
        best_channel[pen] = (int)channel;
      }
    }
  }

  *bg_ch_out = best_channel[COLOR_PAIR_BG];
  *fg_ch_out = best_channel[COLOR_PAIR_FG];
}

void work_cell_get_contrasting_color_pair(WorkCell *wcell,
                                          ColorPair *color_pair_out) {
  const uint8_t *sorted_pixels = NULL;

  sorted_pixels =
      work_cell_get_sorted_pixels(wcell, work_cell_get_dominant_channel(wcell));

  /* Choose two colors by median cut */

  color_pair_out->colors[COLOR_PAIR_BG] = wcell->pixels[sorted_pixels[0]].col;
  color_pair_out->colors[COLOR_PAIR_FG] =
      wcell->pixels[sorted_pixels[SYMBOL_N_PIXELS - 1]].col;
}

typedef struct {
  int channel;
  int pen;
} MedianColorSpec;

static Color work_cell_get_median_color(WorkCell *wcell,
                                        const Symbol *sym,
                                        MedianColorSpec spec) {
  int population = spec.pen == COLOR_PAIR_FG ? sym->popcount
                                             : SYMBOL_N_PIXELS - sym->popcount;
  int rank = population / 2;
  const uint8_t *sorted_pixels =
      work_cell_get_sorted_pixels(wcell, spec.channel);
  int seen = 0;

  for (int index = 0; index < SYMBOL_N_PIXELS; ++index) {
    uint8_t pixel = sorted_pixels[index];
    seen += sym->coverage[pixel] ^ (spec.pen ^ 1);
    if (seen > rank) {
      return wcell->pixels[pixel].col;
    }
  }

  abort();
}

void work_cell_get_median_colors_for_symbol(WorkCell *wcell,
                                            const Symbol *sym,
                                            ColorPair *color_pair_out) {
  int bg_ch = 0;
  int fg_ch = 0;

  /* This is extremely slow and makes almost no difference */
  work_cell_get_dominant_channels_for_symbol(wcell, sym, &bg_ch, &fg_ch);

  if (bg_ch < 0) {
    color_pair_out->colors[0] = color_pair_out->colors[1] =
        work_cell_get_median_color(
            wcell,
            sym,
            (MedianColorSpec){.channel = fg_ch, .pen = COLOR_PAIR_FG});
  } else if (fg_ch < 0) {
    color_pair_out->colors[0] = color_pair_out->colors[1] =
        work_cell_get_median_color(
            wcell,
            sym,
            (MedianColorSpec){.channel = bg_ch, .pen = COLOR_PAIR_BG});
  } else {
    color_pair_out->colors[COLOR_PAIR_FG] = work_cell_get_median_color(
        wcell, sym, (MedianColorSpec){.channel = fg_ch, .pen = COLOR_PAIR_FG});
    color_pair_out->colors[COLOR_PAIR_BG] = work_cell_get_median_color(
        wcell, sym, (MedianColorSpec){.channel = bg_ch, .pen = COLOR_PAIR_BG});
  }
}
