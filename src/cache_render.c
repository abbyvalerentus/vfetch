/* SPDX-License-Identifier: Unlicense */

#include "cache_render.h"
#include <errno.h>
#include <inttypes.h>
#include <libavutil/time.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cache.h"
#include "canvas.h"
#include "config.h"
#include "error.h"
#include "media.h"
#include "render-threads.h"
#include "renderer-support.h"
#include "state.h"
#include "support.h"
#include "utils.h"
#include "video.h"
#include "video_defs.h"

enum {
  K_MIB = 1024 * 1024,
  K_AUTO_WORKERS = 4,
  K_SLOTS_PER_WORKER = 2,
  K_RENDERED_SYMBOL_BYTES = 64,
  K_RENDERED_BITMAP_BYTES = 12,
  K_RENDERED_SIXEL_BYTES = 32,
  K_RENDERED_OVERHEAD = 4096
};

typedef struct CacheJob {
  MediaImage image;
  StringBuffer *output;
  uint64_t reservation;
  bool complete;
} CacheJob;

typedef struct CacheQueue {
  pthread_mutex_t mutex;
  pthread_cond_t work_available;
  pthread_cond_t result_available;
  const ProgramOptions *args;
  CacheJob *jobs;
  size_t capacity;
  size_t oldest;
  size_t count;
  size_t next_job;
  size_t unclaimed;
  uint64_t budget;
  uint64_t reserved;
  uint64_t peak_reserved;
  uint64_t result_reserve;
  bool closing;
} CacheQueue;

typedef struct CacheWorker {
  CacheQueue *queue;
  Canvas *canvas;
  pthread_t thread;
  int64_t render_us;
} CacheWorker;

static AppResult write_frame(AppState *state,
                             CacheFiles *files,
                             const StringBuffer *output,
                             double pts) {
  /* Only the cache writer advances the counter. */
  size_t frame = state->ascii_frames_completed;
  if (!output) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Chafa could not render %s frame %zu at %.3f s for '%s'",
                 0,
                 state->args->format_arg,
                 frame,
                 pts,
                 state->args->filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  if (output->len > UINT64_MAX - files->next_offset) {
    report_error(APP_ERROR_FILE_IO,
                 "Frame %zu of '%s' would exceed the maximum cache size",
                 0,
                 frame,
                 state->args->filename);
    return APP_ERROR_FILE_IO;
  }
  FrameMetadata meta = {
      .offset = files->next_offset, .length = output->len, .pts = pts};
  const int64_t started = state->args->timings ? av_gettime_relative() : 0;
  if (fwrite(output->str, 1, output->len, files->data_file) != output->len) {
    report_error(
        APP_ERROR_FILE_IO,
        "Could not write %zu bytes for frame %zu at %.3f s to '%s/frames.dat'",
        errno,
        output->len,
        frame,
        pts,
        state->current_args_cache_dir);
    return APP_ERROR_FILE_IO;
  }
  if (fwrite(&meta, sizeof(meta), 1, files->meta_file) != 1) {
    report_error(
        APP_ERROR_FILE_IO,
        "Could not write frame %zu metadata at %.3f s to '%s/frames.meta'",
        errno,
        frame,
        pts,
        state->current_args_cache_dir);
    return APP_ERROR_FILE_IO;
  }
  if (state->args->timings) {
    state->cache_timings.write_us += av_gettime_relative() - started;
  }
  files->next_offset += output->len;
  (void)pthread_mutex_lock(&state->status_mutex);
  ++state->ascii_frames_completed;
  (void)pthread_mutex_unlock(&state->status_mutex);
  return APP_SUCCESS;
}

static StringBuffer *render_cache_frame(Canvas *canvas,
                                        const MediaImage *image,
                                        const ProgramOptions *args,
                                        int64_t *render_us) {
  const int64_t started = args->timings ? av_gettime_relative() : 0;
  StringBuffer *output = render_image(canvas, image, args);
  if (args->timings) {
    *render_us += av_gettime_relative() - started;
  }
  return output;
}

static AppResult render_and_write(AppState *state,
                                  CacheFiles *files,
                                  Canvas *canvas,
                                  const MediaImage *image,
                                  double pts) {
  StringBuffer *output = render_cache_frame(
      canvas, image, state->args, &state->cache_timings.render_us);
  AppResult err = write_frame(state, files, output, pts);
  if (output) {
    string_release(output, true);
  }
  return err;
}

