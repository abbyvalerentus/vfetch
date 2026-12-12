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

#include "canvas.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "canvas-config.h"
#include "common.h"
#include "internal/batch.h"
#include "internal/canvas-internal.h"
#include "internal/canvas-printer.h"
#include "internal/color.h"
#include "internal/dither.h"
#include "internal/iterm2-canvas.h"
#include "internal/kitty-canvas.h"
#include "internal/palette.h"
#include "internal/pixops.h"
#include "internal/private.h"
#include "internal/sixel-canvas.h"
#include "internal/work-cell.h"
#include "placement.h"
#include "render-threads.h"
#include "renderer-support.h"
#include "symbol-map.h"
#include "term-db.h"
#include "term-info.h"

enum {
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
};
#include "support.h"

/**
 * SECTION:chafa-canvas
 * @title: Canvas
 * @short_description: A canvas that renders to text
 *
 * A #Canvas is a canvas that can render its contents as text strings.
 *
 * To create a new #Canvas, use canvas_new (). If you want to
 * specify any parameters, like the geometry, color space and so on, you
 * must create a #CanvasConfig first.
 *
 * You can draw an image to the canvas using canvas_draw_all_pixels ()
 * and create an ANSI text (or sixel) representation of the canvas' current
 * contents using canvas_build_ansi ().
 **/

/* Used for cell initialization. May be added up over multiple cells, so a
 * low multiple needs to fit in an integer. */
#define SYMBOL_ERROR_MAX (INT_MAX / 8)

/* Max candidates to consider in pick_symbol_and_colors_fast(). This is also
 * limited by a similar constant in symbol-map.c */
enum { N_CANDIDATES_MAX = 8 };

/* Dithering */
#define DITHER_BASE_INTENSITY_FGBG 1.0F
#define DITHER_BASE_INTENSITY_8C 0.5F
#define DITHER_BASE_INTENSITY_16C 0.25F
#define DITHER_BASE_INTENSITY_256C 0.1F

typedef struct {
  ColorPair colors;
  int error;
} SymbolEval;

typedef struct {
  ColorPair colors;
  int error[2];
} SymbolEval2;

enum {
  COLOR_MIDPOINT = (UINT8_MAX + 1) / 2,
};
static const uint32_t OPAQUE_ALPHA_MASK = UINT32_C(0xFF000000);
static const uint32_t DEFAULT_BG_ARGB = UINT32_C(0xFF7F7F7F);

static Color threshold_alpha(Color col, int alpha_threshold) {
  col.ch[3] = col.ch[3] < alpha_threshold ? 0 : UINT8_MAX;
  return col;
}

static int color_to_rgb(const Canvas *canvas, Color col) {
  col = threshold_alpha(col, canvas->config.alpha_threshold);
  if (col.ch[3] == 0) {
    return -1;
  }

  return ((int)col.ch[0] << PACKED_BYTE_2_SHIFT) |
         ((int)col.ch[1] << CHAR_BIT) | (int)col.ch[2];
}

static int packed_rgba_to_rgb(const Canvas *canvas, uint32_t rgba) {
  Color col;

  unpack_color(rgba, &col);
  return color_to_rgb(canvas, col);
}

static Color packed_rgb_to_color(int rgb) {
  Color col;

  if (rgb < 0) {
    col.ch[0] = COLOR_MIDPOINT;
    col.ch[1] = COLOR_MIDPOINT;
    col.ch[2] = COLOR_MIDPOINT;
    col.ch[3] = 0x00;
  } else {
    col.ch[0] = (uint8_t)((rgb >> PACKED_BYTE_2_SHIFT) & UINT8_MAX);
    col.ch[1] = (uint8_t)((rgb >> CHAR_BIT) & UINT8_MAX);
    col.ch[2] = (uint8_t)(rgb & UINT8_MAX);
    col.ch[3] = UINT8_MAX;
  }

  return col;
}

static uint32_t packed_rgb_to_rgba(int rgb) {
  Color col;

  col = packed_rgb_to_color(rgb);
  return pack_color(&col);
}

static int16_t
packed_rgb_to_index(const Canvas *canvas, const Palette *palette, int rgb) {
  ColorCandidates ccand;
  Color col;

  if (rgb < 0) {
    return PALETTE_INDEX_TRANSPARENT;
  }

  col = packed_rgb_to_color(rgb);
  palette_lookup_nearest(palette, canvas->config.color_space, &col, &ccand);
  return ccand.index[0];
}

static uint32_t transparent_cell_color(CanvasMode canvas_mode) {
  if (canvas_mode == CANVAS_MODE_TRUECOLOR) {
    const Color col = {{COLOR_MIDPOINT, COLOR_MIDPOINT, COLOR_MIDPOINT, 0x00}};
    return pack_color(&col);
  }
  return PALETTE_INDEX_TRANSPARENT;
}

static void eval_symbol_colors(Canvas *canvas,
                               WorkCell *wcell,
                               const Symbol *sym,
                               SymbolEval *eval) {
  if (canvas->config.color_extractor == COLOR_EXTRACTOR_AVERAGE) {
    work_cell_get_mean_colors_for_symbol(wcell, sym, &eval->colors);
  } else {
    work_cell_get_median_colors_for_symbol(wcell, sym, &eval->colors);
  }
}

static void eval_symbol_colors_wide(Canvas *canvas,
                                    WorkCell *wcell_a,
                                    WorkCell *wcell_b,
                                    const Symbol *sym_a,
                                    const Symbol *sym_b,
                                    SymbolEval2 *eval) {
  SymbolEval part_eval[2];

  eval_symbol_colors(canvas, wcell_a, sym_a, &part_eval[0]);
  eval_symbol_colors(canvas, wcell_b, sym_b, &part_eval[1]);

  eval->colors.colors[COLOR_PAIR_FG] =
      color_average_2(part_eval[0].colors.colors[COLOR_PAIR_FG],
                      part_eval[1].colors.colors[COLOR_PAIR_FG]);
  eval->colors.colors[COLOR_PAIR_BG] =
      color_average_2(part_eval[0].colors.colors[COLOR_PAIR_BG],
                      part_eval[1].colors.colors[COLOR_PAIR_BG]);
}

static int calc_cell_error_plain(const Pixel *block,
                                 const ColorPair *color_pair,
                                 const uint8_t *cov,
                                 int error_limit) {
  int error = 0;

  /* Each row adds a nonnegative error. Stop once the candidate cannot win. */
  for (int row = 0; row < SYMBOL_HEIGHT_PIXELS && error < error_limit; row++) {
    for (int column = 0; column < SYMBOL_WIDTH_PIXELS; column++) {
      const Color *color = &color_pair->colors[*cov++];
      const Color *pixel = &(block++)->col;
      const int alpha = color->ch[3] - pixel->ch[3];
      error += COLOR_DIFF_FAST(color, pixel) + (alpha * alpha);
    }
  }

  return error;
}

static void eval_symbol_error(const WorkCell *wcell,
                              const Symbol *sym,
                              SymbolEval *eval,
                              int error_limit,
                              const Palette *fg_palette,
                              const Palette *bg_palette,
                              ColorSpace color_space) {
  const uint8_t *covp = (uint8_t *)&sym->coverage[0];
  ColorPair pair;

  if (!bg_palette) {
    bg_palette = fg_palette;
  }
  if (!fg_palette) {
    fg_palette = bg_palette;
  }

  if (fg_palette) {
    pair.colors[COLOR_PAIR_FG] = *palette_get_color(
        fg_palette,
        color_space,
        palette_lookup_nearest(fg_palette,
                               color_space,
                               &eval->colors.colors[COLOR_PAIR_FG],
                               NULL));
    pair.colors[COLOR_PAIR_BG] = *palette_get_color(
        bg_palette,
        color_space,
        palette_lookup_nearest(bg_palette,
                               color_space,
                               &eval->colors.colors[COLOR_PAIR_BG],
                               NULL));
  } else {
    pair = eval->colors;
  }

  eval->error = calc_cell_error_plain(wcell->pixels, &pair, covp, error_limit);
}

static void eval_symbol_error_wide(const WorkCell *wcell_a,
                                   const WorkCell *wcell_b,
                                   const Symbol2 *sym,
                                   SymbolEval2 *wide_eval,
                                   int error_limit,
                                   const Palette *fg_palette,
                                   const Palette *bg_palette,
                                   ColorSpace color_space) {
  SymbolEval eval = {.colors = wide_eval->colors};

  eval_symbol_error(wcell_a,
                    &sym->sym[0],
                    &eval,
                    error_limit,
                    fg_palette,
                    bg_palette,
                    color_space);
  wide_eval->error[0] = eval.error;
  wide_eval->error[1] = 0;
  if (eval.error < error_limit) {
    eval_symbol_error(wcell_b,
                      &sym->sym[1],
                      &eval,
                      error_limit - eval.error,
                      fg_palette,
                      bg_palette,
                      color_space);
    wide_eval->error[1] = eval.error;
  }
}

