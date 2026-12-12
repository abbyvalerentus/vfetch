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

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h> /* memset */
#include "internal/private.h"
#include "support.h"
#include "symbol-map.h"

#define SYMBOL_OUTLINE_8X8(x) x
#define SYMBOL_OUTLINE_16X8(x) x

enum {
  UNICODE_BRAILLE_FIRST = 0x2800,
  UNICODE_BRAILLE_END = 0x2900,
  UNICODE_BRAILLE_LAST = UNICODE_BRAILLE_END - 1,
  UNICODE_SEXTANT_FIRST = 0x1fb00,
  UNICODE_SEXTANT_LAST = 0x1fb3b,
  UNICODE_OCTANT_FIRST = 0x1cd00,
  UNICODE_OCTANT_AREA_LAST = 0x1d000,
  UNICODE_NO_BREAK_SPACE = 0x00a0,
  UNICODE_BLOCK_ELEMENTS_FIRST = 0x2580,
  UNICODE_LEGACY_SUPPLEMENT_OCTANTS = 0x1cea0,
  UNICODE_LEGACY_EDGE_BLOCKS = 0x1fb80,
  UNICODE_LEGACY_MOSAIC_BLOCKS = 0x1fbe6,
  UNICODE_PRIVATE_USE_BMP_FIRST = 0xe000,
  UNICODE_PRIVATE_USE_BMP_LAST = 0xf8ff,
  UNICODE_PRIVATE_USE_PLANE_15_FIRST = 0xf0000,
  UNICODE_PRIVATE_USE_PLANE_15_LAST = 0xfffff,
  UNICODE_PRIVATE_USE_PLANE_16_FIRST = 0x100000,
  UNICODE_PRIVATE_USE_PLANE_16_LAST = 0x10ffff,
  UNICODE_ASCII_LAST = 0x7f,
  UNICODE_TECHNICAL_FIRST = 0x2300,
  UNICODE_TECHNICAL_LAST = 0x23ff,
  UNICODE_GEOMETRIC_SHAPES_FIRST = 0x25a0,
  UNICODE_GEOMETRIC_SHAPES_LAST = 0x25ff,
  MOSAIC_HALF_WIDTH = SYMBOL_WIDTH_PIXELS / 2,
  BRAILLE_DOT_ROW_STRIDE = SYMBOL_WIDTH_PIXELS * 2,
  SEXTANT_LEFT_HALF_PATTERN = 0x15,
  SEXTANT_RIGHT_HALF_PATTERN = 0x2a,
  OCTANT_MAP_OFFSET_BITS = 5,
  OCTANT_MAP_OFFSET_MASK = (1 << OCTANT_MAP_OFFSET_BITS) - 1,
  OCTANT_MAP_BLOCK_MASK = 0x3,
};

typedef struct {
  uint32_t first, last;
} UnicharRange;

typedef struct {
  SymbolTags sc;
  uint32_t c;

  const char *outline;
} SymbolDef;

typedef struct {
  Symbol *narrow;
  Symbol2 *wide;
} OwnedBuiltinSymbols;

static OwnedBuiltinSymbols *builtin_symbol_storage(void) {
  static OwnedBuiltinSymbols symbols;
  return &symbols;
}

BuiltinSymbols builtin_symbols(void) {
  const OwnedBuiltinSymbols *symbols = builtin_symbol_storage();
  return (BuiltinSymbols){.narrow = symbols->narrow, .wide = symbols->wide};
}

/* Ranges we treat as ambiguous-width in addition to the ones defined by
 * GLib. For instance: VTE, although spacing correctly, has many glyphs
 * extending well outside their cells resulting in ugly overlapping. */
static const UnicharRange AMBIGUOUS_RANGES[] = {
    {0x00ad, 0x00ad}, /* Soft hyphen */
    {0x2196, 0x21ff}, /* Arrows (most) */

    {0x222c, 0x2237}, /* Mathematical ops (some) */
    {0x2245, 0x2269}, /* Mathematical ops (some) */
    {0x226d, 0x2279}, /* Mathematical ops (some) */
    {0x2295, 0x22af}, /* Mathematical ops (some) */
    {0x22bf, 0x22bf}, /* Mathematical ops (some) */
    {0x22c8, 0x22ff}, /* Mathematical ops (some) */

    {0x2300, 0x23ff},   /* Technical */
    {0x2460, 0x24ff},   /* Enclosed alphanumerics */
    {0x25a0, 0x25ff},   /* Geometric */
    {0x2700, 0x27bf},   /* Dingbats */
    {0x27c0, 0x27e5},   /* Miscellaneous mathematical symbols A (most) */
    {0x27f0, 0x27ff},   /* Supplemental arrows A */
    {0x2900, 0x297f},   /* Supplemental arrows B */
    {0x2980, 0x29ff},   /* Miscellaneous mathematical symbols B */
    {0x2b00, 0x2bff},   /* Miscellaneous symbols and arrows */
    {0x1f100, 0x1f1ff}, /* Enclosed alphanumeric supplement */
};

