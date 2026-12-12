/* SPDX-License-Identifier: Unlicense */

#include "core.h"
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <libavutil/time.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "args.h"
#include "audio.h"
#include "audio_device.h"
#include "cache.h"
#include "cache_render.h"
#include "fetch.h"
#include "media.h"
#include "platform.h"
#include "state.h"
#include "support.h"
#include "system_report.h"
#include "utils.h"
#include "video.h"
#include "video_defs.h"

enum {
  K_CACHE_LOCK_RETRY_US = 10000,
  K_PAUSE_POLL_US = 50000,
  K_CURSOR_POSITION_RESERVE = 32,
  K_SCREEN_BUFFER_SIZE = 2 * 1024 * 1024
};

typedef struct CacheValidationStats {
  struct stat *st_success;
  struct stat *st_data;
  struct stat *st_meta;
} CacheValidationStats;

static void free_cache_paths(CacheFilePaths *paths) {
  free(paths->data_file_path);
  free(paths->meta_file_path);
}

static AppResult build_cache_paths(const char *cache_dir,
                                   CacheFilePaths *paths) {
  paths->data_file_path =
      path_join((PathParts){.base = cache_dir, .component = "frames.dat"});
  paths->meta_file_path =
      path_join((PathParts){.base = cache_dir, .component = "frames.meta"});

  if (!paths->data_file_path || !paths->meta_file_path) {
    report_error(
        APP_ERROR_MEMORY_ALLOCATION,
        "Could not construct the frame data and metadata paths under '%s'",
        0,
        cache_dir);
    free_cache_paths(paths);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  return APP_SUCCESS;
}

static AppResult read_metadata_files(AnimationResources *res,
                                     const CacheFilePaths *paths) {
  res->meta_stream = fopen(paths->meta_file_path, "rb");
  if (!res->meta_stream) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not open cache metadata '%s' for reading",
                 errno,
                 paths->meta_file_path);
    return APP_ERROR_FILE_IO;
  }

  if (fseek(res->meta_stream, 0, SEEK_END) != 0) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not seek to the end of cache metadata '%s'",
                 errno,
                 paths->meta_file_path);
    return APP_ERROR_FILE_IO;
  }

  long file_size = ftell(res->meta_stream);
  if (file_size < 0) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not determine the size of cache metadata '%s'",
                 errno,
                 paths->meta_file_path);
    return APP_ERROR_FILE_IO;
  }

  if (fseek(res->meta_stream, 0, SEEK_SET) != 0) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not rewind cache metadata '%s'",
                 errno,
                 paths->meta_file_path);
    return APP_ERROR_FILE_IO;
  }

  if ((size_t)file_size % sizeof(FrameMetadata) != 0) {
    report_error(APP_ERROR_CACHE_INVALID,
                 "Cache metadata '%s' has %ld bytes, which is "
                 "not a multiple of the %zu-byte frame record",
                 0,
                 paths->meta_file_path,
                 file_size,
                 sizeof(FrameMetadata));
    return APP_ERROR_CACHE_INVALID;
  }

  res->anim_args.num_frames = (size_t)file_size / sizeof(FrameMetadata);

  if (res->anim_args.num_frames == 0) {
    report_error(APP_ERROR_CACHE_INVALID,
                 "Cache metadata '%s' contains no frame records",
                 0,
                 paths->meta_file_path);
    return APP_ERROR_CACHE_INVALID;
  }

  res->anim_args.frames =
      malloc(res->anim_args.num_frames * sizeof(FrameMetadata));
  if (!res->anim_args.frames) {
    report_error(
        APP_ERROR_MEMORY_ALLOCATION,
        "Could not allocate %ld bytes for %zu records from cache metadata '%s'",
        0,
        file_size,
        res->anim_args.num_frames,
        paths->meta_file_path);
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  size_t records = fread(res->anim_args.frames,
                         sizeof(FrameMetadata),
                         res->anim_args.num_frames,
                         res->meta_stream);
  if (records != res->anim_args.num_frames) {
    int reason = ferror(res->meta_stream) ? errno : 0;
    report_error(APP_ERROR_FILE_IO,
                 "Read %zu of %zu frame records from cache metadata '%s'",
                 reason,
                 records,
                 res->anim_args.num_frames,
                 paths->meta_file_path);
    return APP_ERROR_FILE_IO;
  }

  return APP_SUCCESS;
}

static AppResult map_frame_data_file(AnimationResources *res,
                                     const char *data_file_path) {
  res->mapped_file = map_file(data_file_path);

  if (!res->mapped_file) {
    AppResult err = APP_ERROR_MMAP_FAILED;
    report_error(APP_ERROR_MMAP_FAILED,
                 "Could not map cache frame data '%s'",
                 errno,
                 data_file_path);
    return err;
  }

  res->anim_args.data_map = res->mapped_file->bytes;
  res->data_file_size = (off_t)res->mapped_file->length;

  if (res->data_file_size <= 0) {
    unmap_file(res->mapped_file);
    res->mapped_file = NULL;
    report_error(APP_ERROR_CACHE_INVALID,
                 "Cache frame data '%s' has no readable frame bytes",
                 0,
                 data_file_path);
    return APP_ERROR_CACHE_INVALID;
  }

  return APP_SUCCESS;
}

static bool validate_cache_file(const char *path,
                                struct stat *st_out,
                                bool check_non_empty,
                                bool debug) {
  if (stat(path, st_out) != 0) {
    log_debug(debug, "Cannot read cache entry '%s': %s", path, strerror(errno));
    return false;
  }

  if (!S_ISREG(st_out->st_mode) || (check_non_empty && st_out->st_size <= 0)) {
    log_debug(debug,
              "Invalid cache entry '%s': expected a %sregular file",
              path,
              check_non_empty ? "nonempty " : "");
    return false;
  }

  return true;
}

static bool validate_all_cache_files(const char *cache_dir_path,
                                     const CacheValidationStats *stats,
                                     bool debug) {
  struct {
    const char *filename;
    struct stat *st_out;
    bool check_non_empty;
  } validation_rules[] = {
      {.filename = "_SUCCESS",
       .st_out = stats->st_success,
       .check_non_empty = false},
      {.filename = "frames.dat",
       .st_out = stats->st_data,
       .check_non_empty = true},
      {.filename = "frames.meta",
       .st_out = stats->st_meta,
       .check_non_empty = true},
  };

  char *file_path = NULL;

  for (size_t idx = 0;
       idx < sizeof(validation_rules) / sizeof(validation_rules[0]);
       ++idx) {
    file_path = path_join((PathParts){
        .base = cache_dir_path, .component = validation_rules[idx].filename});

    if (!validate_cache_file(file_path,
                             validation_rules[idx].st_out,
                             validation_rules[idx].check_non_empty != false,
                             debug)) {
      free(file_path);
      return false;
    }

    free(file_path);
  }

  return true;
}

static size_t verify_cache_file_integrity(const char *meta_path,
                                          const struct stat *st_data,
                                          const ProgramOptions *args) {
  FILE *meta_fp = fopen(meta_path, "rb");
  if (!meta_fp) {
    log_debug(args->debug,
              "Could not open cache metadata '%s' for validation: %s",
              meta_path,
              strerror(errno));
    return 0;
  }

  size_t count = validate_cache_metadata(meta_fp, (uint64_t)st_data->st_size);
  (void)fclose(meta_fp);
  if (count == 0) {
    int64_t data_bytes = st_data->st_size;
    log_debug(args->debug,
              "Cache metadata '%s' has invalid frame offsets, lengths or "
              "timestamps for %" PRId64 " data bytes",
              meta_path,
              data_bytes);
  }
  return count;
}