static void eval_symbol(Canvas *canvas,
                        WorkCell *wcell,
                        int sym_index,
                        int *best_sym_index_out,
                        SymbolEval *best_eval_inout) {
  const Symbol *sym = NULL;
  SymbolEval eval;

  sym = &canvas->config.symbol_map.symbols[sym_index];

  if (canvas->config.fg_only_enabled) {
    eval.colors = canvas->default_colors;
  } else {
    eval_symbol_colors(canvas, wcell, sym, &eval);
  }

  if (canvas->use_quantized_error) {
    eval_symbol_error(wcell,
                      sym,
                      &eval,
                      best_eval_inout->error,
                      &canvas->fg_palette,
                      &canvas->bg_palette,
                      canvas->config.color_space);
  } else {
    eval_symbol_error(wcell,
                      sym,
                      &eval,
                      best_eval_inout->error,
                      NULL,
                      NULL,
                      canvas->config.color_space);
  }

  if (eval.error < best_eval_inout->error) {
    *best_sym_index_out = sym_index;
    *best_eval_inout = eval;
  }
}

static void eval_symbol_wide(Canvas *canvas,
                             WorkCell *wcell_a,
                             WorkCell *wcell_b,
                             int sym_index,
                             int *best_sym_index_out,
                             SymbolEval2 *best_eval_inout) {
  const Symbol2 *sym2 = NULL;
  SymbolEval2 eval;
  const int best_error = best_eval_inout->error[0] + best_eval_inout->error[1];

  sym2 = &canvas->config.symbol_map.symbols2[sym_index];

  if (canvas->config.fg_only_enabled) {
    eval.colors = canvas->default_colors;
  } else {
    eval_symbol_colors_wide(
        canvas, wcell_a, wcell_b, &sym2->sym[0], &sym2->sym[1], &eval);
  }

  if (canvas->use_quantized_error) {
    eval_symbol_error_wide(wcell_a,
                           wcell_b,
                           sym2,
                           &eval,
                           best_error,
                           &canvas->fg_palette,
                           &canvas->bg_palette,
                           canvas->config.color_space);
  } else {
    eval_symbol_error_wide(wcell_a,
                           wcell_b,
                           sym2,
                           &eval,
                           best_error,
                           NULL,
                           NULL,
                           canvas->config.color_space);
  }

  if (eval.error[0] + eval.error[1] < best_error) {
    *best_sym_index_out = sym_index;
    *best_eval_inout = eval;
  }
}

static void pick_symbol_and_colors_slow(Canvas *canvas,
                                        WorkCell *wcell,
                                        uint32_t *sym_out,
                                        ColorPair *color_pair_out,
                                        int *error_out) {
  SymbolEval best_eval;
  int best_symbol = -1;
  int element_index = 0;

  /* Find best symbol. All symbols are candidates. */

  best_eval.error = SYMBOL_ERROR_MAX;

  for (element_index = 0;
       best_eval.error > 0 &&
       canvas->config.symbol_map.symbols[element_index].c != 0;
       element_index++) {
    eval_symbol(canvas, wcell, element_index, &best_symbol, &best_eval);
  }

  /* Output */

  assert(best_symbol >= 0);

  if (canvas->extract_colors && canvas->config.fg_only_enabled) {
    eval_symbol_colors(canvas,
                       wcell,
                       &canvas->config.symbol_map.symbols[best_symbol],
                       &best_eval);
  }

  *sym_out = canvas->config.symbol_map.symbols[best_symbol].c;
  *color_pair_out = best_eval.colors;

  if (error_out) {
    *error_out = best_eval.error;
  }
}

static void pick_symbol_and_colors_wide_slow(Canvas *canvas,
                                             WorkCell *wcell_a,
                                             WorkCell *wcell_b,
                                             uint32_t *sym_out,
                                             SymbolEval2 *eval_out) {
  SymbolEval2 best_eval;
  int best_symbol = -1;
  int element_index = 0;

  /* Find best symbol. All symbols are candidates. */

  best_eval.error[0] = best_eval.error[1] = SYMBOL_ERROR_MAX;

  for (element_index = 0;
       best_eval.error[0] + best_eval.error[1] > 0 &&
       canvas->config.symbol_map.symbols2[element_index].sym[0].c != 0;
       element_index++) {
    eval_symbol_wide(
        canvas, wcell_a, wcell_b, element_index, &best_symbol, &best_eval);
  }

  /* Output */

  assert(best_symbol >= 0);

  if (canvas->extract_colors && canvas->config.fg_only_enabled) {
    eval_symbol_colors_wide(
        canvas,
        wcell_a,
        wcell_b,
        &canvas->config.symbol_map.symbols2[best_symbol].sym[0],
        &canvas->config.symbol_map.symbols2[best_symbol].sym[1],
        &best_eval);
  }

  *sym_out = canvas->config.symbol_map.symbols2[best_symbol].sym[0].c;
  *eval_out = best_eval;
}

static void pick_symbol_and_colors_fast(Canvas *canvas,
                                        WorkCell *wcell,
                                        uint32_t *sym_out,
                                        ColorPair *color_pair_out,
                                        int *error_out) {
  ColorPair color_pair;
  uint64_t bitmap = 0;
  Candidate candidates[N_CANDIDATES_MAX];
  int n_candidates = 0;
  SymbolEval best_eval;
  int best_symbol = 0;
  int element_index = 0;

  /* Generate short list of candidates */

  if (canvas->extract_colors && !canvas->config.fg_only_enabled) {
    work_cell_get_contrasting_color_pair(wcell, &color_pair);
  } else {
    color_pair = canvas->default_colors;
  }

  bitmap = work_cell_to_bitmap(wcell, &color_pair);
  n_candidates =
      (int)CLAMP(canvas->work_factor_int, 1U, (unsigned int)N_CANDIDATES_MAX);

  symbol_map_find_candidates(&canvas->config.symbol_map,
                             bitmap,
                             canvas->consider_inverted,
                             candidates,
                             &n_candidates);

  assert(n_candidates > 0);

  /* Find best candidate */

  best_symbol = -1;
  best_eval.error = SYMBOL_ERROR_MAX;

  for (element_index = 0; element_index < n_candidates && best_eval.error > 0;
       element_index++) {
    eval_symbol(canvas,
                wcell,
                candidates[element_index].symbol_index,
                &best_symbol,
                &best_eval);
  }

  /* Output */

  assert(best_symbol >= 0);

  if (canvas->extract_colors && canvas->config.fg_only_enabled) {
    eval_symbol_colors(canvas,
                       wcell,
                       &canvas->config.symbol_map.symbols[best_symbol],
                       &best_eval);
  }

  *sym_out = canvas->config.symbol_map.symbols[best_symbol].c;
  *color_pair_out = best_eval.colors;

  if (error_out) {
    *error_out = best_eval.error;
  }
}

static void pick_symbol_and_colors_wide_fast(Canvas *canvas,
                                             WorkCell *wcell_a,
                                             WorkCell *wcell_b,
                                             uint32_t *sym_out,
                                             SymbolEval2 *eval_out) {
  ColorPair color_pair;
  uint64_t bitmaps[2];
  Candidate candidates[N_CANDIDATES_MAX];
  int n_candidates = 0;
  SymbolEval2 best_eval;
  int best_symbol = 0;
  int element_index = 0;

  /* Generate short list of candidates */

  if (canvas->config.canvas_mode == CANVAS_MODE_FGBG ||
      canvas->config.canvas_mode == CANVAS_MODE_FGBG_BGFG) {
    color_pair = canvas->default_colors;
  } else {
    ColorPair color_pair_part[2];

    work_cell_get_contrasting_color_pair(wcell_a, &color_pair_part[0]);
    work_cell_get_contrasting_color_pair(wcell_b, &color_pair_part[1]);

    color_pair.colors[0] = color_average_2(color_pair_part[0].colors[0],
                                           color_pair_part[1].colors[0]);
    color_pair.colors[1] = color_average_2(color_pair_part[0].colors[1],
                                           color_pair_part[1].colors[1]);
  }

  bitmaps[0] = work_cell_to_bitmap(wcell_a, &color_pair);
  bitmaps[1] = work_cell_to_bitmap(wcell_b, &color_pair);
  n_candidates =
      (int)CLAMP(canvas->work_factor_int, 1U, (unsigned int)N_CANDIDATES_MAX);

  symbol_map_find_wide_candidates(&canvas->config.symbol_map,
                                  bitmaps,
                                  canvas->consider_inverted,
                                  candidates,
                                  &n_candidates);

  assert(n_candidates > 0);

  /* Find best candidate */

  best_symbol = -1;
  best_eval.error[0] = best_eval.error[1] = SYMBOL_ERROR_MAX;

  for (element_index = 0; element_index < n_candidates &&
                          best_eval.error[0] + best_eval.error[1] > 0;
       element_index++) {
    eval_symbol_wide(canvas,
                     wcell_a,
                     wcell_b,
                     candidates[element_index].symbol_index,
                     &best_symbol,
                     &best_eval);
  }

  /* Output */

  assert(best_symbol >= 0);

  if (canvas->extract_colors && canvas->config.fg_only_enabled) {
    eval_symbol_colors_wide(
        canvas,
        wcell_a,
        wcell_b,
        &canvas->config.symbol_map.symbols2[best_symbol].sym[0],
        &canvas->config.symbol_map.symbols2[best_symbol].sym[1],
        &best_eval);
  }

  *sym_out = canvas->config.symbol_map.symbols2[best_symbol].sym[0].c;
  *eval_out = best_eval;
}

