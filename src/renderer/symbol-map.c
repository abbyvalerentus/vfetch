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

#include "symbol-map.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h> /* qsort */
#include <string.h> /* memset, memcpy */
#include "internal/private.h"
#include "renderer-support.h"
#include "support.h"

/* Max number of candidates to return from symbol_map_find_candidates() */
enum { N_CANDIDATES_MAX = 8 };

typedef enum { SELECTOR_TAG, SELECTOR_RANGE } SelectorType;

typedef struct {
  unsigned int selector_type : 1;
  unsigned int additive : 1;

  SymbolTags tags;

  /* First and last code points are inclusive */
  uint32_t first_code_point;
  uint32_t last_code_point;
} Selector;

typedef struct {
  uint32_t c;
  uint64_t bitmap;
} Glyph;

/* Double-width glyphs */
typedef struct {
  uint32_t c;
  uint64_t bitmap[2];
} Glyph2;

/**
 * SYMBOL_WIDTH_PIXELS:
 *
 * The width of an internal symbol pixel matrix. If you are prescaling
 * input graphics, you will get the best results when scaling to a
 * multiple of this value.
 **/

/**
 * SYMBOL_HEIGHT_PIXELS:
 *
 * The height of an internal symbol pixel matrix. If you are prescaling
 * input graphics, you will get the best results when scaling to a
 * multiple of this value.
 **/

/**
 * SymbolTags:
 * @SYMBOL_TAG_NONE: Special value meaning no symbols.
 * @SYMBOL_TAG_SPACE: Space.
 * @SYMBOL_TAG_SOLID: Solid (inverse of space).
 * @SYMBOL_TAG_STIPPLE: Stipple symbols.
 * @SYMBOL_TAG_BLOCK: Block symbols.
 * @SYMBOL_TAG_BORDER: Border symbols.
 * @SYMBOL_TAG_DIAGONAL: Diagonal border symbols.
 * @SYMBOL_TAG_DOT: Symbols that look like isolated dots (excluding
 * Braille).
 * @SYMBOL_TAG_QUAD: Quadrant block symbols.
 * @SYMBOL_TAG_HHALF: Horizontal half block symbols.
 * @SYMBOL_TAG_VHALF: Vertical half block symbols.
 * @SYMBOL_TAG_HALF: Joint set of horizontal and vertical halves.
 * @SYMBOL_TAG_INVERTED: Symbols that are the inverse of simpler symbols.
 * When two symbols complement each other, only one will have this tag.
 * @SYMBOL_TAG_BRAILLE: Braille symbols.
 * @SYMBOL_TAG_TECHNICAL: Miscellaneous technical symbols.
 * @SYMBOL_TAG_GEOMETRIC: Geometric shapes.
 * @SYMBOL_TAG_ASCII: Printable ASCII characters.
 * @SYMBOL_TAG_ALPHA: Letters.
 * @SYMBOL_TAG_DIGIT: Digits.
 * @SYMBOL_TAG_ALNUM: Joint set of letters and digits.
 * @SYMBOL_TAG_NARROW: Characters that are one cell wide.
 * @SYMBOL_TAG_WIDE: Characters that are two cells wide.
 * @SYMBOL_TAG_AMBIGUOUS: Characters of uncertain width. Always excluded
 * unless specifically asked for.
 * @SYMBOL_TAG_UGLY: Characters that are generally undesired or unlikely
 * to render well. Always excluded unless specifically asked for.
 * @SYMBOL_TAG_LEGACY: Legacy computer symbols, including sextants, wedges
 * and more.
 * @SYMBOL_TAG_SEXTANT: Sextant 2x3 mosaics.
 * @SYMBOL_TAG_WEDGE: Wedge shapes that align with sextants.
 * @SYMBOL_TAG_LATIN: Latin and Latin-like symbols (superset of ASCII).
 * @SYMBOL_TAG_IMPORTED: Symbols for which glyphs were imported with
 * symbol_map_add_glyph ().
 * @SYMBOL_TAG_OCTANT: Octant 2x4 mosaics.
 * @SYMBOL_TAG_EXTRA: Symbols not in any other category.
 * @SYMBOL_TAG_BAD: Joint set of ugly and ambiguous characters. Always
 * excluded unless specifically asked for.
 * @SYMBOL_TAG_ALL: Special value meaning all supported symbols.
 **/

/**
 * SECTION:chafa-symbol-map
 * @title: SymbolMap
 * @short_description: Describes a selection of textual symbols
 *
 * A #SymbolMap describes a selection of the supported textual symbols
 * that can be used in building a printable output string from a #Canvas.
 *
 * To create a new #SymbolMap, use symbol_map_new (). You can then
 * add symbols to it using symbol_map_add_by_tags () before copying
 * it into a #CanvasConfig using canvas_config_set_symbol_map ().
 *
 * Note that some symbols match multiple tags, so it makes sense to e.g.
 * add symbols matching #SYMBOL_TAG_BORDER and then removing symbols
 * matching #SYMBOL_TAG_DIAGONAL.
 *
 * The number of available symbols is a significant factor in the speed of
 * #Canvas. For the fastest possible operation you could use a single
 * symbol -- #SYMBOL_TAG_VHALF works well by itself.
 **/

/* Private */

static uint8_t *bitmap_to_bytes(uint64_t bitmap) {
  uint8_t *cov = allocate_array((size_t)(SYMBOL_N_PIXELS), 1U, true);
  int element_index = 0;

  for (element_index = 0; element_index < SYMBOL_N_PIXELS; element_index++) {
    cov[element_index] = (bitmap >> (SYMBOL_N_PIXELS - 1 - element_index)) & 1;
  }

  return cov;
}