static void select_clip_frame(const ProgramOptions *args, MediaImage *image) {
  if (image->pixels) {
    image->pts = fmax(0.0, image->pts - args->clip_start);
    const double timestamp_tolerance = 0.0000001;
    if (args->clip_duration > 0.0 &&
        image->pts + timestamp_tolerance >= args->clip_duration) {
      release_media_image(image);
      *image = (MediaImage){0};
    }
  }
}

static AppResult
read_next_clip_frame(AppState *state, MediaReader *reader, MediaImage *image) {
  release_media_image(image);
  const int64_t started = state->args->timings ? av_gettime_relative() : 0;
  AppResult err = read_media_image(reader, image);
  if (state->args->timings) {
    state->cache_timings.decode_us += av_gettime_relative() - started;
  }
  if (!err) {
    select_clip_frame(state->args, image);
  }
  return err;
}

static AppResult render_serial(AppState *state,
                               CacheFiles *files,
                               MediaReader *reader,
                               MediaImage *image,
                               Canvas *canvas) {
  log_debug(state->args->debug,
            "Cache render: 1 worker, no queue. Chafa threads: %d.",
            get_render_thread_count());
  AppResult err = APP_SUCCESS;
  double pts = 0.0;
  while (!err && image->pixels && !app_exit_requested(state)) {
    pts = fmax(pts, image->pts);
    err = render_and_write(state, files, canvas, image, pts);
    if (!err) {
      err = read_next_clip_frame(state, reader, image);
    }
  }
  return err;
}

static uint64_t estimate_result_bytes(const ProgramOptions *args) {
  uint64_t cells = (uint64_t)args->width * args->height;
  if (strcmp(args->format_arg, "symbols") == 0) {
    return (cells * K_RENDERED_SYMBOL_BYTES) + K_RENDERED_OVERHEAD;
  }
  uint64_t pixels =
      cells * (uint64_t)args->cell_px_w * (uint64_t)args->cell_px_h;
  uint64_t bytes_per_pixel = strcmp(args->format_arg, "sixels") == 0
                                 ? K_RENDERED_SIXEL_BYTES
                                 : K_RENDERED_BITMAP_BYTES;
  return (pixels * bytes_per_pixel) + K_RENDERED_OVERHEAD;
}

static uint64_t frame_reservation(const CacheQueue *queue,
                                  const MediaImage *image) {
  uint64_t pixels = (uint64_t)image->stride * (uint64_t)image->height;
  uint64_t buffered = image->buffer_bytes;
  return MAX_VALUE(pixels, buffered) + queue->result_reserve;
}

static void *cache_worker(void *data) {
  CacheWorker *worker = data;
  CacheQueue *queue = worker->queue;
  for (;;) {
    pthread_mutex_lock(&queue->mutex);
    while (!queue->closing && queue->unclaimed == 0) {
      pthread_cond_wait(&queue->work_available, &queue->mutex);
    }
    if (queue->closing) {
      pthread_mutex_unlock(&queue->mutex);
      return NULL;
    }
    CacheJob *job = &queue->jobs[queue->next_job];
    queue->next_job = (queue->next_job + 1) % queue->capacity;
    queue->unclaimed--;
    pthread_mutex_unlock(&queue->mutex);

    StringBuffer *output = render_cache_frame(
        worker->canvas, &job->image, queue->args, &worker->render_us);
    release_media_image(&job->image);

    pthread_mutex_lock(&queue->mutex);
    job->output = output;
    job->complete = true;
    pthread_cond_signal(&queue->result_available);
    pthread_mutex_unlock(&queue->mutex);
  }
}

static size_t start_workers(CacheQueue *queue,
                            CacheWorker *workers,
                            size_t count,
                            Canvas *canvas) {
  size_t started = 0;
  while (started < count) {
    CacheWorker *worker = &workers[started];
    worker->queue = queue;
    worker->canvas = canvas_new_similar(canvas);
    if (!worker->canvas) {
      log_debug(queue->args->debug,
                "Could not allocate a Chafa canvas for cache worker %zu",
                started + 1);
      break;
    }
    const int error =
        pthread_create(&worker->thread, NULL, cache_worker, worker);
    if (error != 0) {
      log_debug(queue->args->debug,
                "Could not start cache worker %zu: %s",
                started + 1,
                strerror(error));
      canvas_unref(worker->canvas);
      break;
    }
    started++;
  }
  return started;
}