static const Color *get_palette_color_with_color_space(Palette *palette,
                                                       int index,
                                                       ColorSpace color_space) {
  return palette_get_color(palette, color_space, index);
}

static const Color *
get_palette_color(Canvas *canvas, Palette *palette, int index) {
  return get_palette_color_with_color_space(
      palette, index, canvas->config.color_space);
}

static void
apply_fill_fg_only(Canvas *canvas, const WorkCell *wcell, CanvasCell *cell) {
  Color mean;
  ColorCandidates ccand;
  int fg_value = 0;
  int bg_value = 0;
  int mean_value = 0;
  int n_bits = 0;
  Candidate sym_cand;
  int n_sym_cands = 1;

  if (canvas->config.fill_symbol_map.n_symbols == 0) {
    return;
  }

  work_cell_calc_mean_color(wcell, &mean);

  if (canvas->config.canvas_mode == CANVAS_MODE_TRUECOLOR) {
    cell->fg_color = pack_color(&mean);
  } else {
    palette_lookup_nearest(
        &canvas->fg_palette, canvas->config.color_space, &mean, &ccand);
    cell->fg_color = (uint32_t)(ccand.index[0]);
  }

  cell->bg_color = transparent_cell_color(canvas->config.canvas_mode);

  /* FIXME: Do we care enough to weight channels properly here, or convert from
   * DIN99d? Output looks acceptable without. Would have to check if it makes a
   * noticeable difference. */
  fg_value = (canvas->default_colors.colors[COLOR_PAIR_FG].ch[0] +
              canvas->default_colors.colors[COLOR_PAIR_FG].ch[1] +
              canvas->default_colors.colors[COLOR_PAIR_FG].ch[2]) /
             3;
  bg_value = (canvas->default_colors.colors[COLOR_PAIR_BG].ch[0] +
              canvas->default_colors.colors[COLOR_PAIR_BG].ch[1] +
              canvas->default_colors.colors[COLOR_PAIR_BG].ch[2]) /
             3;
  mean_value = (mean.ch[0] + mean.ch[1] + mean.ch[2]) / 3;

  n_bits = ((mean_value * SYMBOL_N_PIXELS) + COLOR_MIDPOINT) / UINT8_MAX;
  if (fg_value < bg_value) {
    n_bits = SYMBOL_N_PIXELS - n_bits;
  }

  symbol_map_find_fill_candidates(
      &canvas->config.fill_symbol_map, n_bits, false, &sym_cand, &n_sym_cands);

  cell->c = canvas->config.fill_symbol_map.symbols[sym_cand.symbol_index].c;
}

static void
apply_fill(Canvas *canvas, const WorkCell *wcell, CanvasCell *cell) {
  Color mean;
  Color col[3];
  ColorCandidates ccand;
  Candidate sym_cand;
  int n_sym_cands = 1;
  int element_index = 0;
  int best_i = 0;
  int error = 0;
  int best_error = INT_MAX;

  if (canvas->config.fill_symbol_map.n_symbols == 0) {
    return;
  }

  work_cell_calc_mean_color(wcell, &mean);

  switch (canvas->config.canvas_mode) {
    case CANVAS_MODE_TRUECOLOR:
      cell->bg_color = cell->fg_color = pack_color(&mean);
      symbol_map_find_fill_candidates(
          &canvas->config.fill_symbol_map, 0, false, &sym_cand, &n_sym_cands);
      cell->c = canvas->config.fill_symbol_map.symbols[sym_cand.symbol_index].c;
      return;
    case CANVAS_MODE_INDEXED_256:
    case CANVAS_MODE_INDEXED_240:
    case CANVAS_MODE_INDEXED_16:
    case CANVAS_MODE_INDEXED_8:
      palette_lookup_nearest(
          &canvas->fg_palette, canvas->config.color_space, &mean, &ccand);
      break;
    case CANVAS_MODE_INDEXED_16_8: {
      ColorCandidates ccand_bg;

      palette_lookup_nearest(
          &canvas->fg_palette, canvas->config.color_space, &mean, &ccand);
      palette_lookup_nearest(
          &canvas->bg_palette, canvas->config.color_space, &mean, &ccand_bg);

      if (ccand.index[0] != ccand_bg.index[0]) {
        if (ccand.index[1] == ccand_bg.index[0]) {
          ccand.index[1] = ccand_bg.index[1];
        }
        ccand.index[0] = ccand_bg.index[0];
      }
      break;
    }
    case CANVAS_MODE_FGBG_BGFG:
    case CANVAS_MODE_FGBG:
      ccand.index[0] = PALETTE_INDEX_FG;
      ccand.index[1] = PALETTE_INDEX_BG;
      break;
    case CANVAS_MODE_MAX:
    default:
      abort();
  }

  col[0] = *get_palette_color(canvas, &canvas->fg_palette, ccand.index[0]);
  col[1] = *get_palette_color(canvas, &canvas->fg_palette, ccand.index[1]);

  /* In FGBG modes, background and transparency is the same thing. Make
   * sure we have two opaque colors for correct interpolation. */
  if (canvas->config.canvas_mode == CANVAS_MODE_FGBG_BGFG ||
      canvas->config.canvas_mode == CANVAS_MODE_FGBG) {
    col[1].ch[3] = UINT8_MAX;
  }

  /* Make the primary color correspond to cell's BG pen, so mostly transparent
   * cells will get a transparent BG; terminals typically don't support
   * transparency in the FG pen. BG is also likely to cover a greater area. */
  for (element_index = 0; element_index <= SYMBOL_N_PIXELS; element_index++) {
    col[2].ch[0] = (uint8_t)((col[0].ch[0] * (SYMBOL_N_PIXELS - element_index) +
                              col[1].ch[0] * element_index) /
                             SYMBOL_N_PIXELS);
    col[2].ch[1] = (uint8_t)((col[0].ch[1] * (SYMBOL_N_PIXELS - element_index) +
                              col[1].ch[1] * element_index) /
                             SYMBOL_N_PIXELS);
    col[2].ch[2] = (uint8_t)((col[0].ch[2] * (SYMBOL_N_PIXELS - element_index) +
                              col[1].ch[2] * element_index) /
                             SYMBOL_N_PIXELS);
    col[2].ch[3] = (uint8_t)((col[0].ch[3] * (SYMBOL_N_PIXELS - element_index) +
                              col[1].ch[3] * element_index) /
                             SYMBOL_N_PIXELS);

    error = COLOR_DIFF_FAST(&mean, &col[2]);
    if (error < best_error) {
      /* In FGBG mode there's no way to invert or set the BG color, so
       * assign the primary color to FG pen instead. */
      best_i = (canvas->config.canvas_mode == CANVAS_MODE_FGBG
                    ? SYMBOL_N_PIXELS - element_index
                    : element_index);
      best_error = error;
    }
  }

  symbol_map_find_fill_candidates(&canvas->config.fill_symbol_map,
                                  best_i,
                                  canvas->consider_inverted &&
                                      canvas->config.canvas_mode !=
                                          CANVAS_MODE_INDEXED_16_8,
                                  &sym_cand,
                                  &n_sym_cands);

  /* If we end up with a featureless symbol (space or fill), make
   * FG color equal to BG. Don't do this in FGBG mode, as it does not permit
   * color manipulation. */
  if (canvas->config.canvas_mode != CANVAS_MODE_FGBG &&
      canvas->config.canvas_mode != CANVAS_MODE_INDEXED_16_8) {
    if (best_i == 0) {
      ccand.index[1] = ccand.index[0];
    } else if (best_i == SYMBOL_N_PIXELS) {
      ccand.index[0] = ccand.index[1];
    }
  }

  if (sym_cand.is_inverted) {
    cell->fg_color = (uint32_t)(ccand.index[0]);
    cell->bg_color = (uint32_t)(ccand.index[1]);
  } else {
    cell->fg_color = (uint32_t)(ccand.index[1]);
    cell->bg_color = (uint32_t)(ccand.index[0]);
  }

  cell->c = canvas->config.fill_symbol_map.symbols[sym_cand.symbol_index].c;
}