static AppResult perform_cache_validation(AppState *state,
                                          const char *cache_dir_path,
                                          const ProgramOptions *args,
                                          const CacheValidationStats *stats,
                                          uint32_t *num_frames_out) {
  if (!validate_all_cache_files(cache_dir_path, stats, args->debug)) {
    return APP_ERROR_CACHE_INVALID;
  }

  char *meta_path = path_join(
      (PathParts){.base = cache_dir_path, .component = "frames.meta"});
  if (!meta_path) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not construct the metadata path for cache '%s'",
                 0,
                 cache_dir_path);
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  size_t frame_count =
      verify_cache_file_integrity(meta_path, stats->st_data, args);
  free(meta_path);

  if (frame_count == 0) {
    return APP_ERROR_CACHE_INVALID;
  }

  if (frame_count > INT_MAX) {
    log_verbose(state,
                args->verbose,
                args->debug,
                "Error: Frame count (%zu) exceeds INT_MAX.",
                frame_count);
    return APP_ERROR_CACHE_INVALID;
  }

  log_verbose(state,
              args->verbose,
              args->debug,
              "Cache is valid with %zu frames.",
              frame_count);
  *num_frames_out = (uint32_t)frame_count;

  return APP_SUCCESS;
}

static AppResult is_cache_valid(AppState *state,
                                const char *cache_dir_path,
                                const ProgramOptions *args,
                                uint32_t *num_frames) {
  *num_frames = 0;
  struct stat success = {0};
  struct stat data = {0};
  struct stat metadata = {0};
  const CacheValidationStats stats = {
      .st_success = &success, .st_data = &data, .st_meta = &metadata};
  return perform_cache_validation(
      state, cache_dir_path, args, &stats, num_frames);
}

static AppResult setup_cache_directory(AppState *state,
                                       const ProgramOptions *args,
                                       struct stat *file_stat) {
  char *base_cache_dir = NULL;
  char *video_filename = NULL;
  char *video_cache_dirname = NULL;

  base_cache_dir = cache_root();

  if (create_directories(base_cache_dir, S_IRWXU) != 0) {
    AppResult err = APP_ERROR_MKDIR_FAILED;
    report_error(
        APP_ERROR_MKDIR_FAILED,
        "Could not create vfetch cache root '%s' (check XDG_CACHE_HOME)",
        errno,
        base_cache_dir);
    free(base_cache_dir);
    return err;
  }

  if (stat(args->filename, file_stat) != 0) {
    AppResult err = APP_ERROR_STAT_FAILED;
    report_error(APP_ERROR_STAT_FAILED,
                 "Could not identify video '%s' for caching",
                 errno,
                 args->filename);
    free(base_cache_dir);
    return err;
  }

  video_filename = path_basename(args->filename);

  video_cache_dirname = format_text("%s_dev%" PRId64 "_ino%" PRId64,
                                    video_filename,
                                    (int64_t)file_stat->st_dev,
                                    (int64_t)file_stat->st_ino);

  state->video_specific_cache_root = path_join(
      (PathParts){.base = base_cache_dir, .component = video_cache_dirname});

  free(base_cache_dir);
  free(video_filename);
  free(video_cache_dirname);

  if (!state->video_specific_cache_root) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not construct the cache path for '%s'",
                 0,
                 args->filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  return APP_SUCCESS;
}

static void build_cache_source_key(const ProgramOptions *args,
                                   const struct stat *file_stat,
                                   CacheKey *key) {
  (void)memset(key, 0, sizeof(CacheKey));
  key->file_size = file_stat->st_size;
  key->file_mtime = file_stat->st_mtime;
  key->file_mtime_ns = modification_nanoseconds(file_stat);
  key->width = args->width;
  key->height = args->height;
  key->cell_px_w = args->cell_px_w;
  key->cell_px_h = args->cell_px_h;
  hash_string_to_bytes(args->format_arg, key->format_md5);
}

static char *cache_key_path(const AppState *state, const CacheKey *key) {
  char *hash = hash_cache_key(key);
  if (!hash) {
    return NULL;
  }
  char *path = path_join(
      (PathParts){.base = state->video_specific_cache_root, .component = hash});
  free(hash);
  return path;
}

static char *effective_cache_path(const AppState *state,
                                  const CacheKey *source,
                                  const ProgramOptions *args) {
  enum { CACHE_VERSION = 5 };
  CacheKey key;
  memcpy(&key, source, sizeof(key));
  key.version_tag = CACHE_VERSION;
  if (strcmp(args->format_arg, "symbols") == 0) {
    /* Symbols use fixed-size glyphs. Fit filters record any pixel geometry
     * they need in the filter chain. */
    key.cell_px_w = 0;
    key.cell_px_h = 0;
  }
  char *settings = video_cache_settings(args);
  hash_string_to_bytes(settings, key.opts_md5);
  free(settings);
  return cache_key_path(state, &key);
}

static char *legacy_cache_path(const AppState *state,
                               const CacheKey *source,
                               const char *optimization) {
  enum { LEGACY_CACHE_VERSION = 4 };
  const ProgramOptions *args = state->args;
  CacheKey key;
  memcpy(&key, source, sizeof(key));
  key.version_tag = LEGACY_CACHE_VERSION;
  key.cell_aspect_ratio = args->cell_aspect_ratio;
  hash_string_to_bytes(args->colors_arg, key.colors_md5);
  hash_string_to_bytes(args->fg_color_arg, key.fg_md5);
  hash_string_to_bytes(args->bg_color_arg, key.bg_md5);
  const char *symbols = map_lookup(args->render_options, "--symbols");
  hash_string_to_bytes(symbols ? symbols : "all", key.symbols_md5);
  char *options =
      serialize_legacy_render_options(args->render_options, optimization);
  hash_string_to_bytes(options, key.opts_md5);
  free(options);
  return cache_key_path(state, &key);
}

static AppResult initialize_pipeline_resources(const ProgramOptions *args,
                                               size_t *total_frames_out) {
  AppResult err = get_video_frame_count(args, total_frames_out);
  if (err) {
    report_error(err,
                 "Could not estimate the frame count for '%s' "
                 "(duration %.3f s, source rate %.3f FPS)",
                 0,
                 args->filename,
                 args->video_duration,
                 args->native_fps);
    return err;
  }

  if (*total_frames_out == 0) {
    report_error(APP_ERROR_AV_STREAM_INFO,
                 "Video '%s' has no frames in the selected range "
                 "(start %.3f s, duration %.3f s)",
                 0,
                 args->filename,
                 args->clip_start,
                 selected_video_duration(args));
    return APP_ERROR_AV_STREAM_INFO;
  }

  return APP_SUCCESS;
}

static AppResult open_cache_files_for_writing(CacheFiles *files,
                                              const char *cache_dir,
                                              char **data_path,
                                              char **meta_path) {
  *data_path =
      path_join((PathParts){.base = cache_dir, .component = "frames.dat"});
  *meta_path =
      path_join((PathParts){.base = cache_dir, .component = "frames.meta"});

  if (!*data_path || !*meta_path) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not construct cache output paths under '%s'",
                 0,
                 cache_dir);
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  files->data_file = fopen(*data_path, "wb");
  if (!files->data_file) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not open frame cache '%s' for writing",
                 errno,
                 *data_path);
    return APP_ERROR_FILE_IO;
  }
  files->meta_file = fopen(*meta_path, "wb");
  if (!files->meta_file) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not open frame metadata '%s' for writing",
                 errno,
                 *meta_path);
    return APP_ERROR_FILE_IO;
  }
  return APP_SUCCESS;
}

