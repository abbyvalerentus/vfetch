/* SPDX-License-Identifier: Unlicense */

#include "utils.h"
#include <errno.h>
#include <ftw.h>
#include <libavutil/md5.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "config.h"
#include "state.h"
#include "video_defs.h"

struct stat;

void log_debug(bool debug_flag, const char *format, ...) {
  if (!debug_flag) {
    return;
  }

  va_list args;
  (void)fputs("[DEBUG] ", stderr);
  va_start(args, format);
  (void)vfprintf(stderr, format, args);
  va_end(args);
  (void)fputc('\n', stderr);
  (void)fflush(stderr);
}

void log_verbose(AppState *state,
                 bool verbose_flag,
                 bool debug_flag,
                 const char *format,
                 ...) {
  if (!verbose_flag && !debug_flag) {
    return;
  }

  FILE *const stream = (int)debug_flag ? stderr : stdout;
  if (stream == stdout) {
    (void)pthread_mutex_lock(&state->stdout_mutex);
  }

  va_list args;
  (void)fputs("[VERBOSE] ", stream);
  va_start(args, format);
  (void)vfprintf(stream, format, args);
  va_end(args);
  (void)fputc('\n', stream);
  (void)fflush(stream);

  if (stream == stdout) {
    (void)pthread_mutex_unlock(&state->stdout_mutex);
  }
}

static const char *error_category(AppResult err) {
  switch (err) {
    case APP_SUCCESS:
    case APP_SUCCESS_EXIT_EARLY:
      return "Success";
    case APP_ERROR_MEMORY_ALLOCATION:
      return "Memory allocation failed";
    case APP_ERROR_INVALID_ARGUMENT:
      return "Invalid argument provided";
    case APP_ERROR_FILE_IO:
      return "File I/O error";
    case APP_ERROR_PIPE_CREATION:
      return "Pipe creation failed";
    case APP_ERROR_FORK_FAILED:
      return "Fork failed";
    case APP_ERROR_EXEC_FAILED:
      return "Exec failed";
    case APP_ERROR_WAITPID_FAILED:
      return "Waitpid failed";
    case APP_ERROR_COMMAND_FAILED:
      return "Command failed";
    case APP_ERROR_MKDIR_FAILED:
      return "Failed to create directory";
    case APP_ERROR_STAT_FAILED:
      return "File metadata unavailable";
    case APP_ERROR_PATH_FAILED:
      return "Failed to resolve path";
    case APP_ERROR_THREAD_CREATION:
      return "Thread creation failed";
    case APP_ERROR_MUTEX_INIT:
      return "Mutex initialization failed";
    case APP_ERROR_MMAP_FAILED:
      return "Memory mapping failed";
    case APP_ERROR_VIDEO_OPEN_FAILED:
      return "Media input unavailable";
    case APP_ERROR_AV_STREAM_INFO:
      return "Media stream error";
    case APP_ERROR_CACHE_INVALID:
      return "Cache is invalid or corrupt";
    case APP_ERROR_RENDER_CONFIG:
      return "Chafa configuration failed";
    case APP_ERROR_MEDIA_STREAM_NOT_FOUND:
      return "Required media stream unavailable";
    case APP_ERROR_MEDIA_DECODE:
      return "Media decoding failed";
    case APP_ERROR_MEDIA_FILTER:
      return "Video filtering failed";
    case APP_ERROR_MEDIA_SEEK:
      return "Media seek failed";
    case APP_ERROR_MEDIA_RESAMPLE:
      return "Audio conversion failed";
    case APP_ERROR_AUDIO_DEVICE:
      return "Audio output device failed";
    default:
      return "Unknown error";
  }
}

void report_error(AppResult err, const char *format, int system_error, ...) {
  const int saved_errno = errno;
  flockfile(stderr);
  (void)fputs("ERROR: ", stderr);
  va_list args;
  va_start(args, system_error);
  (void)vfprintf(stderr, format, args);
  va_end(args);
  (void)fprintf(stderr, " [%s]\n", error_category(err));
  if (system_error != 0) {
    (void)fprintf(stderr,
                  "       System error %d: %s\n",
                  system_error,
                  strerror(system_error));
  }
  funlockfile(stderr);
  errno = saved_errno;
}

void print_progress(AppState *state, size_t current, size_t total) {
  if (total == 0) {
    return;
  }

  char *status_line =
      format_text("\rCaching: %zu / %zu \x1b[K", current, total);

  if (status_line != NULL) {
    (void)pthread_mutex_lock(&state->stdout_mutex);
    (void)fputs(status_line, stdout);
    (void)fflush(stdout);
    (void)pthread_mutex_unlock(&state->stdout_mutex);

    free(status_line);
  }
}

bool app_exit_requested(AppState *state) {
  (void)pthread_mutex_lock(&state->status_mutex);
  const bool requested = state->exit_requested;
  (void)pthread_mutex_unlock(&state->status_mutex);
  return requested;
}