static void quantize_colors_for_cell_16_8(Canvas *canvas,
                                          CanvasCell *cell,
                                          const ColorPair *color_pair) {
  enum { BRIGHT_COLOR_INDEX_MIN = 8, BRIGHT_COLOR_INDEX_MAX = 15 };

  /* First pick both colors from FG palette to see if we should eliminate the
   * FG/BG distinction. This is necessary to prevent artifacts in solid color
   * (fg-bg-fg-bg etc). */

  /* TODO: Investigate if we could just force evaluation of the solid symbol
   * instead. */

  cell->fg_color =
      (uint32_t)palette_lookup_nearest(&canvas->fg_palette,
                                       canvas->config.color_space,
                                       &color_pair->colors[COLOR_PAIR_FG],
                                       NULL);
  cell->bg_color =
      (uint32_t)palette_lookup_nearest(&canvas->fg_palette,
                                       canvas->config.color_space,
                                       &color_pair->colors[COLOR_PAIR_BG],
                                       NULL);

  if (cell->fg_color == cell->bg_color &&
      cell->fg_color >= BRIGHT_COLOR_INDEX_MIN &&
      cell->fg_color <= BRIGHT_COLOR_INDEX_MAX) {
    /* Chosen FG and BG colors should ideally be the same, but BG palette does
     * not allow it. Use the solid char with FG color if we have one, else fall
     * back to using the closest match from the BG palette for both FG and BG.
     */

    if (canvas->solid_char) {
      cell->c = canvas->solid_char;
      cell->bg_color =
          (uint32_t)palette_lookup_nearest(&canvas->bg_palette,
                                           canvas->config.color_space,
                                           &color_pair->colors[COLOR_PAIR_FG],
                                           NULL);
    } else {
      cell->fg_color = cell->bg_color =
          (uint32_t)palette_lookup_nearest(&canvas->bg_palette,
                                           canvas->config.color_space,
                                           &color_pair->colors[COLOR_PAIR_FG],
                                           NULL);
    }
  } else {
    cell->bg_color =
        (uint32_t)palette_lookup_nearest(&canvas->bg_palette,
                                         canvas->config.color_space,
                                         &color_pair->colors[COLOR_PAIR_BG],
                                         NULL);
  }
}

static void update_cell_colors(Canvas *canvas,
                               CanvasCell *cell_out,
                               const ColorPair *color_pair) {
  if (canvas->config.canvas_mode == CANVAS_MODE_INDEXED_256 ||
      canvas->config.canvas_mode == CANVAS_MODE_INDEXED_240 ||
      canvas->config.canvas_mode == CANVAS_MODE_INDEXED_16 ||
      canvas->config.canvas_mode == CANVAS_MODE_INDEXED_8 ||
      canvas->config.canvas_mode == CANVAS_MODE_FGBG_BGFG ||
      canvas->config.canvas_mode == CANVAS_MODE_FGBG) {
    cell_out->fg_color =
        (uint32_t)palette_lookup_nearest(&canvas->fg_palette,
                                         canvas->config.color_space,
                                         &color_pair->colors[COLOR_PAIR_FG],
                                         NULL);
    cell_out->bg_color =
        (uint32_t)palette_lookup_nearest(&canvas->bg_palette,
                                         canvas->config.color_space,
                                         &color_pair->colors[COLOR_PAIR_BG],
                                         NULL);
  } else if (canvas->config.canvas_mode == CANVAS_MODE_INDEXED_16_8) {
    quantize_colors_for_cell_16_8(canvas, cell_out, color_pair);
  } else {
    cell_out->fg_color = pack_color(&color_pair->colors[COLOR_PAIR_FG]);
    cell_out->bg_color = pack_color(&color_pair->colors[COLOR_PAIR_BG]);
  }

  if (canvas->config.fg_only_enabled) {
    cell_out->bg_color = transparent_cell_color(canvas->config.canvas_mode);
  }
}

static int
update_cell(Canvas *canvas, WorkCell *work_cell, CanvasCell *cell_out) {
  uint32_t sym = 0;
  ColorPair color_pair;
  int sym_error = 0;

  if (canvas->config.symbol_map.n_symbols == 0) {
    return SYMBOL_ERROR_MAX;
  }

  if (canvas->work_factor_int >= EXHAUSTIVE_SEARCH_MIN_WORK) {
    pick_symbol_and_colors_slow(
        canvas, work_cell, &sym, &color_pair, &sym_error);
  } else {
    pick_symbol_and_colors_fast(
        canvas, work_cell, &sym, &color_pair, &sym_error);
  }

  cell_out->c = sym;
  update_cell_colors(canvas, cell_out, &color_pair);

  /* FIXME: It would probably be better to do the fgbg/bgfg blank symbol check
   * from emit_ansi_fgbg_bgfg() here. */

  return sym_error;
}

static void update_cells_wide(Canvas *canvas,
                              WorkCell *work_cell_a,
                              WorkCell *work_cell_b,
                              CanvasCell *cell_a_out,
                              CanvasCell *cell_b_out,
                              int *error_a_out,
                              int *error_b_out) {
  uint32_t sym = 0;
  SymbolEval2 eval;

  *error_a_out = *error_b_out = SYMBOL_ERROR_MAX;

  if (canvas->config.symbol_map.n_symbols2 == 0) {
    return;
  }

  if (canvas->work_factor_int >= EXHAUSTIVE_SEARCH_MIN_WORK) {
    pick_symbol_and_colors_wide_slow(
        canvas, work_cell_a, work_cell_b, &sym, &eval);
  } else {
    pick_symbol_and_colors_wide_fast(
        canvas, work_cell_a, work_cell_b, &sym, &eval);
  }

  *error_a_out = eval.error[0];
  *error_b_out = eval.error[1];
  cell_a_out->c = sym;
  cell_b_out->c = 0;
  update_cell_colors(canvas, cell_a_out, &eval.colors);
  cell_b_out->fg_color = cell_a_out->fg_color;
  cell_b_out->bg_color = cell_a_out->bg_color;

  /* quantize_colors_for_cell_16_8() can revert the char to solid, and
   * the solid char is always narrow. Extend it to both cells. */
  if (cell_a_out->c == canvas->solid_char) {
    cell_b_out->c = cell_a_out->c;
  }
}

/* Number of entries in our cell ring buffer. This allows us to do lookback
 * and replace single-cell symbols with double-cell ones if it improves
 * the error value. */
#define N_BUF_CELLS 4

/* Calculate index after positive or negative wraparound(s) */
#define BUF_CELL_INDEX(i) (((i) + N_BUF_CELLS) % N_BUF_CELLS)

static void
fill_featureless_cell(Canvas *canvas, const WorkCell *wcell, CanvasCell *cell) {
  /* FIXME: Check popcount == 0 or == 64 instead of symbol char */
  if (cell->c != 0 && (cell->c == ' ' || cell->c == CODEPOINT_FULL_BLOCK ||
                       cell->fg_color == cell->bg_color)) {
    if (canvas->config.fg_only_enabled) {
      apply_fill_fg_only(canvas, wcell, cell);
      cell->bg_color = transparent_cell_color(canvas->config.canvas_mode);
    } else {
      apply_fill(canvas, wcell, cell);
    }
  }
}

static void update_cells_row(Canvas *canvas, int row) {
  CanvasCell *cells = NULL;
  WorkCell work_cells[N_BUF_CELLS];
  int cell_errors[N_BUF_CELLS];
  int cell_x = 0;
  int cell_y = 0;

  cells = &canvas->cells[(size_t)row * (size_t)canvas->config.width];
  cell_y = row;

  for (cell_x = 0; cell_x < canvas->config.width; cell_x++) {
    int buf_index = cell_x % N_BUF_CELLS;
    WorkCell *wcell = &work_cells[buf_index];
    CanvasCell wide_cells[2];
    int wide_cell_errors[2];

    memset(&cells[cell_x], 0, sizeof(cells[cell_x]));
    cells[cell_x].c = ' ';

    work_cell_init(wcell, canvas->pixels, canvas->width_pixels, cell_x, cell_y);
    cell_errors[buf_index] = update_cell(canvas, wcell, &cells[cell_x]);

    /* Try wide symbol */

    /* FIXME: If we're overlapping the rightmost half of a wide symbol,
     * try to revert it to two regular symbols and overwrite the rightmost
     * one. */

    if (cell_x >= 1 && cells[cell_x - 1].c != 0) {
      int wide_buf_index[2];

      wide_buf_index[0] = BUF_CELL_INDEX(cell_x - 1);
      wide_buf_index[1] = buf_index;

      update_cells_wide(canvas,
                        &work_cells[wide_buf_index[0]],
                        &work_cells[wide_buf_index[1]],
                        &wide_cells[0],
                        &wide_cells[1],
                        &wide_cell_errors[0],
                        &wide_cell_errors[1]);

      if (wide_cell_errors[0] + wide_cell_errors[1] <
          cell_errors[wide_buf_index[0]] + cell_errors[wide_buf_index[1]]) {
        cells[cell_x - 1] = wide_cells[0];
        cells[cell_x] = wide_cells[1];
        cell_errors[wide_buf_index[0]] = wide_cell_errors[0];
        cell_errors[wide_buf_index[1]] = wide_cell_errors[1];
      }
    }

    fill_featureless_cell(canvas, wcell, &cells[cell_x]);

    /* If cell is still featureless after fill, use blank_char consistently */

    if (cells[cell_x].c != 0 &&
        (cells[cell_x].c == ' ' ||
         cells[cell_x].fg_color == cells[cell_x].bg_color)) {
      cells[cell_x].c = canvas->blank_char;

      /* Copy FG color from previous cell in order to avoid emitting
       * unnecessary control sequences changing it, but only if we're 100%
       * sure the "blank" char has no foreground features. It's safest to
       * permit this optimization only with ASCII space. */
      if (canvas->blank_char == ' ' && cell_x > 0) {
        cells[cell_x].fg_color = cells[cell_x - 1].fg_color;

        /* We may use inverted colors when the foreground is transparent.
         * Some downstream tools don't handle this and will keep
         * modulating the wrong pen. In order to suppress long runs of
         * artifacts, make the (unused) foreground pen opaque (gh#108). */
        if (canvas->config.canvas_mode == CANVAS_MODE_TRUECOLOR) {
          cells[cell_x].fg_color |= OPAQUE_ALPHA_MASK;
        } else if (cells[cell_x].fg_color == PALETTE_INDEX_TRANSPARENT) {
          cells[cell_x].fg_color = PALETTE_INDEX_FG;
        }
      }
    }
  }
}