static AppResult generate_ascii_cache(AppState *state) {
  char *data_file_path = NULL;
  char *meta_file_path = NULL;
  CacheFiles files = {0};
  AppResult err = open_cache_files_for_writing(
      &files, state->current_args_cache_dir, &data_file_path, &meta_file_path);
  if (!err) {
    err = render_frame_cache(state, &files);
  }

  const int64_t started = state->args->timings ? av_gettime_relative() : 0;
  if (files.data_file && fclose(files.data_file) != 0 && !err) {
    err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not flush and close frame cache '%s'",
                 errno,
                 data_file_path);
  }
  if (files.meta_file && fclose(files.meta_file) != 0 && !err) {
    err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not flush and close frame metadata '%s'",
                 errno,
                 meta_file_path);
  }
  if (state->args->timings) {
    state->cache_timings.write_us += av_gettime_relative() - started;
  }
  free(data_file_path);
  free(meta_file_path);
  return err;
}

static AppResult run_processing_pipeline(AppState *state, size_t total_frames) {
  if (state->args->cache_only) {
    return generate_ascii_cache(state);
  }

  ProgressThreadArgs *progress_args = NULL;
  pthread_t progress_thread_id = {0};
  AppResult err = APP_SUCCESS;

  progress_args = malloc(sizeof(ProgressThreadArgs));
  if (!progress_args) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not allocate arguments for the cache progress thread",
                 0);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  progress_args->state = state;
  progress_args->total_frames = total_frames;
  int thread_result = pthread_create(
      &progress_thread_id, NULL, progress_display_thread_func, progress_args);
  if (thread_result != 0) {
    free(progress_args);
    report_error(APP_ERROR_THREAD_CREATION,
                 "Could not start the cache progress display thread",
                 thread_result);
    return APP_ERROR_THREAD_CREATION;
  }

  err = generate_ascii_cache(state);

  (void)pthread_mutex_lock(&state->status_mutex);
  state->processing_finished = true;
  (void)pthread_mutex_unlock(&state->status_mutex);

  (void)pthread_join(progress_thread_id, NULL);

  return err;
}

static AppResult finalize_cache(const AppState *state) {
  struct stat st_dat = {0};
  AppResult err = APP_SUCCESS;

  char *data_file_path = path_join((PathParts){
      .base = state->current_args_cache_dir, .component = "frames.dat"});
  if (stat(data_file_path, &st_dat) != 0 && state->ascii_frames_completed > 0) {
    err = APP_ERROR_CACHE_INVALID;
    report_error(APP_ERROR_CACHE_INVALID,
                 "Could not verify frame data '%s' after writing %zu frames",
                 errno,
                 data_file_path,
                 state->ascii_frames_completed);
    free(data_file_path);
    return err;
  }
  free(data_file_path);

  char *success_file_path = path_join((PathParts){
      .base = state->current_args_cache_dir, .component = "_SUCCESS"});
  FILE *success_file = fopen(success_file_path, "w");
  if (!success_file) {
    err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not create cache completion marker '%s'",
                 errno,
                 success_file_path);
  } else if (fclose(success_file) != 0) {
    err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not close cache completion marker '%s'",
                 errno,
                 success_file_path);
  }
  free(success_file_path);

  return err;
}

static AppResult handle_cache_regeneration(AppState *state,
                                           ProgramOptions *args) {
  size_t total_frames = 0;

  if (!rm_rf(state->current_args_cache_dir)) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not remove previous cache '%s' before rebuilding it",
                 errno,
                 state->current_args_cache_dir);
    return APP_ERROR_FILE_IO;
  }
  if (create_directories(state->current_args_cache_dir, S_IRWXU) != 0) {
    report_error(APP_ERROR_MKDIR_FAILED,
                 "Could not create the frame cache directory '%s'",
                 errno,
                 state->current_args_cache_dir);
    return APP_ERROR_MKDIR_FAILED;
  }

  AppResult err = initialize_pipeline_resources(args, &total_frames);
  if (err) {
    return err;
  }

  err = run_processing_pipeline(state, total_frames);

  if (app_exit_requested(state)) {
    (void)fputs("\nCaching cancelled. Cleaning up partial cache.\n", stderr);
    if (!rm_rf(state->current_args_cache_dir)) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not remove the cancelled cache '%s'",
                   errno,
                   state->current_args_cache_dir);
    }
    return APP_SUCCESS_EXIT_EARLY;
  }

  size_t completed = state->ascii_frames_completed;
  if (err == APP_SUCCESS && (completed == 0 || completed > INT_MAX)) {
    err = APP_ERROR_AV_STREAM_INFO;
    report_error(
        APP_ERROR_AV_STREAM_INFO,
        "Cache for '%s' contains %zu frames; expected between 1 and %d",
        0,
        args->filename,
        completed,
        INT_MAX);
  }
  if (err != APP_SUCCESS) {
    if (!rm_rf(state->current_args_cache_dir)) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not remove incomplete frame cache '%s'",
                   errno,
                   state->current_args_cache_dir);
    }
    return err;
  }

  args->num_frames = (uint32_t)completed;
  log_verbose(state,
              args->verbose,
              args->debug,
              "Cache finalized with %u frames.",
              args->num_frames);

  return finalize_cache(state);
}

static void release_cache_lock(AppState *state) {
  if (state->cache_lock_fd >= 0) {
    (void)close(state->cache_lock_fd);
    state->cache_lock_fd = -1;
  }
}

static AppResult
acquire_cache_lock(AppState *state, const char *cache_dir, int *descriptor) {
  char *path = format_text("%s%s", cache_dir, ".lock");
  *descriptor = open_cache_lock(path);
  if (*descriptor < 0) {
    AppResult err = APP_ERROR_FILE_IO;
    report_error(
        APP_ERROR_FILE_IO, "Could not open cache lock '%s'", errno, path);
    free(path);
    return err;
  }
  free(path);

  struct flock lock = {.l_type = F_WRLCK, .l_whence = SEEK_SET};
  while (!app_exit_requested(state)) {
    if (fcntl(*descriptor, F_SETLK, &lock) == 0) {
      return APP_SUCCESS;
    }
    if (errno != EAGAIN && errno != EACCES && errno != EINTR) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not acquire the lock for cache '%s'",
                   errno,
                   cache_dir);
      return APP_ERROR_FILE_IO;
    }
    sleep_us(K_CACHE_LOCK_RETRY_US);
  }
  return APP_SUCCESS_EXIT_EARLY;
}

static AppResult recover_cache_backup(const char *current) {
  char *previous = format_text("%s.previous", current);
  struct stat info = {0};
  bool recovered = false;
  if (lstat(previous, &info) != 0) {
    recovered = errno == ENOENT;
  } else if (lstat(current, &info) == 0) {
    recovered = rm_rf(previous);
  } else if (errno == ENOENT) {
    recovered = rename(previous, current) == 0;
  }
  if (!recovered) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not recover the previous cache '%s'",
                 errno,
                 previous);
  }
  free(previous);
  return recovered ? APP_SUCCESS : APP_ERROR_FILE_IO;
}

