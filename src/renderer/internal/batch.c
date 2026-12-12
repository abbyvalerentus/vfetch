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

#include "internal/batch.h"
#include <pthread.h>
#include <stdlib.h>
#include "render-threads.h"

typedef struct {
  BatchInfo *batches;
  BatchFunction process;
  void *context;
  pthread_mutex_t mutex;
  size_t next;
  size_t count;
} BatchWork;

static int update_thread_slots(int change) {
  static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
  static size_t reserved = 0U;
  const int limit = resolve_render_thread_count();
  int granted = 0;

  (void)pthread_mutex_lock(&mutex);
  if (change < 0) {
    reserved -= (size_t)(-change);
  } else {
    granted = change < limit ? change : limit;
    while (granted > 1 && reserved > (size_t)(limit - granted)) {
      granted /= 2;
    }
    reserved += (size_t)granted;
  }
  (void)pthread_mutex_unlock(&mutex);

  return granted;
}

static void *process_batches(void *context) {
  BatchWork *work = context;
  for (;;) {
    (void)pthread_mutex_lock(&work->mutex);
    const size_t index = work->next;
    if (index < work->count) {
      ++work->next;
    }
    (void)pthread_mutex_unlock(&work->mutex);
    if (index >= work->count) {
      return NULL;
    }
    work->process(&work->batches[index], work->context);
  }
}

static void run_batches(BatchWork *work, int threads) {
  const size_t capacity = (size_t)(threads - 1);
  pthread_t *workers =
      capacity > 0U ? calloc(capacity, sizeof(*workers)) : NULL;
  size_t started = 0U;
  if (workers != NULL) {
    while (started < capacity &&
           pthread_create(&workers[started], NULL, process_batches, work) ==
               0) {
      ++started;
    }
  }
  (void)process_batches(work);
  for (size_t index = 0U; index < started; ++index) {
    if (pthread_join(workers[index], NULL) != 0) {
      abort();
    }
  }
  free(workers);
}

static size_t split_batches(BatchInfo *batches, int rows, int count, int unit) {
  const int units = (rows / unit) + (rows % unit != 0);
  const float division = (float)units / (float)count;
  const float step = division >= 1.0F ? division : 1.0F;
  size_t used = 0U;
  int first = 0;
  float offset = 0.0F;
  for (int index = 0; index < count && first < rows; ++index) {
    offset += step;
    const int end = index == count - 1 || offset >= (float)units
                        ? rows
                        : (int)offset * unit;
    if (end > first) {
      batches[used].first_row = first;
      batches[used].n_rows = end - first;
      ++used;
      first = end;
    }
  }
  return used;
}

void render_batches(BatchRequest request) {
  if (request.rows < 1 || request.batch_count < 1 || request.unit < 1) {
    return;
  }

  const int units =
      (request.rows / request.unit) + (request.rows % request.unit != 0);
  request.batch_count =
      request.batch_count > units ? units : request.batch_count;
  BatchInfo *batches = calloc((size_t)request.batch_count, sizeof(*batches));
  if (batches == NULL) {
    abort();
  }
  const size_t used =
      split_batches(batches, request.rows, request.batch_count, request.unit);
  BatchWork work = {.batches = batches,
                    .process = request.process,
                    .context = request.context,
                    .count = used};
  if (pthread_mutex_init(&work.mutex, NULL) != 0) {
    abort();
  }

  const int threads = update_thread_slots((int)used);
  run_batches(&work, threads);
  (void)pthread_mutex_destroy(&work.mutex);
  if (request.finish != NULL) {
    for (size_t index = 0U; index < used; ++index) {
      request.finish(&batches[index], request.context);
    }
  }

  (void)update_thread_slots(-threads);
  free(batches);
}