static void cell_build_worker(BatchInfo *batch, void *context) {
  Canvas *canvas = context;
  int element_index = 0;

  for (element_index = 0; element_index < batch->n_rows; element_index++) {
    update_cells_row(canvas, batch->first_row + element_index);
  }
}

static void update_cells(Canvas *canvas) {
  render_batches((BatchRequest){.context = canvas,
                                .process = cell_build_worker,
                                .finish = NULL,
                                .rows = canvas->config.height,
                                .batch_count = resolve_render_thread_count(),
                                .unit = 1});
}

static void differentiate_channel(uint8_t *dest_channel,
                                  uint8_t reference_channel) {
  enum { MIN_CHANNEL_DIFFERENCE = 5 };
  int diff = 0;

  diff = (int)*dest_channel - (int)reference_channel;

  if (diff >= -MIN_CHANNEL_DIFFERENCE && diff <= 0) {
    *dest_channel =
        (uint8_t)(MAX((int)reference_channel - MIN_CHANNEL_DIFFERENCE, 0));
  } else if (diff <= MIN_CHANNEL_DIFFERENCE && diff >= 0) {
    *dest_channel =
        (uint8_t)(MIN((int)reference_channel + MIN_CHANNEL_DIFFERENCE, 255));
  }
}

static void update_display_colors(Canvas *canvas) {
  Color fg_col;
  Color bg_col;

  unpack_color(canvas->config.fg_color_packed_rgb, &fg_col);
  unpack_color(canvas->config.bg_color_packed_rgb, &bg_col);

  if (canvas->config.color_space == COLOR_SPACE_DIN99D) {
    color_rgb_to_din99d(&fg_col, &canvas->default_colors.colors[COLOR_PAIR_FG]);
    color_rgb_to_din99d(&bg_col, &canvas->default_colors.colors[COLOR_PAIR_BG]);
  } else {
    canvas->default_colors.colors[COLOR_PAIR_FG] = fg_col;
    canvas->default_colors.colors[COLOR_PAIR_BG] = bg_col;
  }

  canvas->default_colors.colors[COLOR_PAIR_FG].ch[3] = UINT8_MAX;
  canvas->default_colors.colors[COLOR_PAIR_BG].ch[3] = 0x00;

  /* When holding the BG, we need to compare against a consistent
   * foreground color for symbol selection by outline. 50% gray
   * yields acceptable results as a stand-in average of all possible
   * colors. The BG color can't be too similar, so push it away a
   * little if needed. This should work with both bright and dark
   * background colors, and the background color doesn't have to
   * be precise.
   *
   * We don't need to do this for monochrome modes, as they use the
   * FG/BG colors directly. */

  if (canvas->extract_colors && canvas->config.fg_only_enabled) {
    int element_index = 0;

    unpack_color(DEFAULT_BG_ARGB,
                 &canvas->default_colors.colors[COLOR_PAIR_FG]);

    for (element_index = 0; element_index < 3; element_index++) {
      differentiate_channel(
          &canvas->default_colors.colors[COLOR_PAIR_BG].ch[element_index],
          canvas->default_colors.colors[COLOR_PAIR_FG].ch[element_index]);
    }
  }
}

static void maybe_clear(Canvas *canvas) {
  size_t element_index = 0;
  size_t count = 0;

  if (!canvas->needs_clear) {
    return;
  }

  count = (size_t)canvas->config.width * (size_t)canvas->config.height;
  for (element_index = 0; element_index < count; element_index++) {
    CanvasCell *cell = &canvas->cells[element_index];

    memset(cell, 0, sizeof(*cell));
    cell->c = ' ';
  }
}

static void setup_palette(Canvas *canvas) {
  PaletteType fg_pal_type = PALETTE_TYPE_DYNAMIC_256;
  PaletteType bg_pal_type = PALETTE_TYPE_DYNAMIC_256;
  Color fg_col;
  Color bg_col;

  unpack_color(canvas->config.fg_color_packed_rgb, &fg_col);
  unpack_color(canvas->config.bg_color_packed_rgb, &bg_col);

  fg_col.ch[3] = UINT8_MAX;
  bg_col.ch[3] = 0x00;

  /* The repetition here kind of sucks, but it'll get better once the
   * palette refactoring is done and subtypes go away. */

  switch (canvas_config_get_canvas_mode(&canvas->config)) {
    case CANVAS_MODE_TRUECOLOR:
      fg_pal_type = PALETTE_TYPE_DYNAMIC_256;
      bg_pal_type = PALETTE_TYPE_DYNAMIC_256;
      break;

    case CANVAS_MODE_INDEXED_256:
      fg_pal_type = PALETTE_TYPE_FIXED_256;
      bg_pal_type = PALETTE_TYPE_FIXED_256;
      break;

    case CANVAS_MODE_INDEXED_240:
      fg_pal_type = PALETTE_TYPE_FIXED_240;
      bg_pal_type = PALETTE_TYPE_FIXED_240;
      break;

    case CANVAS_MODE_INDEXED_16:
      fg_pal_type = PALETTE_TYPE_FIXED_16;
      bg_pal_type = PALETTE_TYPE_FIXED_16;
      break;

    case CANVAS_MODE_INDEXED_16_8:
      fg_pal_type = PALETTE_TYPE_FIXED_16;
      bg_pal_type = PALETTE_TYPE_FIXED_8;
      break;

    case CANVAS_MODE_INDEXED_8:
      fg_pal_type = PALETTE_TYPE_FIXED_8;
      bg_pal_type = PALETTE_TYPE_FIXED_8;
      break;

    case CANVAS_MODE_FGBG_BGFG:
    case CANVAS_MODE_FGBG:
      fg_pal_type = PALETTE_TYPE_FIXED_FGBG;
      bg_pal_type = PALETTE_TYPE_FIXED_FGBG;
      break;

    case CANVAS_MODE_MAX:
    default:
      abort();
  }

  palette_init(&canvas->fg_palette, fg_pal_type);

  palette_set_color(&canvas->fg_palette, PALETTE_INDEX_FG, &fg_col);
  palette_set_color(&canvas->fg_palette, PALETTE_INDEX_BG, &bg_col);

  palette_set_alpha_threshold(&canvas->fg_palette,
                              canvas->config.alpha_threshold);
  palette_set_transparent_index(&canvas->fg_palette, PALETTE_INDEX_TRANSPARENT);

  palette_init(&canvas->bg_palette, bg_pal_type);

  palette_set_color(&canvas->bg_palette, PALETTE_INDEX_FG, &fg_col);
  palette_set_color(&canvas->bg_palette, PALETTE_INDEX_BG, &bg_col);

  palette_set_alpha_threshold(&canvas->bg_palette,
                              canvas->config.alpha_threshold);
  palette_set_transparent_index(&canvas->bg_palette, PALETTE_INDEX_TRANSPARENT);
}

static uint32_t find_best_blank_char(Canvas *canvas) {
  Candidate candidates[N_CANDIDATES_MAX];
  int n_candidates = 0;
  uint32_t best_char = ' ';

  /* Try space (0x20) first */
  if (symbol_map_has_symbol(&canvas->config.symbol_map, ' ') ||
      symbol_map_has_symbol(&canvas->config.fill_symbol_map, ' ')) {
    return ' ';
  }

  n_candidates = N_CANDIDATES_MAX;
  symbol_map_find_fill_candidates(
      &canvas->config.fill_symbol_map, 0, false, candidates, &n_candidates);
  if (n_candidates > 0) {
    best_char =
        canvas->config.fill_symbol_map.symbols[candidates[0].symbol_index].c;
  } else {
    n_candidates = N_CANDIDATES_MAX;
    symbol_map_find_candidates(
        &canvas->config.symbol_map, 0, false, candidates, &n_candidates);
    if (n_candidates > 0) {
      best_char =
          canvas->config.symbol_map.symbols[candidates[0].symbol_index].c;
    }
  }

  return best_char;
}

