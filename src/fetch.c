/* SPDX-License-Identifier: Unlicense */

#include "fetch.h"
#include <sys/ioctl.h>
#include <libavutil/time.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include "platform.h"
#include "support.h"
#include "system_report.h"
#include "utils.h"

static bool wait_for_fetch_interval(AppState *state) {
  const double max_poll_us = 50000.0;
  double interval_us =
      state->args->fetch_interval > 0.0
          ? state->args->fetch_interval * (double)MICROSECONDS_PER_SECOND
          : max_poll_us;
  int64_t start = av_gettime_relative();

  while (!app_exit_requested(state)) {
    double elapsed_us = (double)(av_gettime_relative() - start);
    double remaining = interval_us - elapsed_us;
    if (remaining <= 0.0) {
      return true;
    }
    double delay = ceil(fmin(max_poll_us, remaining));
    sleep_us((uint64_t)delay);
  }
  return false;
}

static void *fetch_updates(void *context) {
  AppState *state = context;
  while (wait_for_fetch_interval(state)) {
    char *output = NULL;
    if (format_system_report(state->args, &output)) {
      break;
    }
    (void)pthread_mutex_lock(&state->fetch_mutex);
    free(state->live_fetch_output);
    state->live_fetch_output = output;
    state->last_fetch_lines = count_lines(output);
    state->fetch_updated = true;
    (void)pthread_mutex_unlock(&state->fetch_mutex);
  }
  return NULL;
}

AppResult start_fetch_thread(AppState *state) {
  const ProgramOptions *args = state->args;
  if (args->no_text) {
    return APP_SUCCESS;
  }
  state->last_fetch_lines = count_lines(state->live_fetch_output);
  if (args->fetch_interval >= 0.0) {
    int result =
        pthread_create(&state->fetch_thread_id, NULL, fetch_updates, state);
    if (result != 0) {
      report_error(APP_ERROR_THREAD_CREATION,
                   "Could not start the text refresh thread (interval %.3f s)",
                   result,
                   args->fetch_interval);
      return APP_ERROR_THREAD_CREATION;
    }
    state->fetch_thread_started = true;
  }
  return APP_SUCCESS;
}

enum {
  K_DEFAULT_TERMINAL_WIDTH = 80,
  K_PANEL_GAP_COLUMNS = 4,
  K_PANEL_GAP_ROWS = 1,
  K_TAB_WIDTH = 8
};

static const char *skip_terminal_escape(const char *escape) {
  const char *next = escape + 1;
  if (*next == '[') {
    next++;
    while (*next && (*next < '@' || *next > '~')) {
      next++;
    }
    return *next ? next + 1 : next;
  }
  if (*next == ']') {
    next++;
    while (*next && *next != '\a' && !(next[0] == '\x1b' && next[1] == '\\')) {
      next++;
    }
    if (*next == '\a') {
      return next + 1;
    }
    return *next ? next + 2 : next;
  }
  return *next ? next + 1 : next;
}

static uint32_t consume_display_character(const char **text) {
  uint32_t codepoint = utf8_read(*text, -1);
  if (codepoint == (uint32_t)-1 || codepoint == (uint32_t)-2) {
    (*text)++;
    return 1;
  }
  *text = utf8_next(*text);
  unsigned int unicode_flags = unicode_character_flags(codepoint);
  if (unicode_flags & (UNICODE_CONTROL | UNICODE_ZERO_WIDTH)) {
    return 0;
  }
  return (unicode_flags & UNICODE_WIDE) ? 2U : 1U;
}

static uint32_t fetch_display_width(const char *text) {
  uint32_t widest = 0;
  uint32_t line = 0;
  while (*text) {
    if (*text == '\x1b') {
      text = skip_terminal_escape(text);
    } else if (*text == '\n') {
      widest = MAX_VALUE(widest, line);
      line = 0;
      text++;
    } else if (*text == '\t') {
      line += K_TAB_WIDTH - (line % K_TAB_WIDTH);
      text++;
    } else {
      line += consume_display_character(&text);
    }
  }
  return MIN_VALUE((uint32_t)UINT16_MAX, MAX_VALUE(widest, line));
}

FetchPanel make_fetch_panel(AppState *state, const ProgramOptions *args) {
  FetchPanel panel = {
      .video = {.start_x = args->pad_x, .start_y = args->pad_y}};
  if (args->no_text) {
    return panel;
  }
  struct winsize window_size = {0};
  size_t terminal_width = K_DEFAULT_TERMINAL_WIDTH;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window_size) == 0 &&
      window_size.ws_col > 0) {
    terminal_width = window_size.ws_col;
  }

  (void)pthread_mutex_lock(&state->fetch_mutex);
  panel.text = duplicate_string(
      state->live_fetch_output ? state->live_fetch_output : "...");
  size_t fetch_lines = state->last_fetch_lines;
  size_t previous = state->previous_fetch_lines;
  state->previous_fetch_lines = fetch_lines;
  (void)pthread_mutex_unlock(&state->fetch_mutex);

  panel.area = (Rect){.height = MAX_VALUE(previous, fetch_lines),
                      .start_x = args->pad_x,
                      .start_y = args->pad_y};
  switch (args->layout) {
    case LAYOUT_LEFT:
      panel.area.start_x += args->width + K_PANEL_GAP_COLUMNS;
      break;
    case LAYOUT_RIGHT:
      panel.video.start_x +=
          fetch_display_width(panel.text) + K_PANEL_GAP_COLUMNS;
      break;
    case LAYOUT_ABOVE:
      panel.area.start_y += args->height + K_PANEL_GAP_ROWS;
      break;
    case LAYOUT_BELOW:
      panel.video.start_y +=
          (uint32_t)MIN_VALUE(fetch_lines, UINT16_MAX) + K_PANEL_GAP_ROWS;
      break;
    default:
      break;
  }
  size_t panel_right = args->layout == LAYOUT_RIGHT
                           ? MIN_VALUE(terminal_width, panel.video.start_x)
                           : terminal_width;
  panel.area.width =
      panel_right > panel.area.start_x ? panel_right - panel.area.start_x : 0;
  return panel;
}

void render_fetch_panel(char *screen_buffer,
                        size_t screen_buffer_size,
                        size_t *current_len,
                        const FetchPanel *panel) {
  if (!panel->text) {
    return;
  }
  clear_rect_in_buffer(
      screen_buffer, screen_buffer_size, current_len, &panel->area);
  append_block_to_buffer(screen_buffer,
                         screen_buffer_size,
                         current_len,
                         panel->area.start_x,
                         panel->area.start_y,
                         panel->text,
                         strlen(panel->text));
}