/* Input format must always be RGBA8. old_format is just an indicator of how
 * the channel values are to be extracted. */
static void bitmap_to_argb(uint64_t bitmap, uint8_t *argb, int rowstride) {
  uint8_t *coverage = NULL;
  int column = 0;
  int row = 0;

  for (row = 0; row < SYMBOL_HEIGHT_PIXELS; row++) {
    coverage = argb + ((ptrdiff_t)row * rowstride);

    for (column = 0; column < SYMBOL_WIDTH_PIXELS; column++) {
      const int value = (bitmap >> 63U) != 0U ? UINT8_MAX : 0;

      /* Set = 0xffffffff, clear = 0x00000000 */

      memset(coverage, value, sizeof(uint32_t));
      coverage += 4;
      bitmap <<= 1;
    }
  }
}

static void *bitmap_to_argb_alloc(uint64_t bitmap) {
  void *argb = NULL;

  argb = allocate_array(SYMBOL_N_PIXELS, sizeof(uint32_t), false);
  bitmap_to_argb(bitmap, argb, SYMBOL_WIDTH_PIXELS * 4);
  return argb;
}

static int compare_symbols_popcount(const void *first, const void *second) {
  const Symbol *a_sym = first;
  const Symbol *b_sym = second;

  if (a_sym->popcount < b_sym->popcount) {
    return -1;
  }
  if (a_sym->popcount > b_sym->popcount) {
    return 1;
  }
  return 0;
}

static int compare_symbols2_popcount(const void *first, const void *second) {
  const Symbol2 *a_sym = first;
  const Symbol2 *b_sym = second;

  if (a_sym->sym[0].popcount + a_sym->sym[1].popcount <
      b_sym->sym[0].popcount + b_sym->sym[1].popcount) {
    return -1;
  }
  if (a_sym->sym[0].popcount + a_sym->sym[1].popcount >
      b_sym->sym[0].popcount + b_sym->sym[1].popcount) {
    return 1;
  }
  return 0;
}

static void count_to_offsets(int *offsets, size_t length) {
  for (size_t index = 1U; index < length; ++index) {
    offsets[index] += offsets[index - 1U];
  }
}

static void compile_symbols(SymbolMap *symbol_map, HashMap *desired_symbols) {
  HashMapIter iter;
  uint32_t key = 0;
  void *value = NULL;
  int element_index = 0;

  for (element_index = 0; element_index < symbol_map->n_symbols;
       element_index++) {
    free(symbol_map->symbols[element_index].coverage);
    free(symbol_map->symbols[element_index].mask_u32);
  }

  free(symbol_map->symbols);
  free(symbol_map->packed_bitmaps);

  symbol_map->n_symbols = (int)(map_size(desired_symbols));
  symbol_map->symbols =
      allocate_array((size_t)symbol_map->n_symbols + 1U, sizeof(Symbol), false);

  map_iter_init(&iter, desired_symbols);
  element_index = 0;

  while (map_iter_next(&iter, &key, &value)) {
    Symbol *sym = value;
    symbol_map->symbols[element_index] = *sym;
    symbol_map->symbols[element_index].coverage = duplicate_memory(
        symbol_map->symbols[element_index].coverage, SYMBOL_N_PIXELS);
    symbol_map->symbols[element_index].mask_u32 =
        bitmap_to_argb_alloc(symbol_map->symbols[element_index].bitmap);
    element_index++;
  }

  qsort(symbol_map->symbols,
        (size_t)(symbol_map->n_symbols),
        sizeof(Symbol),
        compare_symbols_popcount);

  /* Clear sentinel */
  memset(&symbol_map->symbols[symbol_map->n_symbols], 0, sizeof(Symbol));

  symbol_map->packed_bitmaps =
      allocate_array((size_t)(symbol_map->n_symbols), sizeof(uint64_t), false);
  memset(
      symbol_map->population_starts, 0, sizeof(symbol_map->population_starts));
  for (element_index = 0; element_index < symbol_map->n_symbols;
       element_index++) {
    const Symbol *symbol = &symbol_map->symbols[element_index];
    symbol_map->packed_bitmaps[element_index] = symbol->bitmap;
    ++symbol_map->population_starts[symbol->popcount + 1];
  }
  count_to_offsets(symbol_map->population_starts, SYMBOL_N_PIXELS + 2U);
}