static uint32_t find_best_solid_char(Canvas *canvas) {
  enum { MAX_SOLID_SYMBOL_DISTANCE = SYMBOL_N_PIXELS / 2 };
  Candidate candidates[N_CANDIDATES_MAX];
  int n_candidates = 0;
  uint32_t best_char = 0;

  /* Try solid block (0x2588) first */
  if (symbol_map_has_symbol(&canvas->config.symbol_map, CODEPOINT_FULL_BLOCK) ||
      symbol_map_has_symbol(&canvas->config.fill_symbol_map,
                            CODEPOINT_FULL_BLOCK)) {
    return CODEPOINT_FULL_BLOCK;
  }

  n_candidates = N_CANDIDATES_MAX;
  symbol_map_find_fill_candidates(&canvas->config.fill_symbol_map,
                                  SYMBOL_N_PIXELS,
                                  false,
                                  candidates,
                                  &n_candidates);
  if (n_candidates > 0 &&
      candidates[0].hamming_distance <= MAX_SOLID_SYMBOL_DISTANCE) {
    best_char =
        canvas->config.fill_symbol_map.symbols[candidates[0].symbol_index].c;
  } else {
    n_candidates = N_CANDIDATES_MAX;
    symbol_map_find_candidates(&canvas->config.symbol_map,
                               UINT64_MAX,
                               false,
                               candidates,
                               &n_candidates);
    if (n_candidates > 0 &&
        candidates[0].hamming_distance <= MAX_SOLID_SYMBOL_DISTANCE) {
      best_char =
          canvas->config.symbol_map.symbols[candidates[0].symbol_index].c;
    }
  }

  return best_char;
}

static void destroy_pixel_canvas(Canvas *canvas) {
  if (canvas->pixel_canvas) {
    if (canvas->config.pixel_mode == PIXEL_MODE_SIXELS) {
      sixel_canvas_destroy(canvas->pixel_canvas);
    } else if (canvas->config.pixel_mode == PIXEL_MODE_KITTY) {
      kitty_canvas_destroy(canvas->pixel_canvas);
    } else if (canvas->config.pixel_mode == PIXEL_MODE_ITERM2) {
      iterm2_canvas_destroy(canvas->pixel_canvas);
    }

    canvas->pixel_canvas = NULL;
  }
}

static void draw_all_pixels(Canvas *canvas,
                            PixelType src_pixel_type,
                            const uint8_t *src_pixels,
                            int src_width,
                            int src_height,
                            int src_rowstride) {
  Color bg_color = {0};
  Align halign = ALIGN_START;
  Align valign = ALIGN_START;
  Tuck tuck = TUCK_STRETCH;

  if (src_width == 0 || src_height == 0) {
    return;
  }

  if (canvas->placement) {
    halign = placement_get_halign(canvas->placement);
    valign = placement_get_valign(canvas->placement);
    tuck = placement_get_tuck(canvas->placement);
  }

  if (canvas->pixels) {
    free(canvas->pixels);
    canvas->pixels = NULL;
  }

  destroy_pixel_canvas(canvas);

  if (canvas->config.pixel_mode == PIXEL_MODE_KITTY ||
      canvas->config.pixel_mode == PIXEL_MODE_ITERM2) {
    unpack_color(canvas->config.bg_color_packed_rgb, &bg_color);
    bg_color.ch[3] = canvas->config.alpha_threshold < 1 ? 0x00 : UINT8_MAX;
  }

  if (canvas->config.pixel_mode == PIXEL_MODE_SYMBOLS) {
    /* Symbol mode */

    /* FIXME: The allocation can fail if the canvas is ridiculously large.
     * Since there's no way to report an error from here, we'll silently
     * skip the update instead.
     *
     * We really shouldn't need this much temporary memory in the first place;
     * it'd be possible to process the image in cell_height strips and hand
     * each strip off to the update_cells() pass independently. The pipelining
     * would improve throughput too. */

    canvas->pixels = renderer_try_allocate(
        ((size_t)canvas->width_pixels * (size_t)(canvas->height_pixels)),
        sizeof(Pixel));
    if (canvas->pixels) {
      prepare_pixel_data_for_symbols((SymbolPixelRequest){
          .palette = &canvas->fg_palette,
          .dither = &canvas->dither,
          .color_space = canvas->config.color_space,
          .preprocessing_enabled = canvas->config.preprocessing_enabled,
          .work_factor = (int)(canvas->work_factor_int),
          .src_pixel_type = src_pixel_type,
          .src_pixels = src_pixels,
          .src_width = src_width,
          .src_height = src_height,
          .src_rowstride = src_rowstride,
          .dest_pixels = canvas->pixels,
          .dest_width = canvas->width_pixels,
          .dest_height = canvas->height_pixels,
          .cell_width = canvas->config.cell_width,
          .cell_height = canvas->config.cell_height,
          .halign = halign,
          .valign = valign,
          .tuck = tuck,
      });

      if (canvas->config.alpha_threshold == 0) {
        canvas->have_alpha = false;
      }

      update_cells(canvas);
      canvas->needs_clear = false;

      free(canvas->pixels);
      canvas->pixels = NULL;
    } else {
    }
  } else if (canvas->config.pixel_mode == PIXEL_MODE_SIXELS) {
    /* Sixel mode */

    canvas->fg_palette.alpha_threshold = canvas->config.alpha_threshold;
    canvas->pixel_canvas =
        sixel_canvas_new((Dimensions){.width = canvas->width_pixels,
                                      .height = canvas->height_pixels},
                         canvas->config.color_space,
                         &canvas->fg_palette,
                         &canvas->dither);
    if (canvas->pixel_canvas) {
      sixel_canvas_draw_all_pixels(canvas->pixel_canvas,
                                   src_pixel_type,
                                   src_pixels,
                                   src_width,
                                   src_height,
                                   src_rowstride,
                                   halign,
                                   valign,
                                   tuck,
                                   canvas->config.work_factor);
    }
  } else if (canvas->config.pixel_mode == PIXEL_MODE_KITTY) {
    /* Kitty mode */

    canvas->fg_palette.alpha_threshold = canvas->config.alpha_threshold;
    canvas->pixel_canvas =
        kitty_canvas_new(canvas->width_pixels, canvas->height_pixels);

    if (canvas->pixel_canvas) {
      kitty_canvas_draw_all_pixels(canvas->pixel_canvas,
                                   src_pixel_type,
                                   src_pixels,
                                   src_width,
                                   src_height,
                                   src_rowstride,
                                   bg_color,
                                   halign,
                                   valign,
                                   tuck);
    }
  } else /* if (canvas->config.pixel_mode == PIXEL_MODE_ITERM2) */
  {
    /* iTerm2 mode */

    canvas->fg_palette.alpha_threshold = canvas->config.alpha_threshold;
    canvas->pixel_canvas =
        iterm2_canvas_new(canvas->width_pixels, canvas->height_pixels);

    if (canvas->pixel_canvas) {
      iterm2_canvas_draw_all_pixels(canvas->pixel_canvas,
                                    src_pixel_type,
                                    src_pixels,
                                    src_width,
                                    src_height,
                                    src_rowstride,
                                    bg_color,
                                    halign,
                                    valign,
                                    tuck);
    }
  }
}

/**
 * canvas_new:
 * @config: Configuration to use or %NULL for hardcoded defaults
 *
 * Creates a new canvas with the specified configuration. The
 * canvas makes a private copy of the configuration, so it will
 * not be affected by subsequent changes.
 *
 * Returns: The new canvas
 **/
Canvas *canvas_new(const CanvasConfig *config) {
  Canvas *canvas = NULL;
  float dither_intensity = 1.0F;

  if (config) {
    RENDERER_RETURN_VALUE_IF_INVALID(config->width > 0, NULL);
    RENDERER_RETURN_VALUE_IF_INVALID(config->height > 0, NULL);
  }

  init();

  canvas = allocate_array((size_t)(1), sizeof(Canvas), true);

  if (config) {
    canvas_config_copy_contents(&canvas->config, config);
  } else {
    canvas_config_init(&canvas->config);
  }

  canvas->refs = 1;

  if (canvas->config.pixel_mode == PIXEL_MODE_SYMBOLS) {
    /* ANSI art */
    canvas->width_pixels = canvas->config.width * SYMBOL_WIDTH_PIXELS;
    canvas->height_pixels = canvas->config.height * SYMBOL_HEIGHT_PIXELS;
  } else {
    canvas->width_pixels = canvas->config.width * canvas->config.cell_width;
    canvas->height_pixels = canvas->config.height * canvas->config.cell_height;
  }

  canvas->pixels = NULL;
  canvas->cells = allocate_array(
      ((size_t)canvas->config.width * (size_t)canvas->config.height),
      sizeof(CanvasCell),
      false);
  canvas->work_factor_int = canvas_config_symbol_work(&canvas->config);
  canvas->needs_clear = true;
  canvas->have_alpha = false;
  canvas->placement = NULL;

  canvas->consider_inverted = !(canvas->config.fg_only_enabled ||
                                canvas->config.canvas_mode == CANVAS_MODE_FGBG);

  canvas->extract_colors =
      !(canvas->config.canvas_mode == CANVAS_MODE_FGBG ||
        canvas->config.canvas_mode == CANVAS_MODE_FGBG_BGFG);

  if (canvas->config.canvas_mode == CANVAS_MODE_FGBG) {
    canvas->config.fg_only_enabled = true;
  }

  canvas->use_quantized_error =
      (canvas->config.canvas_mode == CANVAS_MODE_INDEXED_16_8 &&
       !canvas->config.fg_only_enabled);

  symbol_map_prepare(&canvas->config.symbol_map);
  symbol_map_prepare(&canvas->config.fill_symbol_map);

  canvas->blank_char = find_best_blank_char(canvas);
  canvas->solid_char = find_best_solid_char(canvas);

  /* In truecolor mode we don't support any fancy color spaces for now, since
   * we'd have to convert back to RGB space when emitting control codes, and
   * the code for that has yet to be written. In palette modes we just use
   * the palette mappings.
   *
   * There is also no reason to dither in truecolor mode, _unless_ we're
   * producing sixels, which quantize to a dynamic palette. */
  if (canvas->config.pixel_mode == PIXEL_MODE_KITTY ||
      canvas->config.pixel_mode == PIXEL_MODE_ITERM2 ||
      (canvas->config.canvas_mode == CANVAS_MODE_TRUECOLOR &&
       canvas->config.pixel_mode == PIXEL_MODE_SYMBOLS)) {
    canvas->config.color_space = COLOR_SPACE_RGB;
    canvas->config.dither_mode = DITHER_MODE_NONE;
  }

  if (canvas->config.dither_mode == DITHER_MODE_ORDERED) {
    switch (canvas->config.canvas_mode) {
      case CANVAS_MODE_TRUECOLOR:
      case CANVAS_MODE_INDEXED_256:
      case CANVAS_MODE_INDEXED_240:
        dither_intensity = DITHER_BASE_INTENSITY_256C;
        break;
      case CANVAS_MODE_INDEXED_16:
      case CANVAS_MODE_INDEXED_16_8:
        dither_intensity = DITHER_BASE_INTENSITY_16C;
        break;
      case CANVAS_MODE_INDEXED_8:
        dither_intensity = DITHER_BASE_INTENSITY_8C;
        break;
      case CANVAS_MODE_FGBG:
      case CANVAS_MODE_FGBG_BGFG:
        dither_intensity = DITHER_BASE_INTENSITY_FGBG;
        break;
      case CANVAS_MODE_MAX:
      default:
        abort();
    }
  }

  dither_init(
      &canvas->dither,
      (DitherOptions){.mode = canvas->config.dither_mode,
                      .intensity =
                          dither_intensity * canvas->config.dither_intensity,
                      .grain_width = canvas->config.dither_grain_width,
                      .grain_height = canvas->config.dither_grain_height});

  update_display_colors(canvas);
  setup_palette(canvas);

  return canvas;
}