static AppResult publish_frame_cache(const AppState *state,
                                     const char *pending) {
  const char *current = state->current_args_cache_dir;
  char *previous = format_text("%s.previous", current);
  const bool saved = rename(current, previous) == 0;
  AppResult err = APP_SUCCESS;
  if (!saved && errno != ENOENT) {
    err = APP_ERROR_FILE_IO;
    report_error(err, "Could not save the previous cache '%s'", errno, current);
  } else if (rename(pending, current) != 0) {
    err = APP_ERROR_FILE_IO;
    report_error(err, "Could not publish the frame cache '%s'", errno, current);
  }
  free(previous);
  if (saved) {
    /* Restore the old cache if publication failed, or remove it on success. */
    AppResult recovery = recover_cache_backup(current);
    if (!err) {
      err = recovery;
    }
  }
  return err;
}

static AppResult adopt_legacy_cache(AppState *state,
                                    const CacheKey *source,
                                    const char *optimization,
                                    uint32_t *frames) {
  char *legacy = legacy_cache_path(state, source, optimization);
  if (!legacy) {
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  struct stat info = {0};
  if (lstat(legacy, &info) != 0 || !S_ISDIR(info.st_mode)) {
    free(legacy);
    return APP_ERROR_CACHE_INVALID;
  }

  /* The current key is already locked. Lock the old key as well before
   * validating or moving its directory. */
  int descriptor = -1;
  AppResult err = acquire_cache_lock(state, legacy, &descriptor);
  if (!err) {
    err = recover_cache_backup(legacy);
  }
  if (!err) {
    err = is_cache_valid(state, legacy, state->args, frames);
  }
  if (!err) {
    err = publish_frame_cache(state, legacy);
  }
  if (descriptor >= 0) {
    (void)close(descriptor);
  }
  free(legacy);
  return err;
}

static AppResult
reuse_legacy_cache(AppState *state, const CacheKey *source, uint32_t *frames) {
  const ProgramOptions *args = state->args;
  const char *optimization = map_lookup(args->render_options, "--optimize");
  AppResult err = adopt_legacy_cache(state, source, optimization, frames);
  if (err != APP_ERROR_CACHE_INVALID) {
    return err;
  }

  /* Version 4 stored the raw optimization string even when it did not
   * affect the render. Probe common equivalent older invocations. */
  if (strcmp(args->format_arg, "symbols") == 0) {
    if (!optimization || strcmp(optimization, "all") == 0) {
      return adopt_legacy_cache(
          state, source, optimization ? NULL : "all", frames);
    }
    return err;
  }
  const char *variants[] = {NULL, "all", "none"};
  for (size_t index = 0; index < sizeof(variants) / sizeof(variants[0]);
       ++index) {
    const char *variant = variants[index];
    if (variant == optimization ||
        (variant && optimization && strcmp(variant, optimization) == 0)) {
      continue;
    }
    err = adopt_legacy_cache(state, source, variant, frames);
    if (err != APP_ERROR_CACHE_INVALID) {
      break;
    }
  }
  return err;
}

static AppResult rebuild_frame_cache(AppState *state, ProgramOptions *args) {
  char *current = state->current_args_cache_dir;
  char *pending = format_text("%s.building", current);
  state->current_args_cache_dir = pending;
  AppResult err = handle_cache_regeneration(state, args);
  state->current_args_cache_dir = current;
  if (!err && !app_exit_requested(state)) {
    err = publish_frame_cache(state, pending);
  }
  if (!rm_rf(pending)) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not remove the staged frame cache '%s'",
                 errno,
                 pending);
    if (!err) {
      err = APP_ERROR_FILE_IO;
    }
  }
  free(pending);
  return err;
}

static void report_cache_timings(const AppState *state,
                                 const char *cache_result,
                                 int64_t started) {
  if (!state->args->timings) {
    return;
  }
  const CacheTimings *timings = &state->cache_timings;
  const double per_second = (double)MICROSECONDS_PER_SECOND;
  (void)fprintf(stderr,
                "Timings (seconds): cache=%s total=%.6f decode=%.6f "
                "render=%.6f write=%.6f\n",
                cache_result,
                (double)(av_gettime_relative() - started) / per_second,
                (double)timings->decode_us / per_second,
                (double)timings->render_us / per_second,
                (double)timings->write_us / per_second);
}

static AppResult prepare_animation_assets(AppState *state,
                                          ProgramOptions *args) {
  const int64_t started = args->timings ? av_gettime_relative() : 0;
  struct stat file_stat = {0};
  AppResult err = setup_cache_directory(state, args, &file_stat);
  if (err != APP_SUCCESS) {
    return err;
  }
  CacheKey source;
  build_cache_source_key(args, &file_stat, &source);
  state->current_args_cache_dir = effective_cache_path(state, &source, args);
  if (!state->current_args_cache_dir) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not construct the frame cache key for '%s'",
                 0,
                 args->filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  if (create_directories(state->video_specific_cache_root, S_IRWXU) != 0) {
    err = APP_ERROR_MKDIR_FAILED;
    report_error(APP_ERROR_MKDIR_FAILED,
                 "Could not create cache directory '%s' for '%s'",
                 errno,
                 state->video_specific_cache_root,
                 args->filename);
    return err;
  }
  err = acquire_cache_lock(
      state, state->current_args_cache_dir, &state->cache_lock_fd);
  if (err != APP_SUCCESS) {
    return err;
  }
  err = recover_cache_backup(state->current_args_cache_dir);
  if (err) {
    return err;
  }
  if (args->rebuild_cache) {
    log_verbose(
        state, args->verbose, args->debug, "Rebuilding requested frame cache.");
    err = rebuild_frame_cache(state, args);
    if (!err && !app_exit_requested(state)) {
      report_cache_timings(state, "rebuild", started);
    }
    return err;
  }

  uint32_t num_frames_from_cache = 0;
  err = is_cache_valid(
      state, state->current_args_cache_dir, args, &num_frames_from_cache);
  if (err == APP_ERROR_CACHE_INVALID) {
    err = reuse_legacy_cache(state, &source, &num_frames_from_cache);
  }
  if (err == APP_SUCCESS) {
    args->num_frames = num_frames_from_cache;
    log_verbose(state,
                args->verbose,
                args->debug,
                "Loaded settings from a valid and integral cache.");
    report_cache_timings(state, "hit", started);
    return APP_SUCCESS;
  }
  if (err != APP_ERROR_CACHE_INVALID) {
    return err;
  }

  log_verbose(state,
              args->verbose,
              args->debug,
              "Cache invalid or not found, re-rendering.");

  err = handle_cache_regeneration(state, args);
  if (!err) {
    report_cache_timings(state, "miss", started);
  }
  return err;
}

static void cleanup_animation_resources(AnimationResources *res) {
  if (res->mapped_file) {
    unmap_file(res->mapped_file);
    res->mapped_file = NULL;
    res->anim_args.data_map = NULL;
  }

  if (res->meta_stream) {
    (void)fclose(res->meta_stream);
    res->meta_stream = NULL;
  }

  free(res->anim_args.frames);
  res->anim_args.frames = NULL;

  free(res->anim_args.screen_buffer);
  res->anim_args.screen_buffer = NULL;
}

