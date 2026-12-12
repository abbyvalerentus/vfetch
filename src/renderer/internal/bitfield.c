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

#include "internal/bitfield.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "renderer-support.h"
#include "support.h"

enum { BITS_PER_WORD = sizeof(uint32_t) * CHAR_BIT };

static size_t bitfield_word_count(unsigned int n_bits) {
  return (n_bits / BITS_PER_WORD) + (n_bits % BITS_PER_WORD != 0U);
}

void bitfield_clear(Bitfield *bitfield) {
  memset(bitfield->bits,
         0,
         bitfield_word_count(bitfield->n_bits) * sizeof(*bitfield->bits));
}

void bitfield_deinit(Bitfield *bitfield) {
  free(bitfield->bits);
  bitfield->n_bits = 0;
  bitfield->bits = NULL;
}

bool bitfield_get_bit(const Bitfield *bitfield, unsigned int nth) {
  unsigned int index = 0;
  unsigned int shift = 0;

  RENDERER_RETURN_VALUE_IF_INVALID(nth < bitfield->n_bits, false);

  index = nth / BITS_PER_WORD;
  shift = nth % BITS_PER_WORD;

  return (bitfield->bits[index] >> shift) & 1U;
}

void bitfield_init(Bitfield *bitfield, unsigned int n_bits) {
  bitfield->n_bits = n_bits;
  bitfield->bits = allocate_array(
      bitfield_word_count(n_bits), sizeof(*bitfield->bits), true);
}

void bitfield_set_bit(Bitfield *bitfield, unsigned int nth, bool value) {
  unsigned int index = 0;
  unsigned int shift = 0;
  uint32_t v32 = 0;

  RENDERER_RETURN_IF_INVALID(nth < bitfield->n_bits);

  index = nth / BITS_PER_WORD;
  shift = nth % BITS_PER_WORD;
  v32 = (uint32_t)!!value;

  bitfield->bits[index] =
      (bitfield->bits[index] & ~(UINT32_C(1) << shift)) | (v32 << shift);
}
