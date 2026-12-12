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

#ifndef SRC_RENDERER_BITFIELD_H
#define SRC_RENDERER_BITFIELD_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
  uint32_t *bits;
  unsigned int n_bits;
} Bitfield;

void bitfield_init(Bitfield *bitfield, unsigned int n_bits);

void bitfield_deinit(Bitfield *bitfield);

void bitfield_clear(Bitfield *bitfield);

bool bitfield_get_bit(const Bitfield *bitfield, unsigned int nth);

void bitfield_set_bit(Bitfield *bitfield, unsigned int nth, bool value);

#endif /* SRC_RENDERER_BITFIELD_H */