void request_app_exit(AppState *state) {
  (void)pthread_mutex_lock(&state->status_mutex);
  state->exit_requested = true;
  (void)pthread_mutex_unlock(&state->status_mutex);
}

void *progress_display_thread_func(void *arg) {
  enum { K_PROGRESS_UPDATE_INTERVAL_NS = 100000000 };
  struct timespec req = {0};

  ProgressThreadArgs *progress_args = (ProgressThreadArgs *)arg;
  AppState *state = progress_args->state;
  size_t total_frames = progress_args->total_frames;
  size_t completed_count = 0;

  while (completed_count < total_frames) {
    (void)pthread_mutex_lock(&state->status_mutex);
    const bool done = state->exit_requested || state->processing_finished;
    completed_count = state->ascii_frames_completed;
    (void)pthread_mutex_unlock(&state->status_mutex);
    if (done) {
      break;
    }

    print_progress(state, completed_count, total_frames);

    req.tv_sec = 0;
    req.tv_nsec = K_PROGRESS_UPDATE_INTERVAL_NS;
    (void)nanosleep(&req, NULL);
  }

  if (!app_exit_requested(state)) {
    print_progress(state, total_frames, total_frames);
  }

  (void)pthread_mutex_lock(&state->stdout_mutex);
  (void)fputc('\n', stdout);
  (void)fflush(stdout);
  (void)pthread_mutex_unlock(&state->stdout_mutex);

  free(progress_args);
  return NULL;
}

void restore_terminal(AppState *state) {
  ProgramOptions *args = state->args;

  (void)pthread_mutex_lock(&state->stdout_mutex);

  (void)fputs("\x1b[0m\x1b[?25h", stdout);

  if (state->animation_has_started) {
    size_t anim_h = (size_t)args->height;
    size_t fetch_h = state->last_fetch_lines;

    size_t content_height = (anim_h > fetch_h) ? anim_h : fetch_h;
    if (fetch_h &&
        (args->layout == LAYOUT_ABOVE || args->layout == LAYOUT_BELOW)) {
      content_height = anim_h + fetch_h + 1;
    }
    size_t final_row = (size_t)args->pad_y + content_height + 1;

    (void)fprintf(stdout, "\x1b[%zu;1H\n", final_row);
  }

  if (state->termios_saved) {
    (void)tcsetattr(STDIN_FILENO, TCSANOW, &state->original_termios);
  }

  (void)fflush(stdout);
  (void)pthread_mutex_unlock(&state->stdout_mutex);
}

void setup_terminal(AppState *state) {
  if (isatty(STDIN_FILENO)) {
    if (tcgetattr(STDIN_FILENO, &state->original_termios) == 0) {
      struct termios raw_termios = {0};

      state->termios_saved = true;

      raw_termios = state->original_termios;
      raw_termios.c_lflag &= (tcflag_t) ~(ECHO | ICANON);
      (void)tcsetattr(STDIN_FILENO, TCSANOW, &raw_termios);
    }
  }
}

void set_cursor_visible(bool visible) {
  if (visible) {
    const char *cmd = "\x1b[?25h";
    if (write(STDOUT_FILENO, cmd, strlen(cmd)) < 0) {
      perror("write failed when showing cursor");
    }
  } else {
    const char *cmd = "\x1b[?25l";
    if (write(STDOUT_FILENO, cmd, strlen(cmd)) < 0) {
      perror("write failed when hiding cursor");
    }
  }
}

void append_block_to_buffer(char *buffer,
                            size_t buffer_size,
                            size_t *current_len,
                            uint32_t start_x,
                            uint32_t start_y,
                            const char *text_block,
                            size_t text_block_len) {
  enum { K_ANSI_ESCAPE_BUFFER_PADDING = 32 };
  const char *block_end = text_block + text_block_len;
  const char *line_start = text_block;
  int line_offset_y = 0;

  while (line_start < block_end) {
    const char *line_end = (const char *)memchr(
        line_start, '\n', (size_t)(block_end - line_start));
    if (line_end == NULL) {
      line_end = block_end;
    }

    size_t line_len = (size_t)(line_end - line_start);

    if (line_len > 0 && line_start[line_len - 1] == '\r') {
      line_len--;
    }

    if (line_len > 0) {
      if (*current_len + line_len + K_ANSI_ESCAPE_BUFFER_PADDING <
          buffer_size) {
        int written = snprintf(buffer + *current_len,
                               buffer_size - *current_len,
                               "\x1b[%u;%uH%.*s",
                               start_y + (uint32_t)line_offset_y,
                               start_x + 1,
                               (int)line_len,
                               line_start);
        if (written > 0) {
          *current_len += (size_t)written;
        }
      }
    }

    line_offset_y++;
    line_start = line_end < block_end ? line_end + 1 : block_end;
  }
}

