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

#ifndef SRC_RENDERER_PRIVATE_H
#define SRC_RENDERER_PRIVATE_H

#include <stdbool.h>
#include <stdint.h>
#include "canvas-config.h"
#include "common.h"
#include "frame.h"
#include "image.h"
#include "placement.h" /* IWYU pragma: keep */
#include "support.h"
#include "symbol-map.h"

/* Character symbols and symbol classes */

enum {
  N_SYMBOLS_MAX = 2048, /* For static temp arrays */
  SYMBOL_N_PIXELS = SYMBOL_WIDTH_PIXELS * SYMBOL_HEIGHT_PIXELS,
  WIDE_SYMBOL_N_PIXELS = 2 * SYMBOL_N_PIXELS,
};

typedef struct {
  SymbolTags sc;
  uint32_t c;
  char *coverage;
  uint32_t *mask_u32;
  int fg_weight, bg_weight;
  uint64_t bitmap;
  int popcount;
} Symbol;

/* Double-width symbol */
typedef struct {
  Symbol sym[2];
} Symbol2;

struct SymbolMap {
  int refs;

  unsigned int need_rebuild : 1;
  unsigned int use_builtin_glyphs : 1;

  HashMap *glyphs;
  HashMap *glyphs2; /* Wide glyphs with left/right bitmaps */
  DynamicArray *selectors;

  /* Remaining fields are populated by symbol_map_prepare () */

  /* Narrow symbols */
  Symbol *symbols;
  int n_symbols;
  uint64_t *packed_bitmaps;
  int population_starts[SYMBOL_N_PIXELS + 2];

  /* Wide symbols */
  Symbol2 *symbols2;
  int n_symbols2;
  uint64_t *packed_bitmaps2;
};

/* Symbol selection candidate */

typedef struct {
  int symbol_index;
  uint8_t hamming_distance;
  uint8_t is_inverted;
} Candidate;

/* Canvas config */

struct CanvasConfig {
  int refs;

  int width, height;
  int cell_width, cell_height;
  CanvasMode canvas_mode;
  ColorSpace color_space;
  DitherMode dither_mode;
  ColorExtractor color_extractor;
  PixelMode pixel_mode;
  int dither_grain_width, dither_grain_height;
  float dither_intensity;
  uint32_t fg_color_packed_rgb;
  uint32_t bg_color_packed_rgb;
  int alpha_threshold; /* 0-255. 255 = no alpha in output */
  float work_factor;
  SymbolMap symbol_map;
  SymbolMap fill_symbol_map;
  unsigned int preprocessing_enabled : 1;
  unsigned int fg_only_enabled : 1;
  Optimizations optimizations;
  Passthrough passthrough;
};

/* Frame */

struct Frame {
  int refs;
  PixelType pixel_type;
  int width, height, rowstride;

  void *data;

  unsigned int data_is_owned : 1;
};

/* Image */

struct Image {
  int refs;
  Frame *frame;
};

/* Placement */

struct Placement {
  int refs;

  Image *image;
  int id;
  Align halign, valign;
  Tuck tuck;
};

/* Canvas */

typedef struct CanvasCell CanvasCell;

/* Library functions */

typedef struct {
  const Symbol *narrow;
  const Symbol2 *wide;
} BuiltinSymbols;

BuiltinSymbols builtin_symbols(void);

void init_symbols(void);
SymbolTags get_tags_for_char(uint32_t code_point);

void init(void);

void symbol_map_init(SymbolMap *symbol_map);
void symbol_map_deinit(SymbolMap *symbol_map);
void symbol_map_copy_contents(SymbolMap *dest, const SymbolMap *src);
void symbol_map_prepare(SymbolMap *symbol_map);
bool symbol_map_has_symbol(const SymbolMap *symbol_map, uint32_t symbol);
void symbol_map_find_candidates(const SymbolMap *symbol_map,
                                uint64_t bitmap,
                                bool do_inverse,
                                Candidate *candidates_out,
                                int *n_candidates_inout);
void symbol_map_find_fill_candidates(const SymbolMap *symbol_map,
                                     int popcount,
                                     bool do_inverse,
                                     Candidate *candidates_out,
                                     int *n_candidates_inout);
void symbol_map_find_wide_candidates(const SymbolMap *symbol_map,
                                     const uint64_t *bitmaps,
                                     bool do_inverse,
                                     Candidate *candidates_out,
                                     int *n_candidates_inout);
void canvas_config_init(CanvasConfig *canvas_config);
void canvas_config_deinit(CanvasConfig *canvas_config);
void canvas_config_copy_contents(CanvasConfig *dest, const CanvasConfig *src);
enum { EXHAUSTIVE_SEARCH_MIN_WORK = 8 };
unsigned int canvas_config_symbol_work(const CanvasConfig *config);

typedef struct {
  int size;
  float magnitude;
} BayerMatrixSpec;

int *gen_bayer_matrix(BayerMatrixSpec spec);

/* Math stuff */

int portable_pop_count(uint64_t value) ATTR_CONST;

static inline int population_count_u64(uint64_t value) {

  return portable_pop_count(value);
}

static inline void
population_count_vu64(const uint64_t *values, int *candidate_weights, int n) {

  while (n--) {
    {
      *(candidate_weights++) = portable_pop_count(*(values++));
    }
  }
}

void hamming_distance_2_vu64(const uint64_t *first,
                             const uint64_t *bitmap,
                             int *candidate_weights,
                             int n);

#endif /* SRC_RENDERER_PRIVATE_H */
