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

#ifndef SRC_RENDERER_PASSTHROUGH_ENCODER_H
#define SRC_RENDERER_PASSTHROUGH_ENCODER_H

#include "common.h"
#include "support.h"
#include "term-info.h"

typedef struct {
  Passthrough mode;
  TermInfo *term_info;
  StringBuffer *out;
  int packet_size;
} PassthroughEncoder;

void passthrough_encoder_begin(PassthroughEncoder *ptenc,
                               Passthrough passthrough,
                               TermInfo *term_info,
                               StringBuffer *out_str);
void passthrough_encoder_end(PassthroughEncoder *ptenc);

void passthrough_encoder_append(PassthroughEncoder *ptenc, const char *input);
void passthrough_encoder_append_len(PassthroughEncoder *ptenc,
                                    const char *input,
                                    int len);
void passthrough_encoder_flush(PassthroughEncoder *ptenc);
void passthrough_encoder_reset(PassthroughEncoder *ptenc);

#endif /* SRC_RENDERER_PASSTHROUGH_ENCODER_H */