/* Emojis of various kinds; usually multicolored. We have no control over
 * the foreground colors of these, and they may render poorly for other
 * reasons (e.g. too wide). */
static const UnicharRange EMOJI_RANGES[] = {
    {0x2600, 0x26ff},   /* Miscellaneous symbols */
    {0x1f000, 0x1fb3b}, /* Emojis first part */
    {0x1fbcb, 0x1ffff}, /* Emojis second part, the gap is legacy computing */

    /* This symbol usually prints fine, but we don't want it randomly
     * popping up in our output anyway. So we add it to the "ugly" category,
     * which is excluded from "all". */
    {0x534d, 0x534d},
};

static const UnicharRange META_RANGES[] = {
    /* Arabic tatweel -- RTL but it's a modifier and not formally part
     * of a script, so can't simply be excluded on that basis in
     * SymbolMap::char_is_selected() */
    {0x0640, 0x0640},

    /* Ideographic description characters. These convert poorly to our
     * internal format. */
    {0x2ff0, 0x2fff},
};

static const SymbolDef SYMBOL_DEFS[] = {
#include "symbols-ascii.inc"
#include "symbols-block.inc"
#include "symbols-kana.inc"
#include "symbols-latin.inc"
#include "symbols-misc-narrow.inc"
    {0, 0, NULL}};

#undef SYMBOL_OUTLINE_8X8  /* SYMBOL_OUTLINE_8X8 */
#undef SYMBOL_OUTLINE_16X8 /* SYMBOL_OUTLINE_16X8 */

static bool unichar_is_in_ranges(uint32_t codepoint,
                                 const UnicharRange *ranges,
                                 size_t length) {
  for (size_t index = 0U; index < length; ++index) {
    if (codepoint >= ranges[index].first && codepoint <= ranges[index].last) {
      return true;
    }
  }

  return false;
}

static void calc_weights(Symbol *sym) {
  int element_index = 0;

  sym->fg_weight = 0;
  sym->bg_weight = 0;

  for (element_index = 0; element_index < SYMBOL_N_PIXELS; element_index++) {
    unsigned char coverage = (unsigned char)(sym->coverage[element_index]);

    sym->fg_weight += coverage;
    sym->bg_weight += 1 - coverage;
  }
}

static void
outline_to_coverage(const char *outline, char *coverage_out, int rowstride) {
  char xlate[UINT8_MAX + 1];
  int column = 0;
  int row = 0;

  xlate[' '] = 0;
  xlate['X'] = 1;

  for (row = 0; row < SYMBOL_HEIGHT_PIXELS; row++) {
    for (column = 0; column < SYMBOL_WIDTH_PIXELS; column++) {
      unsigned char coverage =
          (unsigned char)outline[(row * rowstride) + column];
      coverage_out[(row * SYMBOL_WIDTH_PIXELS) + column] = xlate[coverage];
    }
  }
}

static uint64_t coverage_to_bitmap(const char *cov, int rowstride) {
  uint64_t bitmap = 0;
  int column = 0;
  int row = 0;

  for (row = 0; row < SYMBOL_HEIGHT_PIXELS; row++) {
    for (column = 0; column < SYMBOL_WIDTH_PIXELS; column++) {
      bitmap <<= 1;
      if (cov[(row * rowstride) + column]) {
        bitmap |= 1;
      }
    }
  }

  return bitmap;
}

static const unsigned int BRAILLE_DOTS[][2] = {
    {0U, 3U},
    {1U, 4U},
    {2U, 5U},
    {6U, 7U},
};