static AppResult load_animation_data(const char *cache_dir,
                                     AnimationResources *res) {
  CacheFilePaths paths = {0};
  AppResult err = APP_SUCCESS;

  if (build_cache_paths(cache_dir, &paths) != APP_SUCCESS) {
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  err = read_metadata_files(res, &paths);
  if (err == APP_SUCCESS) {
    err = map_frame_data_file(res, paths.data_file_path);
  }

  free_cache_paths(&paths);
  return err;
}

static AppResult handle_animation_events(AppState *state,
                                         size_t *last_displayed_idx_ptr) {
  if (state->audio_state.device != NULL &&
      audio_device_failed(state->audio_state.device)) {
    report_error(APP_ERROR_AUDIO_DEVICE,
                 "%s audio output stopped accepting playback samples",
                 0,
                 audio_device_name(state->audio_state.device));
    return APP_ERROR_AUDIO_DEVICE;
  }

  const char k_clear_command[] = "\x1b[H\x1b[2J\x1b[3J";

  (void)pthread_mutex_lock(&state->status_mutex);
  const bool resized = state->terminal_resized;
  state->terminal_resized = false;
  (void)pthread_mutex_unlock(&state->status_mutex);
  if (resized) {
    if (write(STDOUT_FILENO, k_clear_command, sizeof(k_clear_command) - 1) <
        0) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not clear standard output for a terminal resize",
                   errno);
      return APP_ERROR_FILE_IO;
    }

    *last_displayed_idx_ptr = (size_t)-1;
  }

  (void)pthread_mutex_lock(&state->fetch_mutex);
  const bool fetch_updated = state->fetch_updated;
  state->fetch_updated = false;
  (void)pthread_mutex_unlock(&state->fetch_mutex);
  if (fetch_updated) {
    *last_displayed_idx_ptr = (size_t)-1;
  }

  return APP_SUCCESS;
}

typedef enum PlaybackCommand {
  PLAYBACK_NONE,
  PLAYBACK_QUIT,
  PLAYBACK_PAUSE,
  PLAYBACK_BACK,
  PLAYBACK_FORWARD,
  PLAYBACK_INPUT_FAILED
} PlaybackCommand;

typedef enum InputEscape { INPUT_PLAIN, INPUT_ESC, INPUT_CSI } InputEscape;

static PlaybackCommand input_command(char input, InputEscape *escape) {
  if (input == '\x1b') {
    *escape = INPUT_ESC;
    return PLAYBACK_NONE;
  }
  if (*escape == INPUT_ESC) {
    *escape = input == '[' || input == 'O' ? INPUT_CSI : INPUT_PLAIN;
    return PLAYBACK_NONE;
  }
  if (*escape == INPUT_CSI) {
    if (input >= '@' && input <= '~') {
      *escape = INPUT_PLAIN;
      if (input == 'D') {
        return PLAYBACK_BACK;
      }
      if (input == 'C') {
        return PLAYBACK_FORWARD;
      }
    }
    return PLAYBACK_NONE;
  }
  if (input == 'q' || input == 'Q') {
    return PLAYBACK_QUIT;
  }
  if (input == 'p' || input == 'P') {
    return PLAYBACK_PAUSE;
  }
  return PLAYBACK_NONE;
}

static PlaybackCommand poll_playback(long delay_us, InputEscape *escape) {
  if (!isatty(STDIN_FILENO)) {
    sleep_us((uint64_t)delay_us);
    return PLAYBACK_NONE;
  }
  for (;;) {
    fd_set descriptors;
    FD_ZERO(&descriptors);
    FD_SET(STDIN_FILENO, &descriptors);
    struct timeval interval = {.tv_sec = delay_us / MICROSECONDS_PER_SECOND,
                               .tv_usec = delay_us % MICROSECONDS_PER_SECOND};
    int ready = select(STDIN_FILENO + 1, &descriptors, NULL, NULL, &interval);
    if (ready < 0 && errno != EINTR) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not wait for keyboard input during playback",
                   errno);
      return PLAYBACK_INPUT_FAILED;
    }
    if (ready <= 0) {
      return PLAYBACK_NONE;
    }
    char input = 0;
    ssize_t count = read(STDIN_FILENO, &input, 1);
    if (count < 0 && errno != EINTR) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not read a playback key from standard input",
                   errno);
      return PLAYBACK_INPUT_FAILED;
    }
    if (count != 1) {
      return count < 0 && errno == EINTR ? PLAYBACK_NONE : PLAYBACK_QUIT;
    }
    PlaybackCommand command = input_command(input, escape);
    if (command != PLAYBACK_NONE || *escape == INPUT_PLAIN) {
      return command;
    }
    delay_us = 0;
  }
}

static double frame_display_clock(double media_clock,
                                  const ProgramOptions *args) {
  if (args->fps >= args->native_fps) {
    return media_clock;
  }
  return floor(media_clock * args->fps) / args->fps;
}

typedef struct FrameText {
  const char *data;
  size_t remaining;
} FrameText;

static FrameText take_frame_line(FrameText *text) {
  const char *newline = memchr(text->data, '\n', text->remaining);
  size_t length = newline ? (size_t)(newline - text->data) : text->remaining;
  FrameText line = {.data = text->data, .remaining = length};
  size_t consumed = length + (newline ? 1U : 0U);
  text->data += consumed;
  text->remaining -= consumed;
  return line;
}

static void append_frame_text(VideoAnimationArgs *animation,
                              size_t *len,
                              const FrameMetadata *current,
                              size_t last_frame,
                              const ProgramOptions *args,
                              const Rect *origin) {
  FrameText next = {.data = animation->data_map + current->offset,
                    .remaining = current->length};
  const char *optimize = map_lookup(args->render_options, "--optimize");
  if (!optimize || last_frame >= animation->num_frames ||
      strcmp(args->format_arg, "symbols") != 0 ||
      (strcmp(optimize, "all") != 0 && !strstr(optimize, "skip-cells"))) {
    append_block_to_buffer(animation->screen_buffer,
                           animation->screen_buffer_size,
                           len,
                           origin->start_x,
                           origin->start_y,
                           next.data,
                           next.remaining);
    return;
  }

  const FrameMetadata *last = &animation->frames[last_frame];
  FrameText previous = {.data = animation->data_map + last->offset,
                        .remaining = last->length};
  uint32_t row = origin->start_y;
  while (next.remaining > 0) {
    FrameText next_line = take_frame_line(&next);
    FrameText previous_line = take_frame_line(&previous);
    if (next_line.remaining != previous_line.remaining ||
        memcmp(next_line.data, previous_line.data, next_line.remaining) != 0) {
      append_block_to_buffer(animation->screen_buffer,
                             animation->screen_buffer_size,
                             len,
                             origin->start_x,
                             row,
                             next_line.data,
                             next_line.remaining);
    }
    row++;
  }
}