static void compile_symbols_wide(SymbolMap *symbol_map,
                                 HashMap *desired_symbols) {
  HashMapIter iter;
  uint32_t key = 0;
  void *value = NULL;
  int element_index = 0;

  for (element_index = 0; element_index < symbol_map->n_symbols2;
       element_index++) {
    free(symbol_map->symbols2[element_index].sym[0].coverage);
    free(symbol_map->symbols2[element_index].sym[0].mask_u32);
    free(symbol_map->symbols2[element_index].sym[1].coverage);
    free(symbol_map->symbols2[element_index].sym[1].mask_u32);
  }

  free(symbol_map->symbols2);

  symbol_map->n_symbols2 = (int)(map_size(desired_symbols));
  symbol_map->symbols2 = allocate_array(
      (size_t)symbol_map->n_symbols2 + 1U, sizeof(Symbol2), false);

  map_iter_init(&iter, desired_symbols);
  element_index = 0;

  while (map_iter_next(&iter, &key, &value)) {
    Symbol2 *sym = value;
    symbol_map->symbols2[element_index] = *sym;
    symbol_map->symbols2[element_index].sym[0].coverage = duplicate_memory(
        symbol_map->symbols2[element_index].sym[0].coverage, SYMBOL_N_PIXELS);
    symbol_map->symbols2[element_index].sym[0].mask_u32 =
        bitmap_to_argb_alloc(symbol_map->symbols2[element_index].sym[0].bitmap);
    symbol_map->symbols2[element_index].sym[1].coverage = duplicate_memory(
        symbol_map->symbols2[element_index].sym[1].coverage, SYMBOL_N_PIXELS);
    symbol_map->symbols2[element_index].sym[1].mask_u32 =
        bitmap_to_argb_alloc(symbol_map->symbols2[element_index].sym[1].bitmap);
    element_index++;
  }

  qsort(symbol_map->symbols2,
        (size_t)(symbol_map->n_symbols2),
        sizeof(Symbol2),
        compare_symbols2_popcount);

  /* Clear sentinel */
  memset(&symbol_map->symbols2[symbol_map->n_symbols2], 0, sizeof(Symbol2));

  symbol_map->packed_bitmaps2 = allocate_array(
      (size_t)symbol_map->n_symbols2 * 2U, sizeof(uint64_t), false);
  for (element_index = 0; element_index < symbol_map->n_symbols2;
       element_index++) {
    symbol_map->packed_bitmaps2[(ptrdiff_t)element_index * 2] =
        symbol_map->symbols2[element_index].sym[0].bitmap;
    symbol_map->packed_bitmaps2[(element_index * 2) + 1] =
        symbol_map->symbols2[element_index].sym[1].bitmap;
  }
}

static bool char_is_selected(DynamicArray *selectors, const Symbol *symbol) {
  SymbolTags tags = symbol->sc;
  uint32_t code_point = symbol->c;
  unsigned int unicode_flags = unicode_character_flags(code_point);
  SymbolTags auto_exclude_tags = SYMBOL_TAG_BAD;

  bool is_selected = false;
  int element_index = 0;

  /* Always exclude characters that would mangle the output */
  if (!(unicode_flags & UNICODE_PRINT) ||
      (unicode_flags & UNICODE_ZERO_WIDTH) || code_point == '\t') {
    return false;
  }

  /* We don't support RTL, so RTL characters will break the output.
   *
   * Ideally we'd exclude the R and AL bidi classes, but unfortunately we don't
   * have a convenient API available to us to determine the bidi class of a
   * character. So we just exclude a few scripts and hope for the best.
   *
   * A better implementation could extract directionality from the Unicode DB:
   *
   * https://www.unicode.org/reports/tr9/#Bidirectional_Character_Types
   * https://www.unicode.org/Public/UCD/latest/ucd/extracted/DerivedBidiClass.txt
   */
  if (unicode_flags & UNICODE_RIGHT_TO_LEFT) {
    return false;
  }

  for (element_index = 0; element_index < (int)selectors->len;
       element_index++) {
    const Selector *entries = selectors->data;
    const Selector *selector = &entries[element_index];

    switch (selector->selector_type) {
      case SELECTOR_TAG:
        if (tags & selector->tags) {
          is_selected = selector->additive ? true : false;

          /* We exclude "bad" symbols unless the user explicitly refers
           * to them by tag. I.e. the selector string "0..fffff" will not
           * include matches for "ugly", but "-ugly+0..fffff" will. */
          auto_exclude_tags &= ~selector->tags;
        }
        break;

      case SELECTOR_RANGE:
        if (code_point >= selector->first_code_point &&
            code_point <= selector->last_code_point) {
          is_selected = selector->additive ? true : false;
        }
        break;
      default:
        break;
    }
  }

  if (tags & auto_exclude_tags) {
    is_selected = false;
  }

  return is_selected;
}

static void free_symbol(void *sym_p) {
  Symbol *sym = sym_p;

  free(sym->coverage);
  free(sym->mask_u32);
  free(sym);
}

static void free_symbol_wide(void *sym_p) {
  Symbol2 *sym = sym_p;

  free(sym->sym[0].coverage);
  free(sym->sym[0].mask_u32);
  free(sym->sym[1].coverage);
  free(sym->sym[1].mask_u32);
  free(sym);
}