static void gen_braille_sym(char *coverage, uint8_t pattern) {
  const size_t dot_rows = sizeof(BRAILLE_DOTS) / sizeof(BRAILLE_DOTS[0]);

  memset(coverage, 0, SYMBOL_N_PIXELS);

  for (size_t row = 0; row < dot_rows; ++row) {
    char *row_coverage = coverage + (row * BRAILLE_DOT_ROW_STRIDE);
    const char left =
        (char)(((unsigned int)pattern >> BRAILLE_DOTS[row][0]) & 1U);
    const char right =
        (char)(((unsigned int)pattern >> BRAILLE_DOTS[row][1]) & 1U);

    row_coverage[1] = left;
    row_coverage[2] = left;
    row_coverage[MOSAIC_HALF_WIDTH + 1] = right;
    row_coverage[MOSAIC_HALF_WIDTH + 2] = right;
  }
}

static int generate_braille_syms(Symbol *syms, int first_ofs) {
  uint32_t code_point = 0;
  int element_index = first_ofs;

  /* Braille 2x4 range */

  code_point = UNICODE_BRAILLE_FIRST;

  for (element_index = first_ofs; code_point < UNICODE_BRAILLE_END;
       code_point++, element_index++) {
    Symbol *sym = &syms[element_index];

    sym->sc = SYMBOL_TAG_BRAILLE;
    sym->c = code_point;
    sym->coverage = allocate_array((size_t)(SYMBOL_N_PIXELS), 1U, false);

    gen_braille_sym(sym->coverage,
                    (uint8_t)(code_point - UNICODE_BRAILLE_FIRST));
    calc_weights(&syms[element_index]);
    syms[element_index].bitmap =
        coverage_to_bitmap(syms[element_index].coverage, SYMBOL_WIDTH_PIXELS);
    syms[element_index].popcount =
        population_count_u64(syms[element_index].bitmap);
  }
  return element_index;
}

static void gen_sextant_sym(char *cov, uint8_t val) {
  int column = 0;
  int row = 0;

  memset(cov, 0, SYMBOL_N_PIXELS);

  for (row = 0; row < 3; row++) {
    for (column = 0; column < 2; column++) {
      int bit = (row * 2) + column;

      if (val & (1 << bit)) {
        int sub_column = 0;
        int sub_row = 0;

        for (sub_row = 0; sub_row < 3; sub_row++) {
          for (sub_column = 0; sub_column < MOSAIC_HALF_WIDTH; sub_column++) {
            int pixel_row = (row * 3) + sub_row;
            if (pixel_row > 3) {
              pixel_row--;
            }

            cov[(pixel_row * SYMBOL_WIDTH_PIXELS) +
                (column * MOSAIC_HALF_WIDTH) + sub_column] = 1;
          }
        }
      }
    }
  }
}

static int generate_sextant_syms(Symbol *syms, int first_ofs) {
  uint32_t code_point = 0;
  int element_index = 0;

  /* Teletext sextant/2x3 mosaic range */

  code_point = UNICODE_SEXTANT_FIRST;

  for (element_index = first_ofs; code_point < UNICODE_SEXTANT_LAST;
       code_point++, element_index++) {
    Symbol *sym = &syms[element_index];
    int bitmap = 0;

    sym->sc = SYMBOL_TAG_LEGACY | SYMBOL_TAG_SEXTANT;
    sym->c = code_point;
    sym->coverage = allocate_array((size_t)(SYMBOL_N_PIXELS), 1U, false);

    bitmap = (int)(code_point - UNICODE_SEXTANT_FIRST + 1);
    if (bitmap >= SEXTANT_LEFT_HALF_PATTERN) {
      bitmap++;
    }
    if (bitmap >= SEXTANT_RIGHT_HALF_PATTERN) {
      bitmap++;
    }

    gen_sextant_sym(sym->coverage, (uint8_t)(bitmap));
    calc_weights(&syms[element_index]);
    syms[element_index].bitmap =
        coverage_to_bitmap(syms[element_index].coverage, SYMBOL_WIDTH_PIXELS);
    syms[element_index].popcount =
        population_count_u64(syms[element_index].bitmap);
  }

  return element_index;
}

/* Based on code by Kang-Che Sung. The original is MIT licensed.
 * See https://gitlab.com/-/snippets/3710003 */

struct OctantEntry {
  uint8_t octant_bits;
  uint8_t data;
};