static AppResult render_frame(size_t frame_idx,
                              size_t *last_displayed_idx_ptr,
                              VideoAnimationArgs *anim_args,
                              AppState *state,
                              const ProgramOptions *args) {
  const char ansi_hide_cursor[] = "\x1b[?25l";
  size_t final_len = 0;

  if (anim_args->num_frames == 0 || frame_idx >= anim_args->num_frames) {
    report_error(APP_ERROR_INVALID_ARGUMENT,
                 "Cannot display frame index %zu from a cache with %zu frames",
                 0,
                 frame_idx,
                 anim_args->num_frames);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (frame_idx == *last_displayed_idx_ptr) {
    return APP_SUCCESS;
  }

  FrameMetadata current_frame = anim_args->frames[frame_idx];
  uint64_t data_size = (uint64_t)anim_args->data_file_size;
  if (current_frame.offset > data_size ||
      current_frame.length > data_size - current_frame.offset) {
    report_error(APP_ERROR_CACHE_INVALID,
                 "Frame %zu in cache '%s' references offset %" PRIu64
                 " and length %" PRIu64 " outside %" PRIu64 " bytes",
                 0,
                 frame_idx,
                 state->current_args_cache_dir,
                 current_frame.offset,
                 current_frame.length,
                 data_size);
    return APP_ERROR_CACHE_INVALID;
  }

  const size_t buffer_reserve =
      ((size_t)args->height * K_CURSOR_POSITION_RESERVE) + K_SCREEN_BUFFER_SIZE;
  if (current_frame.length > SIZE_MAX - buffer_reserve) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Frame %zu is too large to fit in the terminal output buffer",
                 0,
                 frame_idx);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  size_t buffer_needed = current_frame.length + buffer_reserve;
  if (buffer_needed > anim_args->screen_buffer_size) {
    char *larger_buffer = realloc(anim_args->screen_buffer, buffer_needed);
    if (!larger_buffer) {
      report_error(APP_ERROR_MEMORY_ALLOCATION,
                   "Could not allocate %zu bytes to display frame %zu",
                   0,
                   buffer_needed,
                   frame_idx);
      return APP_ERROR_MEMORY_ALLOCATION;
    }
    anim_args->screen_buffer = larger_buffer;
    anim_args->screen_buffer_size = buffer_needed;
  }

  FetchPanel panel = make_fetch_panel(state, args);
  bool reflow = anim_args->have_video_position &&
                (anim_args->video_x != panel.video.start_x ||
                 anim_args->video_y != panel.video.start_y);
  anim_args->video_x = panel.video.start_x;
  anim_args->video_y = panel.video.start_y;
  anim_args->have_video_position = true;

  const char *frame_prefix = reflow ? "\x1b[H\x1b[2J" : "\x1b[H";
  int written = snprintf(anim_args->screen_buffer,
                         anim_args->screen_buffer_size,
                         "%s",
                         frame_prefix);
  if (written > 0) {
    final_len = (size_t)written;
  }

  append_frame_text(anim_args,
                    &final_len,
                    &current_frame,
                    reflow ? (size_t)-1 : *last_displayed_idx_ptr,
                    args,
                    &panel.video);
  render_fetch_panel(anim_args->screen_buffer,
                     anim_args->screen_buffer_size,
                     &final_len,
                     &panel);
  free(panel.text);

  (void)memcpy(anim_args->screen_buffer + final_len,
               ansi_hide_cursor,
               sizeof(ansi_hide_cursor) - 1);
  final_len += sizeof(ansi_hide_cursor) - 1;

  (void)pthread_mutex_lock(&state->stdout_mutex);
  size_t offset = 0;
  while (offset < final_len) {
    ssize_t written_count = write(
        STDOUT_FILENO, anim_args->screen_buffer + offset, final_len - offset);
    if (written_count < 0 && errno == EINTR) {
      continue;
    }
    if (written_count <= 0) {
      int reason = written_count < 0 ? errno : 0;
      (void)pthread_mutex_unlock(&state->stdout_mutex);
      report_error(APP_ERROR_FILE_IO,
                   "Could not finish writing %s frame %zu to "
                   "standard output (%zu of %zu bytes written)",
                   reason,
                   args->format_arg,
                   frame_idx,
                   offset,
                   final_len);
      return APP_ERROR_FILE_IO;
    }
    offset += (size_t)written_count;
  }
  (void)pthread_mutex_unlock(&state->stdout_mutex);

  *last_displayed_idx_ptr = frame_idx;
  return APP_SUCCESS;
}

static long next_animation_delay(const ProgramOptions *args,
                                 double remaining_seconds) {
  long refresh_delay = MICROSECONDS_PER_SECOND / args->refresh_rate;
  double remaining_us =
      ceil(remaining_seconds * (double)MICROSECONDS_PER_SECOND);
  return remaining_us < (double)refresh_delay ? (long)remaining_us
                                              : refresh_delay;
}

static size_t frame_index_at(const VideoAnimationArgs *animation,
                             double seconds) {
  size_t first = 0;
  size_t end = animation->num_frames;
  while (first < end) {
    size_t midpoint = first + ((end - first) / 2);
    if (animation->frames[midpoint].pts <= seconds) {
      first = midpoint + 1;
    } else {
      end = midpoint;
    }
  }
  return first ? first - 1 : 0;
}

static double animation_duration(const VideoAnimationArgs *anim_args,
                                 const ProgramOptions *args) {
  if (anim_args->num_frames == 0) {
    return 0.0;
  }
  if (args->clip_duration > 0.0 || args->clip_start > 0.0) {
    double duration = selected_video_duration(args);
    if (duration > 0.0) {
      return duration;
    }
  }
  return anim_args->frames[anim_args->num_frames - 1].pts +
         (1.0 / args->native_fps);
}

static double calculate_media_clock_for_sync(AppState *state) {
  enum { K_MAX_SYNC_DRIFT_SECONDS = 2 };
  const double sample_rate = (double)state->audio_state.device_sample_rate;
  const double audio_latency = state->audio_state.output_latency_seconds;

  (void)pthread_mutex_lock(&state->status_mutex);
  const uint64_t frames_consumed = state->audio_state.frames_consumed;
  (void)pthread_mutex_unlock(&state->status_mutex);
  double consumption_clock =
      (sample_rate > 0) ? (double)frames_consumed / sample_rate : 0.0;

  int64_t current_wall_time = av_gettime_relative();

  if (state->media_sync_start_time == 0) {
    state->media_sync_start_time =
        current_wall_time - (int64_t)((consumption_clock - audio_latency) *
                                      (double)MICROSECONDS_PER_SECOND);
  }

  double wall_clock =
      (double)(current_wall_time - state->media_sync_start_time) /
      (double)MICROSECONDS_PER_SECOND;

  double max_allowed = consumption_clock;
  double min_allowed = consumption_clock - (double)K_MAX_SYNC_DRIFT_SECONDS;
  if (min_allowed < 0.0) {
    min_allowed = 0.0;
  }

  if (wall_clock > max_allowed) {
    wall_clock = max_allowed;
    state->media_sync_start_time =
        current_wall_time -
        (int64_t)(wall_clock * (double)MICROSECONDS_PER_SECOND);
  } else if (wall_clock < min_allowed) {
    wall_clock = min_allowed;
    state->media_sync_start_time =
        current_wall_time -
        (int64_t)(wall_clock * (double)MICROSECONDS_PER_SECOND);
  }

  return wall_clock;
}

typedef struct PlaybackCursor {
  PlaybackPosition anchor;
  int64_t epoch;
  InputEscape escape;
} PlaybackCursor;

static AppResult reset_playback(AppState *state, PlaybackCursor *cursor) {
  if (state->audio_state.device != NULL) {
    AppResult err = position_audio(state, &cursor->anchor);
    if (err) {
      return err;
    }
  }
  cursor->epoch = av_gettime_relative();
  return APP_SUCCESS;
}

static double playback_seconds(AppState *state, const PlaybackCursor *cursor) {
  if (!cursor->anchor.playing) {
    return cursor->anchor.seconds;
  }
  bool use_audio_clock =
      state->audio_state.device != NULL && !state->args->no_audio_sync;
  double elapsed = use_audio_clock
                       ? calculate_media_clock_for_sync(state)
                       : (double)(av_gettime_relative() - cursor->epoch) /
                             (double)MICROSECONDS_PER_SECOND;
  double delta = elapsed * (double)state->args->playback_speed;
  return cursor->anchor.reverse ? cursor->anchor.seconds - delta
                                : cursor->anchor.seconds + delta;
}