/**
 * canvas_new_similar:
 * @orig: Canvas to copy configuration from
 *
 * Creates a new canvas configured similarly to @orig.
 *
 * Returns: The new canvas
 **/
Canvas *canvas_new_similar(Canvas *orig) {
  Canvas *canvas = NULL;

  RENDERER_RETURN_VALUE_IF_INVALID(orig != NULL, NULL);

  canvas = allocate_array((size_t)(1), sizeof(Canvas), false);
  renderer_ref_copy(canvas, orig, sizeof(*canvas));
  canvas->refs = 1;

  canvas_config_copy_contents(&canvas->config, &orig->config);

  canvas->pixels = NULL;
  canvas->pixel_canvas = NULL;
  canvas->cells = allocate_array(
      ((size_t)canvas->config.width * (size_t)canvas->config.height),
      sizeof(CanvasCell),
      false);
  canvas->needs_clear = true;

  dither_copy(&orig->dither, &canvas->dither);

  canvas->placement = NULL;

  return canvas;
}

/**
 * canvas_unref:
 * @canvas: Canvas to remove a reference from
 *
 * Removes a reference from @canvas. When remaining references drops to
 * zero, the canvas is freed and can no longer be used.
 **/
void canvas_unref(Canvas *canvas) {
  RENDERER_RETURN_IF_INVALID(canvas != NULL);

  if (renderer_ref_drop(&canvas->refs)) {
    if (canvas->placement) {
      placement_unref(canvas->placement);
    }
    canvas_config_deinit(&canvas->config);
    destroy_pixel_canvas(canvas);
    dither_deinit(&canvas->dither);
    palette_deinit(&canvas->fg_palette);
    palette_deinit(&canvas->bg_palette);
    free(canvas->pixels);
    free(canvas->cells);
    free(canvas);
  }
}

/**
 * canvas_peek_config:
 * @canvas: Canvas whose configuration to inspect
 *
 * Returns a pointer to the configuration belonging to @canvas.
 * This can be inspected using the #CanvasConfig getter
 * functions, but not changed.
 *
 * Returns: A pointer to the canvas' immutable configuration
 **/
const CanvasConfig *canvas_peek_config(Canvas *canvas) {
  RENDERER_RETURN_VALUE_IF_INVALID(canvas != NULL, NULL);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&canvas->refs), NULL);

  return &canvas->config;
}

/**
 * canvas_draw_all_pixels:
 * @canvas: Canvas whose pixel data to replace
 * @src_pixel_type: Pixel format of @src_pixels
 * @src_pixels: Pointer to the start of source pixel memory
 * @src_width: Width in pixels of source pixel data
 * @src_height: Height in pixels of source pixel data
 * @src_rowstride: Number of bytes between the start of each pixel row
 *
 * Replaces pixel data of @canvas with a copy of that found at @src_pixels,
 * which must be in one of the formats supported by #PixelType.
 *
 * Since: 1.2
 **/
void canvas_draw_all_pixels(Canvas *canvas,
                            PixelType src_pixel_type,
                            const uint8_t *src_pixels,
                            int src_width,
                            int src_height,
                            int src_rowstride) {
  RENDERER_RETURN_IF_INVALID(canvas != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&canvas->refs));
  RENDERER_RETURN_IF_INVALID(src_pixel_type < PIXEL_MAX);
  RENDERER_RETURN_IF_INVALID(src_pixels != NULL);
  RENDERER_RETURN_IF_INVALID(src_width >= 0);
  RENDERER_RETURN_IF_INVALID(src_height >= 0);

  draw_all_pixels(
      canvas, src_pixel_type, src_pixels, src_width, src_height, src_rowstride);
}

/**
 * canvas_print:
 * @canvas: The canvas to generate a printable representation of
 * @term_info: Terminal to format for, or %NULL for fallback
 *
 * Builds a UTF-8 string of terminal control sequences and symbols
 * representing the canvas' current contents. This can be printed
 * to a terminal. The exact choice of escape sequences and symbols,
 * dimensions, etc. is determined by the configuration assigned to
 * @canvas on its creation.
 *
 * All output lines except for the last one will end in a newline.
 *
 * Returns: A UTF-8 string of terminal control sequences and symbols
 *
 * Since: 1.6
 **/
StringBuffer *canvas_print(Canvas *canvas, TermInfo *term_info) {
  StringBuffer *str = NULL;

  RENDERER_RETURN_VALUE_IF_INVALID(canvas != NULL, NULL);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&canvas->refs), NULL);

  if (term_info) {
    term_info_ref(term_info);
  } else {
    term_info = term_db_get_fallback_info();
  }

  if (canvas->config.pixel_mode == PIXEL_MODE_SYMBOLS) {
    maybe_clear(canvas);
    str = canvas_print_symbols(canvas, term_info);
  } else if (canvas->config.pixel_mode == PIXEL_MODE_SIXELS &&
             term_info_get_seq(term_info, TERM_SEQ_BEGIN_SIXELS) &&
             canvas->pixel_canvas) {
    /* Sixel mode */

    str = string_new("");
    sixel_canvas_build_ansi(
        canvas->pixel_canvas, term_info, str, canvas->config.passthrough);
  } else if (canvas->config.pixel_mode == PIXEL_MODE_KITTY &&
             term_info_get_seq(term_info,
                               TERM_SEQ_BEGIN_KITTY_IMMEDIATE_IMAGE_V1) &&
             canvas->pixel_canvas) {
    /* Kitty mode */

    str = string_new("");
    kitty_canvas_build_ansi(canvas->pixel_canvas,
                            term_info,
                            str,
                            canvas->config.width,
                            canvas->config.height,
                            canvas->placement ? canvas->placement->id : -1,
                            canvas->config.passthrough);
  } else if (canvas->config.pixel_mode == PIXEL_MODE_ITERM2 &&
             canvas->pixel_canvas) {
    /* iTerm2 mode */

    str = string_new("");
    iterm2_canvas_build_ansi(canvas->pixel_canvas,
                             term_info,
                             str,
                             canvas->config.width,
                             canvas->config.height);
  } else {
    str = string_new("");
  }

  term_info_unref(term_info);
  return str;
}

/**
 * canvas_print_rows:
 * @canvas: The canvas to generate a printable representation of
 * @term_info: Terminal to format for, or %NULL for fallback
 * @array_out: Pointer to storage for resulting array pointer
 * @array_len_out: Pointer to storage for array's element count, or %NULL
 *
 * Builds an array of UTF-8 strings made up of terminal control sequences
 * and symbols representing the canvas' current contents. These can be
 * printed to a terminal. The exact choice of escape sequences and symbols,
 * dimensions, etc. is determined by the configuration assigned to
 * @canvas on its creation.
 *
 * The array will be %NULL-terminated. The element count does not include
 * the terminator.
 *
 * When the canvas' pixel mode is %PIXEL_MODE_SYMBOLS, each element
 * will hold the contents of exactly one symbol row. There will be no row
 * separators, newlines or control sequences to reposition the cursor between
 * rows. Row positioning is left to the caller.
 *
 * In other pixel modes, there may be one or more strings, but the splitting
 * criteria should not be relied on. They must be printed in sequence, exactly
 * as they appear.
 *
 * Since: 1.14
 **/