static const struct OctantEntry OCTANT_MAP[26] = {
    {0x00, 0x00 /* u+00a0 */},  {0x01, 0xa8 /* u+1cea8 */},
    {0x02, 0xab /* u+1ceab */}, {0x03, 0xc2 /* u+1fb82 */},
    {0x05, 0x98 /* u+2598 */},  {0x0a, 0x9d /* u+259d */},
    {0x0f, 0x80 /* u+2580 */},  {0x14, 0xe6 /* u+1fbe6 */},
    {0x28, 0xe7 /* u+1fbe7 */}, {0x3f, 0xc5 /* u+1fb85 */},
    {0x40, 0xa3 /* u+1cea3 */}, {0x50, 0x96 /* u+2596 */},
    {0x55, 0x8c /* u+258c */},  {0x5a, 0x9e /* u+259e */},
    {0x5f, 0x9b /* u+259b */},  {0x80, 0xa0 /* u+1cea0 */},
    {0xa0, 0x97 /* u+2597 */},  {0xa5, 0x9a /* u+259a */},
    {0xaa, 0x90 /* u+2590 */},  {0xaf, 0x9c /* u+259c */},
    {0xc0, 0x82 /* u+2582 */},  {0xf0, 0x84 /* u+2584 */},
    {0xf5, 0x99 /* u+2599 */},  {0xfa, 0x9f /* u+259f */},
    {0xfc, 0x86 /* u+2586 */},  {0xff, 0x88 /* u+2588 */}};

static int find_unicode_octant_map_data(uint8_t octant_bits) {
  unsigned int first = 0;
  unsigned int last = sizeof(OCTANT_MAP) / sizeof(OCTANT_MAP[0]);

  while (first < last) {
    unsigned int element_index = (first + last) / 2;

    if (octant_bits == OCTANT_MAP[element_index].octant_bits) {
      return OCTANT_MAP[element_index].data;
    }

    if (octant_bits > OCTANT_MAP[element_index].octant_bits) {
      first = element_index + 1;
    } else {
      last = element_index;
    }
  }

  return -(int)first;
}

static uint32_t octant_bits_to_unichar(uint8_t octant_bits) {
  int data = find_unicode_octant_map_data(octant_bits);

  if (data < 0) {
    return (((uint32_t)(octant_bits + data)) | UNICODE_OCTANT_FIRST);
  }

  if (data == 0x00) {
    return UNICODE_NO_BREAK_SPACE;
  }

  switch ((data >> OCTANT_MAP_OFFSET_BITS) & OCTANT_MAP_BLOCK_MASK) {
    case 0:
      /* "Block Elements" block */
      return ((uint32_t)data & OCTANT_MAP_OFFSET_MASK) |
             UNICODE_BLOCK_ELEMENTS_FIRST;
    case 1:
      /* Part of "Symbols for Legacy Computing Supplement" block */
      return ((uint32_t)data & OCTANT_MAP_OFFSET_MASK) |
             UNICODE_LEGACY_SUPPLEMENT_OCTANTS;
    case 2:
      /* Part of "Symbols for Legacy Computing" block */
      return ((uint32_t)data & OCTANT_MAP_OFFSET_MASK) |
             UNICODE_LEGACY_EDGE_BLOCKS;
    case 3:
    default:
      /* Part of "Symbols for Legacy Computing" block */
      return ((uint32_t)data & OCTANT_MAP_OFFSET_MASK) |
             UNICODE_LEGACY_MOSAIC_BLOCKS;
  }
}

static void octant_bits_to_coverage(uint8_t octant_bits, char *coverage_dest) {
  int row = 0;

  for (row = 0; row < SYMBOL_HEIGHT_PIXELS; row++) {
    int column = 0;

    for (column = 0; column < SYMBOL_WIDTH_PIXELS; column++) {
      unsigned int bit = (unsigned int)((row & ~1) + ((column >> 2) & 1));
      uint8_t cov = 0;

      cov = ((octant_bits >> bit) & 1);
      coverage_dest[(row * SYMBOL_WIDTH_PIXELS) + column] = (char)(cov);
    }
  }
}

