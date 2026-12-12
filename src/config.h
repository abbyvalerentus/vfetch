/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__CONFIG_H
#define SRC__CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "support.h"

enum {
  QUARTER_TURN = 90,
  HALF_TURN = 180,
  THREE_QUARTER_TURN = 270,
  FULL_TURN = 360,
  MAX_DECODE_THREADS = 64,
  MAX_CACHE_WORKERS = 64,
  DEFAULT_CACHE_BUFFER_MIB = 128,
  MAX_CACHE_BUFFER_MIB = 4096
};

static const float PARAMETER_EPSILON = 0.0001F;

typedef enum FitMode { FIT_STRETCH, FIT_CONTAIN, FIT_COVER } FitMode;

typedef enum VideoLayout {
  LAYOUT_LEFT,
  LAYOUT_RIGHT,
  LAYOUT_ABOVE,
  LAYOUT_BELOW
} VideoLayout;

typedef struct CropRect {
  int width;
  int height;
  int left;
  int top;
} CropRect;

typedef struct ProgramOptions {
  HashMap *render_options;
  HashMap *module_settings;
  FILE *diagnostics;
  char *filename;
  char *configured_filename;
  char *audio_filename;
  char *module_list;
  char *logo_name;
  CropRect crop;
  double preview_seconds;
  double clip_start;
  double clip_duration;
  double video_duration;
  double fetch_interval;
  float playback_speed;
  float contrast;
  float brightness;
  float saturation;
  float gamma;
  float hue;
  float sharpen;
  float chroma_similarity;
  uint32_t chroma_color;
  int rotation;
  int render_threads;
  int decode_threads;
  uint32_t cache_workers;
  uint32_t cache_buffer_mib;
  bool render_threads_explicit;
  bool chroma;
  bool alpha_threshold_set;
  bool mirror;
  bool invert;
  bool reverse;
  bool detect_crop;
  bool preview_crop;
  bool frame_at;
  bool cache_only;
  bool rebuild_cache;
  bool timings;
  bool ping_pong;
  FitMode fit;
  VideoLayout layout;
  char *colors_arg;
  char *fg_color_arg;
  char *bg_color_arg;
  char *format_arg;
  double cell_aspect_ratio;
  double fps;
  double native_fps;
  uint32_t width;
  uint32_t height;
  int cell_px_w;
  int cell_px_h;
  uint32_t pad_x;
  uint32_t pad_y;
  uint32_t num_frames;
  uint16_t refresh_rate;
  bool audio;
  bool text_only;
  bool no_text;
  bool no_logo;
  bool list_logos;
  bool list_modules;
  bool no_audio_sync;
  bool loop;
  bool debug;
  bool verbose;
} ProgramOptions;

#endif /* SRC__CONFIG_H */