static void rebuild_symbols(SymbolMap *symbol_map) {
  HashMap *desired_syms = NULL;
  HashMap *desired_syms_wide = NULL;
  HashMapIter iter;
  uint32_t key = 0;
  void *value = NULL;
  int element_index = 0;

  desired_syms = index_map_new(free_symbol);
  desired_syms_wide = index_map_new(free_symbol_wide);

  const BuiltinSymbols builtin = builtin_symbols();

  /* Pick built-in symbols */

  if (symbol_map->use_builtin_glyphs) {
    for (element_index = 0; builtin.narrow[element_index].c != 0;
         element_index++) {
      if (char_is_selected(symbol_map->selectors,
                           &builtin.narrow[element_index])) {
        Symbol *sym = allocate_array((size_t)(1), sizeof(Symbol), false);

        *sym = builtin.narrow[element_index];
        sym->coverage = duplicate_memory(sym->coverage, SYMBOL_N_PIXELS);
        index_insert(desired_syms, (builtin.narrow[element_index].c), sym);
      }
    }
  }

  /* Pick built-in symbols (wide) */

  if (symbol_map->use_builtin_glyphs) {
    for (element_index = 0; builtin.wide[element_index].sym[0].c != 0;
         element_index++) {
      if (char_is_selected(symbol_map->selectors,
                           &builtin.wide[element_index].sym[0])) {
        Symbol2 *sym = allocate_array((size_t)(1), sizeof(Symbol2), false);

        *sym = builtin.wide[element_index];
        sym->sym[0].coverage =
            duplicate_memory(sym->sym[0].coverage, SYMBOL_N_PIXELS);
        sym->sym[1].coverage =
            duplicate_memory(sym->sym[1].coverage, SYMBOL_N_PIXELS);
        index_insert(
            desired_syms_wide, (builtin.wide[element_index].sym[0].c), sym);
      }
    }
  }

  /* Pick user glyph symbols */

  map_iter_init(&iter, symbol_map->glyphs);
  while (map_iter_next(&iter, &key, &value)) {
    Glyph *glyph = value;
    SymbolTags tags = get_tags_for_char(glyph->c) | SYMBOL_TAG_IMPORTED;

    if (char_is_selected(symbol_map->selectors,
                         &(Symbol){.sc = tags, .c = glyph->c})) {
      Symbol *sym = allocate_array((size_t)(1), sizeof(Symbol), true);

      sym->sc = tags;
      sym->c = glyph->c;
      sym->bitmap = glyph->bitmap;
      sym->coverage = (char *)bitmap_to_bytes(glyph->bitmap);
      sym->popcount = population_count_u64(glyph->bitmap);
      sym->fg_weight = sym->popcount;
      sym->bg_weight = SYMBOL_N_PIXELS - sym->popcount;

      index_insert(desired_syms, (glyph->c), sym);
    }
  }

  compile_symbols(symbol_map, desired_syms);
  map_free(desired_syms);

  /* Pick user glyph symbols (wide) */

  map_iter_init(&iter, symbol_map->glyphs2);
  while (map_iter_next(&iter, &key, &value)) {
    Glyph2 *glyph = value;
    SymbolTags tags = get_tags_for_char(glyph->c) | SYMBOL_TAG_IMPORTED;

    if (char_is_selected(symbol_map->selectors,
                         &(Symbol){.sc = tags, .c = glyph->c})) {
      Symbol2 *sym = allocate_array((size_t)(1), sizeof(Symbol2), true);

      sym->sym[0].sc = tags;
      sym->sym[0].c = glyph->c;
      sym->sym[0].bitmap = glyph->bitmap[0];
      sym->sym[0].coverage = (char *)bitmap_to_bytes(glyph->bitmap[0]);
      sym->sym[0].popcount = population_count_u64(glyph->bitmap[0]);
      sym->sym[0].fg_weight = sym->sym[0].popcount;
      sym->sym[0].bg_weight = SYMBOL_N_PIXELS - sym->sym[0].popcount;

      sym->sym[1].sc = tags;
      sym->sym[1].c = glyph->c;
      sym->sym[1].bitmap = glyph->bitmap[1];
      sym->sym[1].coverage = (char *)bitmap_to_bytes(glyph->bitmap[1]);
      sym->sym[1].popcount = population_count_u64(glyph->bitmap[1]);
      sym->sym[1].fg_weight = sym->sym[1].popcount;
      sym->sym[1].bg_weight = SYMBOL_N_PIXELS - sym->sym[1].popcount;

      index_insert(desired_syms_wide, (glyph->c), sym);
    }
  }

  compile_symbols_wide(symbol_map, desired_syms_wide);
  map_free(desired_syms_wide);

  symbol_map->need_rebuild = false;
}

static HashMap *copy_glyph_table(HashMap *src) {
  HashMap *dest = NULL;
  HashMapIter iter;
  uint32_t key = 0;
  void *value = NULL;

  dest = index_map_new(free);

  map_iter_init(&iter, src);
  while (map_iter_next(&iter, &key, &value)) {
    index_insert(dest, key, duplicate_memory(value, sizeof(Glyph)));
  }

  return dest;
}

static HashMap *copy_glyph2_table(HashMap *src) {
  HashMap *dest = NULL;
  HashMapIter iter;
  uint32_t key = 0;
  void *value = NULL;

  dest = index_map_new(free);

  map_iter_init(&iter, src);
  while (map_iter_next(&iter, &key, &value)) {
    index_insert(dest, key, duplicate_memory(value, sizeof(Glyph2)));
  }

  return dest;
}

static DynamicArray *copy_selector_array(DynamicArray *src) {
  DynamicArray *dest = NULL;
  int element_index = 0;

  dest = array_new(sizeof(Selector));

  for (element_index = 0; element_index < (int)src->len; element_index++) {
    const Selector *entries = src->data;
    const Selector *selector = &entries[element_index];
    array_append(dest, &(*selector), 1U);
  }

  return dest;
}

static void add_by_tags(DynamicArray *selectors, SymbolTags tags) {
  Selector selector = {0};

  selector.selector_type = SELECTOR_TAG;
  selector.additive = true;
  selector.tags = tags;

  array_append(selectors, &(selector), 1U);
}

static void remove_by_tags(DynamicArray *selectors, SymbolTags tags) {
  Selector selector = {0};

  selector.selector_type = SELECTOR_TAG;
  selector.additive = false;
  selector.tags = tags;

  array_append(selectors, &(selector), 1U);
}

static void
add_by_range(DynamicArray *selectors, uint32_t first, uint32_t last) {
  Selector selector = {0};

  selector.selector_type = SELECTOR_RANGE;
  selector.additive = true;
  selector.first_code_point = first;
  selector.last_code_point = last;

  array_append(selectors, &(selector), 1U);
}