static int generate_octant_syms(Symbol *syms, int first_ofs) {
  unsigned int oct = 0;
  int element_index = 0;

  for (element_index = first_ofs, oct = 0; oct <= UINT8_MAX; oct++) {
    Symbol *sym = &syms[element_index];
    uint32_t code_point = 0;

    code_point = octant_bits_to_unichar((uint8_t)(oct));

    /* Skip block symbols; we already have those */
    if (code_point < UNICODE_OCTANT_FIRST ||
        code_point > UNICODE_OCTANT_AREA_LAST) {
      continue;
    }

    sym->sc = SYMBOL_TAG_LEGACY | SYMBOL_TAG_OCTANT;
    sym->c = code_point;
    sym->coverage = allocate_array((size_t)(SYMBOL_N_PIXELS), 1U, false);

    octant_bits_to_coverage((uint8_t)(oct), sym->coverage);
    calc_weights(sym);
    sym->bitmap = coverage_to_bitmap(sym->coverage, SYMBOL_WIDTH_PIXELS);
    sym->popcount = population_count_u64(sym->bitmap);

    element_index++;
  }

  return element_index;
}

static bool is_private_use(uint32_t code_point) {
  return !!((code_point >= UNICODE_PRIVATE_USE_BMP_FIRST &&
             code_point <= UNICODE_PRIVATE_USE_BMP_LAST) ||
            (code_point >= UNICODE_PRIVATE_USE_PLANE_15_FIRST &&
             code_point <= UNICODE_PRIVATE_USE_PLANE_15_LAST) ||
            (code_point >= UNICODE_PRIVATE_USE_PLANE_16_FIRST &&
             code_point <= UNICODE_PRIVATE_USE_PLANE_16_LAST));
}

static SymbolTags get_default_tags_for_char(uint32_t code_point) {
  SymbolTags tags = SYMBOL_TAG_NONE;
  unsigned int unicode_flags = unicode_character_flags(code_point);

  if (unicode_flags & UNICODE_WIDE) {
    tags |= SYMBOL_TAG_WIDE;
  } else if ((unicode_flags & UNICODE_WIDE_CJK) &&
             !is_private_use(code_point)) {
    tags |= SYMBOL_TAG_AMBIGUOUS;
  }

  if ((unicode_flags & (UNICODE_MARK | UNICODE_ZERO_WIDTH)) ||
      unichar_is_in_ranges(code_point,
                           AMBIGUOUS_RANGES,
                           sizeof(AMBIGUOUS_RANGES) /
                               sizeof(AMBIGUOUS_RANGES[0]))) {
    tags |= SYMBOL_TAG_AMBIGUOUS;
  }

  if (unichar_is_in_ranges(code_point,
                           EMOJI_RANGES,
                           sizeof(EMOJI_RANGES) / sizeof(EMOJI_RANGES[0])) ||
      unichar_is_in_ranges(code_point,
                           META_RANGES,
                           sizeof(META_RANGES) / sizeof(META_RANGES[0]))) {
    tags |= SYMBOL_TAG_UGLY;
  }

  if (code_point <= UNICODE_ASCII_LAST) {
    tags |= SYMBOL_TAG_ASCII;
  } else if (code_point >= UNICODE_TECHNICAL_FIRST &&
             code_point <= UNICODE_TECHNICAL_LAST) {
    tags |= SYMBOL_TAG_TECHNICAL;
  } else if (code_point >= UNICODE_GEOMETRIC_SHAPES_FIRST &&
             code_point <= UNICODE_GEOMETRIC_SHAPES_LAST) {
    tags |= SYMBOL_TAG_GEOMETRIC;
  } else if (code_point >= UNICODE_BRAILLE_FIRST &&
             code_point <= UNICODE_BRAILLE_LAST) {
    tags |= SYMBOL_TAG_BRAILLE;
  } else if (code_point >= UNICODE_SEXTANT_FIRST &&
             code_point <= UNICODE_SEXTANT_LAST) {
    tags |= SYMBOL_TAG_SEXTANT;
  }

  if (unicode_flags & UNICODE_ALPHA) {
    tags |= SYMBOL_TAG_ALPHA;
  }
  if (unicode_flags & UNICODE_DIGIT) {
    tags |= SYMBOL_TAG_DIGIT;
  }

  if (!(tags & SYMBOL_TAG_WIDE)) {
    tags |= SYMBOL_TAG_NARROW;
  }

  return tags;
}

static void
def_to_symbol(const SymbolDef *def, Symbol *sym, int x_ofs, int rowstride) {
  sym->c = def->c;

  /* FIXME: UNICODE_WIDE_CJK will erroneously mark
   * many of our builtin symbols as ambiguous. Find a better way to deal with
   * it. */
  sym->sc = def->sc | (get_default_tags_for_char(def->c) &
                       ~(SymbolTags)SYMBOL_TAG_AMBIGUOUS);

  sym->coverage = allocate_array((size_t)(SYMBOL_N_PIXELS), 1U, false);
  outline_to_coverage(def->outline + x_ofs, sym->coverage, rowstride);

  sym->bitmap = coverage_to_bitmap(sym->coverage, SYMBOL_WIDTH_PIXELS);
  sym->popcount = population_count_u64(sym->bitmap);

  calc_weights(sym);
}

