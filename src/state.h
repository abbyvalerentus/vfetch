/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__STATE_H
#define SRC__STATE_H

#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <termios.h>
#include "audio_defs.h"
#include "config.h"

enum { SIGNAL_COUNT = 3 };

typedef struct CacheTimings {
  int64_t decode_us;
  int64_t render_us;
  int64_t write_us;
} CacheTimings;

typedef struct AppState {
  ProgramOptions *args;
  char *video_specific_cache_root;
  char *current_args_cache_dir;
  char *live_fetch_output;
  AudioState audio_state;
  CacheTimings cache_timings;
  struct termios original_termios;
  int64_t media_sync_start_time;
  int cache_lock_fd;
  /* Protects cancellation, resize, cache progress, and audio frame counts. */
  pthread_mutex_t status_mutex;
  /* Protects the live panel and its update flag. */
  pthread_mutex_t fetch_mutex;
  pthread_mutex_t stdout_mutex;
  pthread_t signal_monitor_thread_id;
  pthread_t fetch_thread_id;
  size_t ascii_frames_completed;
  size_t last_fetch_lines;
  size_t previous_fetch_lines;
  bool terminal_resized;
  bool fetch_updated;
  bool exit_requested;
  bool animation_has_started;
  bool termios_saved;
  bool processing_finished;
  sigset_t playback_signals;
  sigset_t original_signal_mask;
  struct sigaction original_signal_actions[SIGNAL_COUNT];
  size_t signal_handlers_installed;
  bool signal_mask_saved;
  bool mutexes_initialized;
  bool fetch_thread_started;
  bool signal_thread_started;
} AppState;

typedef struct ProgressThreadArgs {
  AppState *state;
  size_t total_frames;
} ProgressThreadArgs;

typedef struct FetchUpdaterArgs {
  AppState *state;
  ProgramOptions *args;
  bool verbose_flag;
  bool debug_flag;
} FetchUpdaterArgs;

#endif /* SRC__STATE_H */
