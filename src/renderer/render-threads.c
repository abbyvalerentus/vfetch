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

#include "render-threads.h"
#include <pthread.h>
#include <stddef.h>
#include "internal/palette.h"
#include "internal/private.h"
#include "renderer-support.h"

enum { AUTO_THREAD_COUNT_MAX = 24 };

static int access_thread_limit(const int *new_limit) {
  static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
  static int limit = -1;
  (void)pthread_mutex_lock(&mutex);
  if (new_limit != NULL) {
    limit = *new_limit;
  }
  const int current = limit;
  (void)pthread_mutex_unlock(&mutex);
  return current;
}

static void init_renderer(void) {
  init_palette();
  init_symbols();
}

void init(void) {
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  (void)pthread_once(&once, init_renderer);
}

int get_render_thread_count(void) {
  return access_thread_limit(NULL);
}

void set_render_thread_count(int count) {
  if (count >= -1) {
    (void)access_thread_limit(&count);
  }
}

int resolve_render_thread_count(void) {
  const int count = get_render_thread_count();
  if (count < 0) {
    const int available = renderer_processors();
    return available > AUTO_THREAD_COUNT_MAX ? AUTO_THREAD_COUNT_MAX
                                             : available;
  }
  return count > 0 ? count : 1;
}
