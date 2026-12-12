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

#ifndef SRC_RENDERER_SYMBOL_MAP_H
#define SRC_RENDERER_SYMBOL_MAP_H

#include <stdbool.h>
#include <stdint.h>
#include "support.h"

enum { SYMBOL_WIDTH_PIXELS = 8, SYMBOL_HEIGHT_PIXELS = 8 };

enum { CODEPOINT_FULL_BLOCK = 0x2588 };

typedef uint32_t SymbolTags;

enum {
  SYMBOL_TAG_NONE = 0,

  SYMBOL_TAG_SPACE = (1 << 0),
  SYMBOL_TAG_SOLID = (1 << 1),
  SYMBOL_TAG_STIPPLE = (1 << 2),
  SYMBOL_TAG_BLOCK = (1 << 3),
  SYMBOL_TAG_BORDER = (1 << 4),
  SYMBOL_TAG_DIAGONAL = (1 << 5),
  SYMBOL_TAG_DOT = (1 << 6),
  SYMBOL_TAG_QUAD = (1 << 7),
  SYMBOL_TAG_HHALF = (1 << 8),
  SYMBOL_TAG_VHALF = (1 << 9),
  SYMBOL_TAG_HALF = ((SYMBOL_TAG_HHALF) | (SYMBOL_TAG_VHALF)),
  SYMBOL_TAG_INVERTED = (1 << 10),
  SYMBOL_TAG_BRAILLE = (1 << 11),
  SYMBOL_TAG_TECHNICAL = (1 << 12),
  SYMBOL_TAG_GEOMETRIC = (1 << 13),
  SYMBOL_TAG_ASCII = (1 << 14),
  SYMBOL_TAG_ALPHA = (1 << 15),
  SYMBOL_TAG_DIGIT = (1 << 16),
  SYMBOL_TAG_ALNUM = SYMBOL_TAG_ALPHA | SYMBOL_TAG_DIGIT,
  SYMBOL_TAG_NARROW = (1 << 17),
  SYMBOL_TAG_WIDE = (1 << 18),
  SYMBOL_TAG_AMBIGUOUS = (1 << 19),
  SYMBOL_TAG_UGLY = (1 << 20),
  SYMBOL_TAG_LEGACY = (1 << 21),
  SYMBOL_TAG_SEXTANT = (1 << 22),
  SYMBOL_TAG_WEDGE = (1 << 23),
  SYMBOL_TAG_LATIN = (1 << 24),
  SYMBOL_TAG_IMPORTED = (1 << 25),
  SYMBOL_TAG_OCTANT = (1 << 26),
  SYMBOL_TAG_EXTRA = (1 << 30),
  SYMBOL_TAG_BAD = SYMBOL_TAG_AMBIGUOUS | SYMBOL_TAG_UGLY
};

#define SYMBOL_TAG_ALL (~(SymbolTags)(SYMBOL_TAG_EXTRA | SYMBOL_TAG_BAD))

typedef struct SymbolMap SymbolMap;

SymbolMap *symbol_map_new(void);
void symbol_map_unref(SymbolMap *symbol_map);

/* --- Selectors --- */

void symbol_map_add_by_tags(SymbolMap *symbol_map, SymbolTags tags);
void symbol_map_remove_by_tags(SymbolMap *symbol_map, SymbolTags tags);

void symbol_map_add_by_range(SymbolMap *symbol_map,
                             uint32_t first,
                             uint32_t last);

bool symbol_map_apply_selectors(SymbolMap *symbol_map,
                                const char *selectors,
                                ErrorDetail **error);

#endif /* SRC_RENDERER_SYMBOL_MAP_H */