static bool parse_code_point(const char *str,
                             int len,
                             int *parsed_len_out,
                             uint32_t *c_out) {
  enum { HEX_RADIX = 16, HEX_LETTER_OFFSET = 10 };
  int element_index = 0;
  uint32_t code = 0;
  bool result = false;

  if (len >= 1 && (str[0] == 'u' || str[0] == 'U')) {
    element_index++;
  }

  if (len >= 2 && str[0] == '0' && str[1] == 'x') {
    element_index += 2;
  }

  for (; element_index < len; element_index++) {
    int code_point = (int)str[element_index];
    int digit = 0;

    if (code_point >= '0' && code_point <= '9') {
      digit = code_point - '0';
    } else if (code_point >= 'a' && code_point <= 'f') {
      digit = code_point - 'a' + HEX_LETTER_OFFSET;
    } else if (code_point >= 'A' && code_point <= 'F') {
      digit = code_point - 'A' + HEX_LETTER_OFFSET;
    } else {
      break;
    }

    code = (code * HEX_RADIX) + (uint32_t)digit;
    result = true;
  }

  *parsed_len_out = element_index;
  *c_out = code;
  return result;
}

typedef struct {
  const char *name;
  SymbolTags sc;
} SymMapping;

static bool parse_symbol_tag(const char *name,
                             int len,
                             Selector *selector,
                             ErrorDetail **error) {
  const SymMapping map[] = {{"all", SYMBOL_TAG_ALL},
                            {"none", SYMBOL_TAG_NONE},
                            {"space", SYMBOL_TAG_SPACE},
                            {"solid", SYMBOL_TAG_SOLID},
                            {"stipple", SYMBOL_TAG_STIPPLE},
                            {"block", SYMBOL_TAG_BLOCK},
                            {"border", SYMBOL_TAG_BORDER},
                            {"diagonal", SYMBOL_TAG_DIAGONAL},
                            {"dot", SYMBOL_TAG_DOT},
                            {"quad", SYMBOL_TAG_QUAD},
                            {"half", SYMBOL_TAG_HALF},
                            {"hhalf", SYMBOL_TAG_HHALF},
                            {"vhalf", SYMBOL_TAG_VHALF},
                            {"inverted", SYMBOL_TAG_INVERTED},
                            {"braille", SYMBOL_TAG_BRAILLE},
                            {"sextant", SYMBOL_TAG_SEXTANT},
                            {"wedge", SYMBOL_TAG_WEDGE},
                            {"technical", SYMBOL_TAG_TECHNICAL},
                            {"geometric", SYMBOL_TAG_GEOMETRIC},
                            {"ascii", SYMBOL_TAG_ASCII},
                            {"alpha", SYMBOL_TAG_ALPHA},
                            {"digit", SYMBOL_TAG_DIGIT},
                            {"narrow", SYMBOL_TAG_NARROW},
                            {"wide", SYMBOL_TAG_WIDE},
                            {"ambiguous", SYMBOL_TAG_AMBIGUOUS},
                            {"ugly", SYMBOL_TAG_UGLY},
                            {"extra", SYMBOL_TAG_EXTRA},
                            {"alnum", SYMBOL_TAG_ALNUM},
                            {"bad", SYMBOL_TAG_BAD},
                            {"legacy", SYMBOL_TAG_LEGACY},
                            {"latin", SYMBOL_TAG_LATIN},
                            {"import", SYMBOL_TAG_IMPORTED},
                            {"imported", SYMBOL_TAG_IMPORTED},
                            {"octant", SYMBOL_TAG_OCTANT},

                            {NULL, 0}};
  int parsed_len = 0;
  int element_index = 0;

  /* Tag? */

  for (element_index = 0; map[element_index].name; element_index++) {
    if (!ascii_compare_n(map[element_index].name, name, (size_t)(len))) {
      selector->tags = map[element_index].sc;
      selector->selector_type = SELECTOR_TAG;
      return true;
    }
  }

  /* Range? */

  if (!parse_code_point(name, len, &parsed_len, &selector->first_code_point)) {
    goto err;
  }

  if (len - parsed_len > 0) {
    int parsed_last_len = 0;

    if (len - parsed_len < 3 || name[parsed_len] != '.' ||
        name[parsed_len + 1] != '.' ||
        !parse_code_point(name + parsed_len + 2,
                          len - parsed_len - 2,
                          &parsed_last_len,
                          &selector->last_code_point) ||
        parsed_len + 2 + parsed_last_len != len) {
      goto err;
    }
  } else {
    selector->last_code_point = selector->first_code_point;
  }

  selector->selector_type = SELECTOR_RANGE;
  return true;

err:
  /* Bad input */
  detail_set(error, "Unrecognized symbol tag '%.*s'.", len, name);
  return false;
}

static const char *parse_selector_set(const char *cursor,
                                      DynamicArray *selectors,
                                      bool additive,
                                      ErrorDetail **error) {
  bool escape = false;

  for (; *cursor; cursor = utf8_next(cursor)) {
    uint32_t code_point = utf8_codepoint(cursor);
    if (code_point == ']' && !escape) {
      return cursor + 1;
    }
    if (code_point == '\\' && !escape) {
      escape = true;
      continue;
    }
    Selector selector = {.selector_type = SELECTOR_RANGE,
                         .additive = additive,
                         .first_code_point = code_point,
                         .last_code_point = code_point};
    array_append(selectors, &selector, 1U);
    escape = false;
  }

  detail_set(error, "Syntax error in symbol selector set.");
  return NULL;
}