static Symbol *init_symbol_array(const SymbolDef *defs) {
  Symbol *syms = NULL;
  int element_index = 0;
  int inner_index = 0;

  syms = allocate_array((size_t)(N_SYMBOLS_MAX), sizeof(Symbol), true);

  for (element_index = 0, inner_index = 0; defs[element_index].c;
       element_index++) {
    const size_t outline_len = strlen(defs[element_index].outline);
    assert(outline_len == SYMBOL_N_PIXELS ||
           outline_len == WIDE_SYMBOL_N_PIXELS);

    if (outline_len != SYMBOL_N_PIXELS ||
        (unicode_character_flags(defs[element_index].c) & UNICODE_WIDE)) {
      continue;
    }

    def_to_symbol(
        &defs[element_index], &syms[inner_index], 0, SYMBOL_WIDTH_PIXELS);
    inner_index++;
  }

  inner_index = generate_braille_syms(syms, inner_index);
  inner_index = generate_sextant_syms(syms, inner_index);
  (void)generate_octant_syms(syms, inner_index);
  return syms;
}

static Symbol2 *init_symbol_array_wide(const SymbolDef *defs) {
  Symbol2 *syms = NULL;
  int element_index = 0;
  int inner_index = 0;

  syms = allocate_array((size_t)(N_SYMBOLS_MAX), sizeof(Symbol2), true);

  for (element_index = 0, inner_index = 0; defs[element_index].c;
       element_index++) {
    const size_t outline_len = strlen(defs[element_index].outline);
    assert(outline_len == SYMBOL_N_PIXELS ||
           outline_len == WIDE_SYMBOL_N_PIXELS);

    if (outline_len != WIDE_SYMBOL_N_PIXELS ||
        !(unicode_character_flags(defs[element_index].c) & UNICODE_WIDE)) {
      continue;
    }

    def_to_symbol(&defs[element_index],
                  &syms[inner_index].sym[0],
                  0,
                  SYMBOL_WIDTH_PIXELS * 2);
    def_to_symbol(&defs[element_index],
                  &syms[inner_index].sym[1],
                  SYMBOL_WIDTH_PIXELS,
                  SYMBOL_WIDTH_PIXELS * 2);
    inner_index++;
  }

  return syms;
}

static void free_shared_symbols(void) {
  OwnedBuiltinSymbols *symbols = builtin_symbol_storage();

  for (Symbol *symbol = symbols->narrow; symbol->c != 0U; ++symbol) {
    free(symbol->coverage);
  }
  for (Symbol2 *symbol = symbols->wide; symbol->sym[0].c != 0U; ++symbol) {
    free(symbol->sym[0].coverage);
    free(symbol->sym[1].coverage);
  }
  free(symbols->narrow);
  free(symbols->wide);
}

void init_symbols(void) {
  OwnedBuiltinSymbols *symbols = builtin_symbol_storage();

  symbols->narrow = init_symbol_array(SYMBOL_DEFS);
  symbols->wide = init_symbol_array_wide(SYMBOL_DEFS);
  if (atexit(free_shared_symbols) != 0) {
    abort();
  }
}

SymbolTags get_tags_for_char(uint32_t code_point) {
  int element_index = 0;

  for (element_index = 0; SYMBOL_DEFS[element_index].c; element_index++) {
    const SymbolDef *def = &SYMBOL_DEFS[element_index];

    if (def->c == code_point) {
      return def->sc | (get_default_tags_for_char(def->c) &
                        ~(SymbolTags)SYMBOL_TAG_AMBIGUOUS);
    }
  }

  return get_default_tags_for_char(code_point);
}

void hamming_distance_2_vu64(const uint64_t *first,
                             const uint64_t *bitmap,
                             int *candidate_weights,
                             int n) {

  while (n--) {
    *(candidate_weights++) = portable_pop_count(first[0] ^ bitmap[0]) +
                             portable_pop_count(first[1] ^ bitmap[1]);
    bitmap += 2;
  }
}