void clear_rect_in_buffer(char *buffer,
                          size_t buffer_size,
                          size_t *current_len,
                          const Rect *rect) {
  enum { K_ANSI_ESCAPE_BUFFER_PADDING = 32 };
  if (rect->height == 0 || rect->width == 0) {
    return;
  }

  char *clear_line = malloc(rect->width + 1);

  if (!clear_line) {
    (void)fputs("ERROR: Memory allocation failed in clear_rect_in_buffer\n",
                stderr);
    return;
  }

  (void)memset(clear_line, ' ', rect->width);
  clear_line[rect->width] = '\0';

  for (size_t idx = 0; idx < rect->height; idx++) {
    if (*current_len + rect->width + K_ANSI_ESCAPE_BUFFER_PADDING <
        buffer_size) {
      int written = snprintf(buffer + *current_len,
                             buffer_size - *current_len,
                             "\x1b[%u;%uH%s",
                             rect->start_y + (uint32_t)idx,
                             rect->start_x + 1,
                             clear_line);
      if (written > 0) {
        *current_len += (size_t)written;
      }
    }
  }

  free(clear_line);
}

static int unlink_cb(const char *fpath,
                     const struct stat *stat_buf,
                     int typeflag,
                     struct FTW *ftwbuf) {
  (void)stat_buf;
  (void)ftwbuf;
  int result = 0;

  if (typeflag == FTW_DP || typeflag == FTW_D) {
    result = rmdir(fpath);
  } else {
    result = unlink(fpath);
  }

  if (result != 0 && errno != ENOENT) {
    (void)fprintf(stderr,
                  "Warning: Delete failed for '%s': %s\n",
                  fpath,
                  strerror(errno));
  }

  return 0;
}

bool rm_rf(const char *path) {
  enum { MAX_DFT_OPEN_FDS = 64 };
  if (path == NULL || *path == '\0') {
    return true;
  }

  if (nftw(path, unlink_cb, MAX_DFT_OPEN_FDS, FTW_DEPTH | FTW_PHYS) != 0) {
    if (errno == ENOENT) {
      return true;
    }
    return false;
  }

  return true;
}

void hash_string_to_bytes(const char *str, uint8_t *out_bytes) {
  if (str == NULL) {
    (void)memset(out_bytes, 0, MD5_DIGEST_BYTES);
  } else {
    av_md5_sum(out_bytes, (const uint8_t *)str, strlen(str));
  }
}

char *hash_cache_key(const CacheKey *key) {
  enum { HEX_DIGIT_MASK = 0x0f };
  uint8_t digest[MD5_DIGEST_BYTES] = {0U};
  av_md5_sum(digest, (const uint8_t *)key, sizeof(*key));
  static const char hex_digits[] = "0123456789abcdef";
  char *text = allocate_array((2U * sizeof(digest)) + 1U, 1U, false);
  if (!text) {
    return NULL;
  }
  for (size_t index = 0U; index < sizeof(digest); ++index) {
    text[index * 2U] = hex_digits[digest[index] >> 4U];
    text[(index * 2U) + 1U] = hex_digits[digest[index] & HEX_DIGIT_MASK];
  }
  text[2U * sizeof(digest)] = '\0';
  return text;
}

static int compare_map_keys(const void *left, const void *right) {
  return strcmp(*(const char *const *)left, *(const char *const *)right);
}

char *serialize_legacy_render_options(const HashMap *map,
                                      const char *optimization) {
  StringBuffer *builder = string_new(NULL);
  const size_t count = map ? map_size(map) : 0U;
  const char **keys = count ? map_keys(map) : NULL;
  if (count) {
    qsort((void *)keys, count, sizeof(*keys), compare_map_keys);
  }
  for (size_t index = 0U; index < count; ++index) {
    const int order = strcmp(keys[index], "--optimize");
    if (optimization && order >= 0) {
      string_append_format(builder, "--optimize=%s;", optimization);
      optimization = NULL;
    }
    const char *value = order == 0 ? NULL : map_lookup(map, keys[index]);
    if (value != NULL) {
      string_append_format(builder, "%s=%s;", keys[index], value);
    }
  }
  if (optimization) {
    string_append_format(builder, "--optimize=%s;", optimization);
  }
  free((void *)keys);
  return string_release(builder, false);
}

uint32_t parse_hex_color(const char *hex_str) {
  enum { K_HEXADECIMAL_BASE = 16 };
  if (hex_str[0] == '#') {
    hex_str++;
  }

  return (uint32_t)strtoul(hex_str, NULL, K_HEXADECIMAL_BASE);
}

size_t count_lines(const char *str) {
  if (!str || !*str) {
    return 0;
  }

  size_t count = 0;
  for (const char *cursor = str; *cursor; cursor++) {
    if (*cursor == '\n' || cursor[1] == '\0') {
      count++;
    }
  }
  return count;
}