static AppResult handle_playback_command(PlaybackCommand command,
                                         AppState *state,
                                         PlaybackCursor *cursor,
                                         double duration) {
  const double seek_seconds = 5.0;
  if (command == PLAYBACK_INPUT_FAILED) {
    return APP_ERROR_FILE_IO;
  }
  if (command == PLAYBACK_NONE) {
    return APP_SUCCESS;
  }
  if (command == PLAYBACK_QUIT) {
    request_app_exit(state);
    return APP_SUCCESS;
  }

  double seconds = playback_seconds(state, cursor);
  switch (command) {
    case PLAYBACK_BACK:
      seconds -= seek_seconds;
      break;
    case PLAYBACK_FORWARD:
      seconds += seek_seconds;
      break;
    case PLAYBACK_PAUSE:
      cursor->anchor.playing = !cursor->anchor.playing;
      break;
    case PLAYBACK_NONE:
    case PLAYBACK_QUIT:
    case PLAYBACK_INPUT_FAILED:
    default:
      break;
  }
  cursor->anchor.seconds = fmax(0.0, fmin(seconds, duration));
  return reset_playback(state, cursor);
}

static AppResult run_playback(VideoAnimationArgs *animation,
                              AppState *state,
                              const ProgramOptions *args) {
  const char clear_screen[] = "\x1b[H\x1b[2J\x1b[3J";
  if (animation->num_frames == 0) {
    return APP_SUCCESS;
  }
  if (write(STDOUT_FILENO, clear_screen, sizeof(clear_screen) - 1) < 0) {
    report_error(APP_ERROR_FILE_IO,
                 "Could not clear standard output before playback",
                 errno);
    return APP_ERROR_FILE_IO;
  }

  double duration = animation_duration(animation, args);
  PlaybackCursor cursor = {.anchor = {.seconds = args->reverse ? duration : 0.0,
                                      .reverse = args->reverse,
                                      .playing = true}};
  AppResult err = reset_playback(state, &cursor);
  size_t displayed = (size_t)-1;
  while (!err && !app_exit_requested(state)) {
    err = handle_animation_events(state, &displayed);
    if (err) {
      break;
    }

    double position =
        fmax(0.0, fmin(playback_seconds(state, &cursor), duration));
    double remaining = cursor.anchor.reverse ? position : duration - position;
    double frame_at = frame_display_clock(position, args);
    if (position >= duration) {
      frame_at = duration;
    }
    err = render_frame(frame_index_at(animation, frame_at),
                       &displayed,
                       animation,
                       state,
                       args);
    if (err) {
      break;
    }

    if (cursor.anchor.playing && remaining <= 0.0) {
      if (!args->loop) {
        break;
      }
      cursor.anchor.reverse = cursor.anchor.reverse != args->ping_pong;
      cursor.anchor.seconds = cursor.anchor.reverse ? duration : 0.0;
      err = reset_playback(state, &cursor);
      continue;
    }

    long delay = cursor.anchor.playing
                     ? next_animation_delay(
                           args, remaining / (double)args->playback_speed)
                     : K_PAUSE_POLL_US;
    PlaybackCommand command = poll_playback(delay, &cursor.escape);
    err = handle_playback_command(command, state, &cursor, duration);
  }
  return err;
}

static AppResult run_animation_extract_audio(AppState *state,
                                             const ProgramOptions *args,
                                             VideoAnimationArgs *anim_args) {
  AppResult err = APP_SUCCESS;

  const char *audio_source =
      args->audio_filename ? args->audio_filename : args->filename;
  err = initialize_audio(
      state, audio_source, animation_duration(anim_args, args));

  if (err) {
    bool was_interrupted = app_exit_requested(state);

    if (was_interrupted) {
      shutdown_audio(state);
      return APP_SUCCESS;
    }

    return err;
  }
  err = run_playback(anim_args, state, args);

  shutdown_audio(state);
  return err;
}

static AppResult select_and_run_animation(AppState *state,
                                          const ProgramOptions *args,
                                          VideoAnimationArgs *anim_args) {
  if (args->audio) {
    return run_animation_extract_audio(state, args, anim_args);
  }
  return run_playback(anim_args, state, args);
}

static AppResult run_animation_loop(AppState *state,
                                    const ProgramOptions *args) {
  state->animation_has_started = true;

  AnimationResources res = {0};
  res.mapped_file = NULL;

  AppResult err = load_animation_data(state->current_args_cache_dir, &res);
  release_cache_lock(state);
  if (err) {
    cleanup_animation_resources(&res);
    return err;
  }

  res.anim_args.data_file_size = res.data_file_size;
  res.anim_args.screen_buffer_size = K_SCREEN_BUFFER_SIZE;
  res.anim_args.screen_buffer = malloc(res.anim_args.screen_buffer_size);
  if (!res.anim_args.screen_buffer) {
    err = APP_ERROR_MEMORY_ALLOCATION;
    report_error(
        APP_ERROR_MEMORY_ALLOCATION,
        "Could not allocate the initial %zu-byte terminal output buffer",
        0,
        res.anim_args.screen_buffer_size);
    cleanup_animation_resources(&res);
    return err;
  }

  err = select_and_run_animation(state, args, &res.anim_args);

  cleanup_animation_resources(&res);

  return err;
}

static AppResult check_input_file(const char *kind, const char *path) {
  struct stat file_stat = {0};
  if (stat(path, &file_stat) != 0) {
    report_error(APP_ERROR_VIDEO_OPEN_FAILED,
                 "Could not access %s input '%s'",
                 errno,
                 kind,
                 path);
    return APP_ERROR_VIDEO_OPEN_FAILED;
  }
  if (!S_ISREG(file_stat.st_mode)) {
    report_error(APP_ERROR_VIDEO_OPEN_FAILED,
                 "%s input '%s' must be a local regular file",
                 0,
                 kind,
                 path);
    return APP_ERROR_VIDEO_OPEN_FAILED;
  }
  return APP_SUCCESS;
}