static bool parse_selectors(SymbolMap *symbol_map,
                            const char *selectors,
                            ErrorDetail **error) {
  const char *word_start = selectors;
  bool has_operation = false;
  bool additive = true;
  bool do_clear = false;
  bool result = false;
  DynamicArray *selector_array = array_new(sizeof(Selector));

  while (*word_start) {
    word_start += strspn(word_start, " ,");
    if (!*word_start) {
      break;
    }

    if (*word_start == '-' || *word_start == '+') {
      additive = *word_start == '+';
      has_operation = true;
      word_start++;
    }

    word_start += strspn(word_start, " ");
    if (!*word_start) {
      break;
    }

    if (!has_operation) {
      do_clear = true;
      has_operation = true;
    }

    if (*word_start == '[') {
      word_start =
          parse_selector_set(word_start + 1, selector_array, additive, error);
      if (!word_start) {
        goto out;
      }
      continue;
    }

    int count = (int)strspn(
        word_start,
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.");
    if (count == 0) {
      detail_set(error, "Syntax error in symbol tag selectors.");
      goto out;
    }
    Selector selector = {.additive = additive};
    if (!parse_symbol_tag(word_start, count, &selector, error)) {
      goto out;
    }
    array_append(selector_array, &selector, 1U);
    word_start += count;
  }

  if (do_clear) {
    array_resize(symbol_map->selectors, 0);
  }
  array_append(
      symbol_map->selectors, selector_array->data, selector_array->len);

  symbol_map->need_rebuild = true;
  result = true;

out:
  array_free(selector_array);
  return result;
}

void symbol_map_init(SymbolMap *symbol_map) {
  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);

  /* We need the global symbol table */
  init();

  memset(symbol_map, 0, sizeof(*symbol_map));
  symbol_map->refs = 1;
  symbol_map->use_builtin_glyphs = true;
  symbol_map->glyphs = index_map_new(free);
  symbol_map->glyphs2 = index_map_new(free);
  symbol_map->selectors = array_new(sizeof(Selector));
}

void symbol_map_deinit(SymbolMap *symbol_map) {
  int element_index = 0;

  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);

  for (element_index = 0; element_index < symbol_map->n_symbols;
       element_index++) {
    free(symbol_map->symbols[element_index].coverage);
    free(symbol_map->symbols[element_index].mask_u32);
  }

  for (element_index = 0; element_index < symbol_map->n_symbols2;
       element_index++) {
    free(symbol_map->symbols2[element_index].sym[0].coverage);
    free(symbol_map->symbols2[element_index].sym[0].mask_u32);
    free(symbol_map->symbols2[element_index].sym[1].coverage);
    free(symbol_map->symbols2[element_index].sym[1].mask_u32);
  }

  map_free(symbol_map->glyphs);
  map_free(symbol_map->glyphs2);
  array_free(symbol_map->selectors);
  free(symbol_map->symbols);
  free(symbol_map->symbols2);
  free(symbol_map->packed_bitmaps);
  free(symbol_map->packed_bitmaps2);
}

void symbol_map_copy_contents(SymbolMap *dest, const SymbolMap *src) {
  RENDERER_RETURN_IF_INVALID(dest != NULL);
  RENDERER_RETURN_IF_INVALID(src != NULL);

  renderer_ref_copy(dest, src, sizeof(*dest));

  dest->glyphs = copy_glyph_table(dest->glyphs);
  dest->glyphs2 = copy_glyph2_table(dest->glyphs2);
  dest->selectors = copy_selector_array(dest->selectors);
  dest->symbols = NULL;
  dest->n_symbols = 0;
  dest->symbols2 = NULL;
  dest->n_symbols2 = 0;
  dest->packed_bitmaps = NULL;
  dest->packed_bitmaps2 = NULL;
  dest->need_rebuild = true;
  dest->refs = 1;

  if (!src->need_rebuild) {
    symbol_map_prepare(dest);
  }
}

void symbol_map_prepare(SymbolMap *symbol_map) {
  if (!symbol_map->need_rebuild) {
    return;
  }

  rebuild_symbols(symbol_map);
}

bool symbol_map_has_symbol(const SymbolMap *symbol_map, uint32_t symbol) {
  int element_index = 0;

  RENDERER_RETURN_VALUE_IF_INVALID(symbol_map != NULL, false);

  /* FIXME: Use gunichars as keys in hash table instead */

  for (element_index = 0; element_index < symbol_map->n_symbols;
       element_index++) {
    const Symbol *sym = &symbol_map->symbols[element_index];

    if (sym->c == symbol) {
      return true;
    }
  }

  for (element_index = 0; element_index < symbol_map->n_symbols2;
       element_index++) {
    const Symbol2 *sym = &symbol_map->symbols2[element_index];

    if (sym->sym[0].c == symbol) {
      return true;
    }
  }

  return false;
}

/* Only call this when you know the candidate should be inserted */
static void insert_candidate(Candidate *candidates, const Candidate *new_cand) {
  int element_index = 0;

  element_index = N_CANDIDATES_MAX - 1;

  while (element_index) {
    element_index--;

    if (new_cand->hamming_distance >=
        candidates[element_index].hamming_distance) {
      memmove(candidates + element_index + 2,
              candidates + element_index + 1,
              (unsigned long)((N_CANDIDATES_MAX - 2 - element_index)) *
                  sizeof(Candidate));
      candidates[element_index + 1] = *new_cand;
      return;
    }
  }

  memmove(
      candidates + 1, candidates, (N_CANDIDATES_MAX - 1) * sizeof(Candidate));
  candidates[0] = *new_cand;
}

static void consider_candidate(Candidate *candidates, Candidate candidate) {
  if (candidate.hamming_distance <
      candidates[N_CANDIDATES_MAX - 1].hamming_distance) {
    insert_candidate(candidates, &candidate);
  }
}

