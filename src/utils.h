/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__UTILS_H
#define SRC__UTILS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "error.h"
#include "state.h"
#include "support.h"
#include "video_defs.h"

typedef struct Rect {
  size_t width;
  size_t height;
  uint32_t start_x;
  uint32_t start_y;
} Rect;

void log_debug(bool debug_flag, const char *format, ...)
    ATTR_PRINTF_FORMAT(2, 3);
void log_verbose(AppState *state,
                 bool verbose_flag,
                 bool debug_flag,
                 const char *format,
                 ...) ATTR_PRINTF_FORMAT(4, 5);
void report_error(AppResult err, const char *format, int system_error, ...)
    ATTR_PRINTF_FORMAT(2, 4);
#undef ATTR_PRINTF_FORMAT /* ATTR_PRINTF_FORMAT */

void print_progress(AppState *state, size_t current, size_t total);
void *progress_display_thread_func(void *arg);
void restore_terminal(AppState *state);
void setup_terminal(AppState *state);
void set_cursor_visible(bool visible);
bool app_exit_requested(AppState *state);
void request_app_exit(AppState *state);
void append_block_to_buffer(char *buffer,
                            size_t buffer_size,
                            size_t *current_len,
                            uint32_t start_x,
                            uint32_t start_y,
                            const char *text_block,
                            size_t text_block_len);
void clear_rect_in_buffer(char *buffer,
                          size_t buffer_size,
                          size_t *current_len,
                          const Rect *rect);
bool rm_rf(const char *path);
void hash_string_to_bytes(const char *str, uint8_t *out_bytes);
char *hash_cache_key(const CacheKey *key);
char *serialize_legacy_render_options(const HashMap *map,
                                      const char *optimization);
uint32_t parse_hex_color(const char *hex_str);
size_t count_lines(const char *str);
#endif /* SRC__UTILS_H */