static AppResult initialize_paths_and_geometry(ProgramOptions *args) {

  char *abs_path = absolute_path(args->filename);
  if (abs_path == NULL) {
    report_error(APP_ERROR_PATH_FAILED,
                 "Could not resolve the path for input video '%s'",
                 0,
                 args->filename);
    return APP_ERROR_PATH_FAILED;
  }
  free(args->filename);
  args->filename = abs_path;

  AppResult err = check_input_file("video", args->filename);
  if (err) {
    return err;
  }

  bool video_only = args->cache_only || args->frame_at || args->detect_crop ||
                    args->preview_crop;
  if (!video_only && args->audio_filename) {
    err = check_input_file("audio", args->audio_filename);
    if (err) {
      return err;
    }
  }

  err = resolve_geometry(args);
  if (err) {
    return err;
  }

  if (args->video_duration > 0.0 && args->clip_start >= args->video_duration) {
    report_error(APP_ERROR_INVALID_ARGUMENT,
                 "--start %.3f s is outside '%s' (video duration %.3f s)",
                 0,
                 args->clip_start,
                 args->filename,
                 args->video_duration);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  return APP_SUCCESS;
}

static AppResult run_crop_command(ProgramOptions *args) {
  AppResult err = initialize_paths_and_geometry(args);
  if (err) {
    return err;
  }
  if (args->preview_crop || args->frame_at) {
    return preview_video_frame(args);
  }
  CropRect crop = {0};
  err = detect_media_crop(args, &crop);
  if (err) {
    return err;
  }
  if (printf("--crop %d:%d:%d:%d\n",
             crop.width,
             crop.height,
             crop.left,
             crop.top) < 0 ||
      fflush(stdout) != 0) {
    report_error(
        APP_ERROR_FILE_IO,
        "Could not write the detected crop for '%s' to standard output",
        errno,
        args->filename);
    return APP_ERROR_FILE_IO;
  }
  return APP_SUCCESS;
}

static AppResult initialize_app_state(AppState *state) {
  int result = pthread_mutex_init(&state->fetch_mutex, NULL);
  if (result != 0) {
    report_error(APP_ERROR_MUTEX_INIT,
                 "Could not initialize the system information lock",
                 result);
    return APP_ERROR_MUTEX_INIT;
  }
  result = pthread_mutex_init(&state->stdout_mutex, NULL);
  if (result != 0) {
    (void)pthread_mutex_destroy(&state->fetch_mutex);
    report_error(APP_ERROR_MUTEX_INIT,
                 "Could not initialize the terminal output lock",
                 result);
    return APP_ERROR_MUTEX_INIT;
  }
  result = pthread_mutex_init(&state->status_mutex, NULL);
  if (result != 0) {
    (void)pthread_mutex_destroy(&state->stdout_mutex);
    (void)pthread_mutex_destroy(&state->fetch_mutex);
    report_error(APP_ERROR_MUTEX_INIT,
                 "Could not initialize the playback state lock",
                 result);
    return APP_ERROR_MUTEX_INIT;
  }
  state->mutexes_initialized = true;

  return APP_SUCCESS;
}

static const int PLAYBACK_SIGNALS[] = {
    SIGINT,
    SIGTERM,
#ifdef SIGWINCH
    SIGWINCH,
#endif /* SIGWINCH */
};

static void playback_signal_handler(int signum) {
  (void)signum;
}

static int block_playback_signals(AppState *state) {
  (void)sigemptyset(&state->playback_signals);
  for (size_t index = 0U;
       index < sizeof(PLAYBACK_SIGNALS) / sizeof(PLAYBACK_SIGNALS[0]);
       ++index) {
    (void)sigaddset(&state->playback_signals, PLAYBACK_SIGNALS[index]);
  }

  /* Workers inherit the mask. The monitor accepts signals with sigwait(). */
  const int result = pthread_sigmask(
      SIG_BLOCK, &state->playback_signals, &state->original_signal_mask);
  if (result != 0) {
    return result;
  }
  state->signal_mask_saved = true;

  /* Keep signals pending even when their default disposition is to ignore. */
  struct sigaction action = {0};
  (void)sigemptyset(&action.sa_mask);
  action.sa_handler = playback_signal_handler;
  for (size_t index = 0U;
       index < sizeof(PLAYBACK_SIGNALS) / sizeof(PLAYBACK_SIGNALS[0]);
       ++index) {
    if (sigaction(PLAYBACK_SIGNALS[index],
                  &action,
                  &state->original_signal_actions[index]) != 0) {
      return errno;
    }
    ++state->signal_handlers_installed;
  }
  return 0;
}

static void *signal_monitor_thread_func(void *arg) {
  AppState *state = arg;
  for (;;) {
    int signum = 0;
    const int result = sigwait(&state->playback_signals, &signum);
    if (result != 0) {
      report_error(APP_ERROR_THREAD_CREATION,
                   "Could not wait for playback signals",
                   result);
      break;
    }
    (void)pthread_mutex_lock(&state->status_mutex);
#ifdef SIGWINCH
    if (signum == SIGWINCH) {
      state->terminal_resized = true;
    } else
#endif /* SIGWINCH */
    {
      state->exit_requested = true;
    }
    (void)pthread_mutex_unlock(&state->status_mutex);
  }
  request_app_exit(state);
  return NULL;
}

static AppResult setup_environment(AppState *state) {
  const int result = block_playback_signals(state);
  if (result != 0) {
    report_error(APP_ERROR_THREAD_CREATION,
                 "Could not configure the playback signal monitor",
                 result);
    return APP_ERROR_THREAD_CREATION;
  }

  if (!state->args->cache_only) {
    setup_terminal(state);
    set_cursor_visible(false);
  }
  return APP_SUCCESS;
}

static AppResult run_core_logic(AppState *state, ProgramOptions *args) {
  AppResult err = initialize_paths_and_geometry(args);
  if (err) {
    return err;
  }

  if (!args->cache_only && !args->no_text) {
    err = format_system_report(args, &state->live_fetch_output);
    if (err) {
      return err;
    }
  }
  err = prepare_animation_assets(state, args);
  if (err == APP_SUCCESS_EXIT_EARLY) {
    return APP_SUCCESS;
  }
  if (err) {
    return err;
  }

  bool should_exit = app_exit_requested(state);
  if (should_exit) {
    (void)fputs("\nOperation cancelled during asset preparation.\n", stderr);
    err = APP_SUCCESS;
    return err;
  }

  if (args->cache_only) {
    return APP_SUCCESS;
  }

  err = start_fetch_thread(state);
  if (err) {
    return err;
  }

  log_debug(args->debug,
            "Playback: %.2f FPS at %u Hz%s%s",
            args->fps,
            (unsigned int)args->refresh_rate,
            args->audio ? ", audio enabled" : "",
            args->loop ? ", looping" : "");
  err = run_animation_loop(state, args);

  return err;
}

static void teardown_threads(AppState *state) {
  request_app_exit(state);
  if (state->fetch_thread_started) {
    (void)pthread_join(state->fetch_thread_id, NULL);
  }
  if (state->signal_thread_started) {
    /* sigwait() is a cancellation point outside the state lock. */
    (void)pthread_cancel(state->signal_monitor_thread_id);
    (void)pthread_join(state->signal_monitor_thread_id, NULL);
  }
}

static void restore_playback_signals(const AppState *state) {
  if (state->signal_mask_saved) {
    (void)pthread_sigmask(SIG_SETMASK, &state->original_signal_mask, NULL);
  }
  for (size_t index = 0U; index < state->signal_handlers_installed; ++index) {
    (void)sigaction(
        PLAYBACK_SIGNALS[index], &state->original_signal_actions[index], NULL);
  }
}

AppResult execute_program(int argc,
                          const char *argv[],
                          AppState *state,
                          ProgramOptions *args) {
  AppResult err = initialize_arguments(args, stderr);
  if (err) {
    report_error(err, "Could not initialize the command line settings", 0);
    return err;
  }

  err = parse_arguments(argc, argv, args);
  if (err == APP_SUCCESS_EXIT_EARLY) {
    print_usage(stdout, argc, argv);
  }
  if (err) {
    return err;
  }

  if (args->text_only) {
    return print_system_report(args);
  }

  if (args->detect_crop || args->preview_crop || args->frame_at) {
    return run_crop_command(args);
  }

  err = initialize_app_state(state);
  if (err) {
    return err;
  }

  state->args = args;

  err = setup_environment(state);
  if (err) {
    return err;
  }

  int thread_result = pthread_create(&state->signal_monitor_thread_id,
                                     NULL,
                                     signal_monitor_thread_func,
                                     state);
  if (thread_result != 0) {
    report_error(APP_ERROR_THREAD_CREATION,
                 "Could not start the playback signal monitor thread",
                 thread_result);
    return APP_ERROR_THREAD_CREATION;
  }

  state->signal_thread_started = true;

  err = run_core_logic(state, args);

  return err;
}

void cleanup_application(AppState *state, ProgramOptions *args) {
  if (state) {
    if (state->mutexes_initialized) {
      teardown_threads(state);
      if (!args->cache_only) {
        restore_terminal(state);
      }
      shutdown_audio(state);
      (void)pthread_mutex_destroy(&state->status_mutex);
      (void)pthread_mutex_destroy(&state->fetch_mutex);
      (void)pthread_mutex_destroy(&state->stdout_mutex);
    }
    release_cache_lock(state);

    free(state->video_specific_cache_root);
    free(state->current_args_cache_dir);
    free(state->live_fetch_output);
    restore_playback_signals(state);
  }

  cleanup_arguments(args);
}