void symbol_map_find_candidates(const SymbolMap *symbol_map,
                                uint64_t bitmap,
                                bool do_inverse,
                                Candidate *candidates_out,
                                int *n_candidates_inout) {
  Candidate candidates[N_CANDIDATES_MAX] = {{0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false}};
  int element_index = 0;

  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);

  if (symbol_map->n_symbols == 0) {
    *n_candidates_inout = 0;
    return;
  }

  const int source_weight = population_count_u64(bitmap);
  const int *offsets = symbol_map->population_starts;
  for (int weight = 0; weight <= SYMBOL_N_PIXELS; ++weight) {
    const int first = offsets[weight];
    const int end = offsets[weight + 1];
    if (first == end) {
      continue;
    }
    /* The population difference is a lower bound on Hamming distance. */
    const int limit = candidates[N_CANDIDATES_MAX - 1].hamming_distance;
    if (abs(source_weight - weight) >= limit &&
        (!do_inverse ||
         abs(source_weight - (SYMBOL_N_PIXELS - weight)) >= limit)) {
      continue;
    }
    for (int index = first; index < end; ++index) {
      const int distance =
          population_count_u64(bitmap ^ symbol_map->packed_bitmaps[index]);
      Candidate candidate = {.symbol_index = index,
                             .hamming_distance = (uint8_t)distance};
      consider_candidate(candidates, candidate);
      if (do_inverse) {
        candidate.hamming_distance = (uint8_t)(SYMBOL_N_PIXELS - distance);
        candidate.is_inverted = true;
        consider_candidate(candidates, candidate);
      }
    }
  }

  for (element_index = 0; element_index < N_CANDIDATES_MAX; element_index++) {
    if (candidates[element_index].hamming_distance > SYMBOL_N_PIXELS) {
      break;
    }
  }

  element_index = *n_candidates_inout = MIN(element_index, *n_candidates_inout);
  memcpy(candidates_out,
         candidates,
         (unsigned long)(element_index) * sizeof(Candidate));
}

void symbol_map_find_wide_candidates(const SymbolMap *symbol_map,
                                     const uint64_t *bitmaps,
                                     bool do_inverse,
                                     Candidate *candidates_out,
                                     int *n_candidates_inout) {
  Candidate candidates[N_CANDIDATES_MAX] = {
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false},
      {0, ((2 * SYMBOL_N_PIXELS) + 1), false}};
  int *ham_dist = NULL;
  int element_index = 0;

  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);

  ham_dist =
      allocate_array((size_t)symbol_map->n_symbols2 + 1U, sizeof(int), false);
  if (!ham_dist) {
    *n_candidates_inout = 0;
    return;
  }

  hamming_distance_2_vu64(
      bitmaps, symbol_map->packed_bitmaps2, ham_dist, symbol_map->n_symbols2);

  if (do_inverse) {
    for (element_index = 0; element_index < symbol_map->n_symbols2;
         element_index++) {
      Candidate cand;
      int hamming_distance = ham_dist[element_index];

      if (hamming_distance <
          candidates[N_CANDIDATES_MAX - 1].hamming_distance) {
        cand.symbol_index = element_index;
        cand.hamming_distance = (uint8_t)(hamming_distance);
        cand.is_inverted = false;
        insert_candidate(candidates, &cand);
      }

      hamming_distance = (2 * SYMBOL_N_PIXELS) - hamming_distance;

      if (hamming_distance <
          candidates[N_CANDIDATES_MAX - 1].hamming_distance) {
        cand.symbol_index = element_index;
        cand.hamming_distance = (uint8_t)(hamming_distance);
        cand.is_inverted = true;
        insert_candidate(candidates, &cand);
      }
    }
  } else {
    for (element_index = 0; element_index < symbol_map->n_symbols2;
         element_index++) {
      Candidate cand;
      int hamming_distance = ham_dist[element_index];

      if (hamming_distance <
          candidates[N_CANDIDATES_MAX - 1].hamming_distance) {
        cand.symbol_index = element_index;
        cand.hamming_distance = (uint8_t)(hamming_distance);
        cand.is_inverted = false;
        insert_candidate(candidates, &cand);
      }
    }
  }

  for (element_index = 0; element_index < N_CANDIDATES_MAX; element_index++) {
    if (candidates[element_index].hamming_distance > (2 * SYMBOL_N_PIXELS)) {
      break;
    }
  }

  element_index = *n_candidates_inout = MIN(element_index, *n_candidates_inout);
  memcpy(candidates_out,
         candidates,
         (unsigned long)(element_index) * sizeof(Candidate));

  free(ham_dist);
}

/* Assumes symbols are sorted by ascending popcount */
static int find_closest_popcount(const SymbolMap *symbol_map, int popcount) {
  int element_index = 0;
  int inner_index = 0;

  assert(symbol_map->n_symbols > 0);

  element_index = 0;
  inner_index = symbol_map->n_symbols - 1;

  while (element_index < inner_index) {
    int third_index = (element_index + inner_index + 1) / 2;

    if (popcount < symbol_map->symbols[third_index].popcount) {
      inner_index = third_index - 1;
    } else if (popcount >= symbol_map->symbols[third_index].popcount) {
      element_index = third_index;
    } else {
      element_index = inner_index = third_index;
    }
  }

  /* If we didn't find the exact popcount, the i+1'th element may be
   * a closer match. */

  if (element_index < symbol_map->n_symbols - 1 &&
      (abs(popcount - symbol_map->symbols[element_index + 1].popcount) <
       abs(popcount - symbol_map->symbols[element_index].popcount))) {
    element_index++;
  }

  return element_index;
}

/* Always returns zero or one candidates. We may want to do more in the future
 */