static void
stop_workers(CacheQueue *queue, CacheWorker *workers, size_t count) {
  pthread_mutex_lock(&queue->mutex);
  queue->closing = true;
  pthread_cond_broadcast(&queue->work_available);
  pthread_mutex_unlock(&queue->mutex);
  for (size_t idx = 0; idx < count; idx++) {
    (void)pthread_join(workers[idx].thread, NULL);
    canvas_unref(workers[idx].canvas);
  }
  for (size_t idx = 0; idx < queue->capacity; idx++) {
    CacheJob *job = &queue->jobs[idx];
    release_media_image(&job->image);
    if (job->output) {
      string_release(job->output, true);
    }
  }
}

static void
submit_job(CacheQueue *queue, MediaImage *image, uint64_t reservation) {
  size_t tail = (queue->oldest + queue->count) % queue->capacity;
  pthread_mutex_lock(&queue->mutex);
  queue->jobs[tail] = (CacheJob){.image = *image, .reservation = reservation};
  queue->unclaimed++;
  pthread_cond_signal(&queue->work_available);
  pthread_mutex_unlock(&queue->mutex);
  queue->count++;
  queue->reserved += reservation;
  queue->peak_reserved = MAX_VALUE(queue->peak_reserved, queue->reserved);
  *image = (MediaImage){0};
}

static bool oldest_ready(CacheQueue *queue) {
  pthread_mutex_lock(&queue->mutex);
  bool complete = queue->jobs[queue->oldest].complete;
  pthread_mutex_unlock(&queue->mutex);
  return complete;
}

static AppResult
write_oldest(CacheQueue *queue, AppState *state, CacheFiles *files) {
  CacheJob *job = &queue->jobs[queue->oldest];
  pthread_mutex_lock(&queue->mutex);
  while (!job->complete) {
    pthread_cond_wait(&queue->result_available, &queue->mutex);
  }
  pthread_mutex_unlock(&queue->mutex);

  AppResult err = APP_SUCCESS;
  if (!app_exit_requested(state)) {
    err = write_frame(state, files, job->output, job->image.pts);
  }
  if (job->output) {
    queue->result_reserve =
        MAX_VALUE(queue->result_reserve, job->output->capacity);
    string_release(job->output, true);
    job->output = NULL;
  }
  queue->reserved -= job->reservation;
  queue->oldest = (queue->oldest + 1) % queue->capacity;
  queue->count--;
  return err;
}

static AppResult make_queue_space(CacheQueue *queue,
                                  AppState *state,
                                  CacheFiles *files,
                                  const MediaImage *image) {
  AppResult err = APP_SUCCESS;
  while (!err && queue->count && !app_exit_requested(state) &&
         (queue->count == queue->capacity ||
          frame_reservation(queue, image) > queue->budget - queue->reserved ||
          oldest_ready(queue))) {
    err = write_oldest(queue, state, files);
  }
  return err;
}

static AppResult render_parallel(CacheQueue *queue,
                                 AppState *state,
                                 CacheFiles *files,
                                 MediaReader *reader,
                                 MediaImage *image,
                                 Canvas *canvas) {
  AppResult err = APP_SUCCESS;
  double pts = 0.0;
  while (!err && image->pixels && !app_exit_requested(state)) {
    err = make_queue_space(queue, state, files, image);
    if (err || app_exit_requested(state)) {
      break;
    }
    pts = fmax(pts, image->pts);
    image->pts = pts;

    uint64_t reservation = frame_reservation(queue, image);
    if (reservation > queue->budget) {
      err = render_and_write(state, files, canvas, image, pts);
    } else {
      err = take_media_image(reader, image);
      if (!err) {
        submit_job(queue, image, reservation);
      }
    }
    if (!err) {
      err = read_next_clip_frame(state, reader, image);
    }
  }

  while (!err && queue->count && !app_exit_requested(state)) {
    err = write_oldest(queue, state, files);
  }
  return err;
}

