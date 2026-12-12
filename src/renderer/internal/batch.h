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

#ifndef SRC_RENDERER_INTERNAL_BATCH_H
#define SRC_RENDERER_INTERNAL_BATCH_H

typedef struct {
  int first_row;
  int n_rows;
  void *ret_p;
  int ret_n;
} BatchInfo;

typedef void (*BatchFunction)(BatchInfo *batch, void *context);

typedef struct {
  void *context;
  BatchFunction process;
  BatchFunction finish;
  int rows;
  int batch_count;
  int unit;
} BatchRequest;

void render_batches(BatchRequest request);

#endif /* SRC_RENDERER_INTERNAL_BATCH_H */