void symbol_map_find_fill_candidates(const SymbolMap *symbol_map,
                                     int popcount,
                                     bool do_inverse,
                                     Candidate *candidates_out,
                                     int *n_candidates_inout) {
  Candidate candidates[N_CANDIDATES_MAX] = {{0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false},
                                            {0, (SYMBOL_N_PIXELS + 1), false}};
  int sym = 0;
  int distance = 0;
  int element_index = 0;

  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);

  if (!*n_candidates_inout) {
    return;
  }

  if (symbol_map->n_symbols == 0) {
    *n_candidates_inout = 0;
    return;
  }

  sym = find_closest_popcount(symbol_map, popcount);
  candidates[0].symbol_index = sym;
  candidates[0].hamming_distance =
      (uint8_t)(abs(popcount - symbol_map->symbols[sym].popcount));
  candidates[0].is_inverted = false;

  if (do_inverse && candidates[0].hamming_distance != 0) {
    sym = find_closest_popcount(symbol_map, SYMBOL_N_PIXELS - popcount);
    distance =
        abs(SYMBOL_N_PIXELS - popcount - symbol_map->symbols[sym].popcount);

    if (distance < candidates[0].hamming_distance) {
      candidates[0].symbol_index = sym;
      candidates[0].hamming_distance = (uint8_t)(distance);
      candidates[0].is_inverted = true;
    }
  }

  for (element_index = 0; element_index < N_CANDIDATES_MAX; element_index++) {
    if (candidates[element_index].hamming_distance > SYMBOL_N_PIXELS) {
      break;
    }
  }

  element_index = *n_candidates_inout = MIN(element_index, *n_candidates_inout);
  memcpy(candidates_out,
         candidates,
         (unsigned long)(element_index) * sizeof(Candidate));
}

/* Assumes symbols are sorted by ascending popcount */
/* Always returns zero or one candidates. We may want to do more in the future
 */
/* Public */

/**
 * symbol_map_new:
 *
 * Creates a new #SymbolMap representing a set of Unicode symbols. The
 * symbol map starts out empty.
 *
 * Returns: The new symbol map
 **/
SymbolMap *symbol_map_new(void) {
  SymbolMap *symbol_map = NULL;

  symbol_map = allocate_array((size_t)(1), sizeof(SymbolMap), false);
  symbol_map_init(symbol_map);
  return symbol_map;
}

/**
 * symbol_map_unref:
 * @symbol_map: Symbol map to remove a reference from
 *
 * Removes a reference from @symbol_map. When remaining references drops to
 * zero, the symbol map is freed and can no longer be used.
 **/
void symbol_map_unref(SymbolMap *symbol_map) {
  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);

  if (renderer_ref_drop(&symbol_map->refs)) {
    symbol_map_deinit(symbol_map);
    free(symbol_map);
  }
}

/**
 * symbol_map_add_by_tags:
 * @symbol_map: Symbol map to add symbols to
 * @tags: Selector tags for symbols to add
 *
 * Adds symbols matching the set of @tags to @symbol_map.
 **/
void symbol_map_add_by_tags(SymbolMap *symbol_map, SymbolTags tags) {
  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&symbol_map->refs));

  add_by_tags(symbol_map->selectors, tags);

  symbol_map->need_rebuild = true;
}

/**
 * symbol_map_remove_by_tags:
 * @symbol_map: Symbol map to remove symbols from
 * @tags: Selector tags for symbols to remove
 *
 * Removes symbols matching the set of @tags from @symbol_map.
 **/
void symbol_map_remove_by_tags(SymbolMap *symbol_map, SymbolTags tags) {
  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&symbol_map->refs));

  remove_by_tags(symbol_map->selectors, tags);

  symbol_map->need_rebuild = true;
}

/**
 * symbol_map_add_by_range:
 * @symbol_map: Symbol map to add symbols to
 * @first: First code point to add, inclusive
 * @last: Last code point to add, inclusive
 *
 * Adds symbols in the code point range starting with @first
 * and ending with @last to @symbol_map.
 *
 * Since: 1.4
 **/
void symbol_map_add_by_range(SymbolMap *symbol_map,
                             uint32_t first,
                             uint32_t last) {
  RENDERER_RETURN_IF_INVALID(symbol_map != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&symbol_map->refs));

  add_by_range(symbol_map->selectors, first, last);

  symbol_map->need_rebuild = true;
}

/**
 * symbol_map_apply_selectors:
 * @symbol_map: Symbol map to apply selection to
 * @selectors: A string specifying selections
 * @error: Return location for an error, or %NULL
 *
 * Parses a string consisting of symbol tags separated by [+-,] and
 * applies the pattern to @symbol_map. If the string begins with + or -,
 * it's understood to be relative to the current set in @symbol_map,
 * otherwise the map is cleared first.
 *
 * The symbol tags are string versions of #SymbolTags, i.e.
 * [all, none, space, solid, stipple, block, border, diagonal, dot,
 * quad, half, hhalf, vhalf, braille, technical, geometric, ascii,
 * extra].
 *
 * Examples: "block,border" sets map to contain symbols matching either
 * of those tags. "+block,border-dot,stipple" adds block and border
 * symbols then removes dot and stipple symbols.
 *
 * If there is a parse error, none of the changes are applied.
 *
 * Returns: %true on success, %false if there was a parse error
 **/
bool symbol_map_apply_selectors(SymbolMap *symbol_map,
                                const char *selectors,
                                ErrorDetail **error) {
  RENDERER_RETURN_VALUE_IF_INVALID(symbol_map != NULL, false);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&symbol_map->refs), false);

  return parse_selectors(symbol_map, selectors, error);
}