static AppResult run_workers(AppState *state,
                             CacheFiles *files,
                             MediaReader *reader,
                             MediaImage *image,
                             Canvas *canvas,
                             size_t requested,
                             CacheQueue *queue) {
  CacheWorker *workers = calloc(requested, sizeof(CacheWorker));
  queue->jobs = calloc(queue->capacity, sizeof(CacheJob));
  if (!workers || !queue->jobs) {
    log_debug(state->args->debug,
              "Could not allocate %zu cache workers or %zu queue slots; "
              "rendering serially",
              requested,
              queue->capacity);
    free(queue->jobs);
    free(workers);
    set_render_thread_count(state->args->render_threads);
    return render_serial(state, files, reader, image, canvas);
  }

  pthread_mutex_init(&queue->mutex, NULL);
  pthread_cond_init(&queue->work_available, NULL);
  pthread_cond_init(&queue->result_available, NULL);
  size_t running = start_workers(queue, workers, requested, canvas);
  AppResult err = APP_SUCCESS;
  if (running > 1) {
    log_debug(state->args->debug,
              "Cache render: %zu workers, %zu slots, %u MiB buffer.",
              running,
              queue->capacity,
              state->args->cache_buffer_mib);
    err = render_parallel(queue, state, files, reader, image, canvas);
    log_debug(state->args->debug,
              "Cache queue peak reservation: %" PRIu64 " bytes.",
              queue->peak_reserved);
  }
  stop_workers(queue, workers, running);
  for (size_t index = 0; index < running; ++index) {
    state->cache_timings.render_us += workers[index].render_us;
  }
  pthread_cond_destroy(&queue->result_available);
  pthread_cond_destroy(&queue->work_available);
  pthread_mutex_destroy(&queue->mutex);
  free(queue->jobs);
  free(workers);

  if (running < 2) {
    set_render_thread_count(state->args->render_threads);
    return render_serial(state, files, reader, image, canvas);
  }
  return err;
}

static AppResult render_cache_images(AppState *state,
                                     CacheFiles *files,
                                     MediaReader *reader,
                                     MediaImage *image) {
  const ProgramOptions *args = state->args;
  CacheQueue queue = {.args = args,
                      .budget = (uint64_t)args->cache_buffer_mib * K_MIB,
                      .result_reserve = estimate_result_bytes(args)};
  uint32_t automatic =
      (uint32_t)MIN_VALUE(K_AUTO_WORKERS, renderer_processors());
  uint64_t wanted = args->cache_workers ? args->cache_workers : automatic;
  uint64_t possible = queue.budget / frame_reservation(&queue, image);
  uint32_t requested = (uint32_t)MIN_VALUE(wanted, possible);
  uint64_t slots = (uint64_t)requested * K_SLOTS_PER_WORKER;
  queue.capacity = (uint32_t)MIN_VALUE(slots, possible);

  int serial_threads = args->render_threads;
  if (!args->render_threads_explicit && wanted > 1) {
    serial_threads = (int)MIN_VALUE(wanted, automatic);
  }
  Canvas *canvas = NULL;
  set_render_thread_count(requested > 1 ? 1 : serial_threads);
  AppResult err = configure_canvas(&canvas, args);
  if (err) {
    return err;
  }
  if (requested > 1) {
    err = run_workers(state, files, reader, image, canvas, requested, &queue);
  } else {
    err = render_serial(state, files, reader, image, canvas);
  }
  canvas_unref(canvas);
  return err;
}

AppResult render_frame_cache(AppState *state, CacheFiles *files) {
  MediaReader *reader = NULL;
  const int64_t started = state->args->timings ? av_gettime_relative() : 0;
  AppResult err = open_media_video(state->args, &reader);
  MediaImage image = {0};
  if (!err) {
    err = read_media_at(&reader, &image, state->args->clip_start);
    if (!err) {
      select_clip_frame(state->args, &image);
    }
  }
  if (state->args->timings) {
    state->cache_timings.decode_us += av_gettime_relative() - started;
  }
  if (!err && image.pixels && !app_exit_requested(state)) {
    err = render_cache_images(state, files, reader, &image);
  }
  release_media_image(&image);
  close_media(&reader);
  return err;
}