void canvas_print_rows(Canvas *canvas,
                       TermInfo *term_info,
                       StringBuffer ***array_out,
                       int *array_len_out) {
  RENDERER_RETURN_IF_INVALID(canvas != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&canvas->refs));
  RENDERER_RETURN_IF_INVALID(array_out != NULL);

  if (term_info) {
    term_info_ref(term_info);
  } else {
    term_info = term_db_get_fallback_info();
  }

  if (canvas->config.pixel_mode == PIXEL_MODE_SYMBOLS) {
    maybe_clear(canvas);
    canvas_print_symbol_rows(canvas, term_info, array_out, array_len_out);
  } else {
    StringBuffer *string = canvas_print(canvas, term_info);

    *array_out =
        (StringBuffer **)allocate_array(2U, sizeof(StringBuffer *), false);
    (*array_out)[0] = string;
    (*array_out)[1] = NULL;
    if (array_len_out) {
      *array_len_out = 1;
    }
  }

  term_info_unref(term_info);
}

/**
 * canvas_set_char_at:
 * @canvas: The canvas to manipulate
 * @position: Column and row of the character cell to manipulate
 * @code_point: The character value to store
 *
 * Sets the character at cell (x, y). The coordinates are zero-indexed. For
 * double-width characters, the leftmost cell must contain the character
 * and the cell to the right of it will automatically be set to 0.
 *
 * If the character is a nonprintable or zero-width, no change will be
 * made.
 *
 * Returns: The number of cells output (0, 1 or 2)
 *
 * Since: 1.8
 **/
int canvas_set_char_at(Canvas *canvas,
                       CellPosition position,
                       uint32_t code_point) {
  int column = position.column;
  int row = position.row;
  CanvasCell *cell = NULL;
  int cwidth = 1;

  RENDERER_RETURN_VALUE_IF_INVALID(canvas != NULL, 0);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&canvas->refs), 0);
  RENDERER_RETURN_VALUE_IF_INVALID(column >= 0 && column < canvas->config.width,
                                   0);
  RENDERER_RETURN_VALUE_IF_INVALID(row >= 0 && row < canvas->config.height, 0);

  unsigned int unicode_flags = unicode_character_flags(code_point);
  if (!(unicode_flags & UNICODE_PRINT) ||
      (unicode_flags & UNICODE_ZERO_WIDTH)) {
    return 0;
  }

  if (unicode_flags & UNICODE_WIDE) {
    cwidth = 2;
  }

  if (column + cwidth > canvas->config.width) {
    return 0;
  }

  cell = &canvas->cells[((size_t)row * (size_t)canvas->config.width) +
                        (size_t)(column)];
  cell[0].c = code_point;

  if (cwidth == 2) {
    cell[1].c = 0;
    cell[1].fg_color = cell[0].fg_color;
    cell[1].bg_color = cell[0].bg_color;
  }

  /* If we're overwriting the rightmost half of a wide character,
   * clear its leftmost half */

  if (column > 0) {
    if (cell[-1].c != 0 &&
        (unicode_character_flags(cell[-1].c) & UNICODE_WIDE)) {
      cell[-1].c = canvas->blank_char;
    }
  }

  return cwidth;
}

/**
 * canvas_get_colors_at:
 * @canvas: The canvas to inspect
 * @x: Column of character cell to inspect
 * @y: Row of character cell to inspect
 * @fg_out: Storage for foreground color
 * @bg_out: Storage for background color
 *
 * Gets the colors at cell (x, y). The coordinates are zero-indexed. For
 * double-width characters, both cells will contain the same colors.
 *
 * The colors will be -1 for transparency, packed 8bpc RGB otherwise,
 * i.e. 0x00RRGGBB hex.
 *
 * If the canvas is in an indexed mode, palette lookups will be made
 * for you.
 *
 * Since: 1.8
 **/
void canvas_get_colors_at(
    Canvas *canvas, int column, int row, int *fg_out, int *bg_out) {
  const CanvasCell *cell = NULL;
  int foreground = -1;
  int background = -1;

  RENDERER_RETURN_IF_INVALID(canvas != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&canvas->refs));
  RENDERER_RETURN_IF_INVALID(column >= 0 && column < canvas->config.width);
  RENDERER_RETURN_IF_INVALID(row >= 0 && row < canvas->config.height);

  cell = &canvas->cells[((size_t)row * (size_t)canvas->config.width) +
                        (size_t)(column)];

  switch (canvas->config.canvas_mode) {
    case CANVAS_MODE_TRUECOLOR:
      foreground = packed_rgba_to_rgb(canvas, cell->fg_color);
      background = packed_rgba_to_rgb(canvas, cell->bg_color);
      break;
    case CANVAS_MODE_INDEXED_256:
    case CANVAS_MODE_INDEXED_240:
    case CANVAS_MODE_INDEXED_16:
    case CANVAS_MODE_INDEXED_16_8:
    case CANVAS_MODE_INDEXED_8:
    case CANVAS_MODE_FGBG_BGFG:
    case CANVAS_MODE_FGBG:
      if (cell->fg_color == PALETTE_INDEX_BG ||
          cell->fg_color == PALETTE_INDEX_TRANSPARENT) {
        foreground = -1;
      } else {
        foreground = color_to_rgb(
            canvas,
            *get_palette_color_with_color_space(
                &canvas->fg_palette, (int)(cell->fg_color), COLOR_SPACE_RGB));
      }
      if (cell->bg_color == PALETTE_INDEX_BG ||
          cell->bg_color == PALETTE_INDEX_TRANSPARENT) {
        background = -1;
      } else {
        background = color_to_rgb(
            canvas,
            *get_palette_color_with_color_space(
                &canvas->bg_palette, (int)(cell->bg_color), COLOR_SPACE_RGB));
      }
      break;
    case CANVAS_MODE_MAX:
    default:
      abort();
      break;
  }

  *fg_out = foreground;
  *bg_out = background;
}

/**
 * canvas_set_colors_at:
 * @canvas: The canvas to manipulate
 * @position: Column and row of the character cell to manipulate
 * @colors: Foreground and background colors
 *
 * Sets the colors at cell (x, y). The coordinates are zero-indexed. For
 * double-width characters, both cells will be set to the same color.
 *
 * The colors must be -1 for transparency, packed 8bpc RGB otherwise,
 * i.e. 0x00RRGGBB hex.
 *
 * If the canvas is in an indexed mode, palette lookups will be made
 * for you.
 *
 * Since: 1.8
 **/
void canvas_set_colors_at(Canvas *canvas,
                          CellPosition position,
                          CellColors colors) {
  int column = position.column;
  int row = position.row;
  int foreground = colors.foreground;
  int background = colors.background;
  CanvasCell *cell = NULL;

  RENDERER_RETURN_IF_INVALID(canvas != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&canvas->refs));
  RENDERER_RETURN_IF_INVALID(column >= 0 && column < canvas->config.width);
  RENDERER_RETURN_IF_INVALID(row >= 0 && row < canvas->config.height);

  cell = &canvas->cells[((size_t)row * (size_t)canvas->config.width) +
                        (size_t)(column)];

  switch (canvas->config.canvas_mode) {
    case CANVAS_MODE_TRUECOLOR:
      cell->fg_color = packed_rgb_to_rgba(foreground);
      cell->bg_color = packed_rgb_to_rgba(background);
      break;
    case CANVAS_MODE_INDEXED_256:
    case CANVAS_MODE_INDEXED_240:
    case CANVAS_MODE_INDEXED_16:
    case CANVAS_MODE_INDEXED_16_8:
    case CANVAS_MODE_INDEXED_8:
      cell->fg_color = (uint32_t)packed_rgb_to_index(
          canvas, &canvas->fg_palette, foreground);
      cell->bg_color = (uint32_t)packed_rgb_to_index(
          canvas, &canvas->bg_palette, background);
      break;
    case CANVAS_MODE_FGBG_BGFG:
      cell->fg_color =
          foreground >= 0 ? PALETTE_INDEX_FG : PALETTE_INDEX_TRANSPARENT;
      cell->bg_color =
          background >= 0 ? PALETTE_INDEX_FG : PALETTE_INDEX_TRANSPARENT;
      break;
    case CANVAS_MODE_FGBG:
      cell->fg_color =
          (uint32_t)(foreground >= 0 ? foreground : PALETTE_INDEX_TRANSPARENT);
      break;
    case CANVAS_MODE_MAX:
    default:
      abort();
      break;
  }

  /* If setting the color of half a wide char, set it for the other half too */

  if (column > 0 && cell->c == 0) {
    cell[-1].fg_color = cell->fg_color;
    cell[-1].bg_color = cell->bg_color;
  }

  if (column < canvas->config.width - 1 && cell[1].c == 0) {
    cell[1].fg_color = cell->fg_color;
    cell[1].bg_color = cell->bg_color;
  }
}
