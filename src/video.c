/* SPDX-License-Identifier: Unlicense */

#include "video.h"
#include <sys/ioctl.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include "canvas-config.h"
#include "common.h"
#include "media.h"
#include "render-threads.h"
#include "render_options.h"
#include "support.h"
#include "symbol-map.h"
#include "utils.h"

static void apply_pixel_mode(CanvasConfig *config, const ProgramOptions *args) {
  if (strcmp(args->format_arg, "symbols") == 0) {
    canvas_config_set_pixel_mode(config, PIXEL_MODE_SYMBOLS);
  } else if (strcmp(args->format_arg, "sixels") == 0) {
    canvas_config_set_pixel_mode(config, PIXEL_MODE_SIXELS);
  } else if (strcmp(args->format_arg, "kitty") == 0) {
    canvas_config_set_pixel_mode(config, PIXEL_MODE_KITTY);
  } else if (strcmp(args->format_arg, "iterm2") == 0) {
    canvas_config_set_pixel_mode(config, PIXEL_MODE_ITERM2);
  }
}

static void apply_color_settings(CanvasConfig *config,
                                 const ProgramOptions *args) {
  if (args->colors_arg) {
    if (strcmp(args->colors_arg, "8") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_INDEXED_8);
    }
    if (strcmp(args->colors_arg, "16/8") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_INDEXED_16_8);
    }
    if (strcmp(args->colors_arg, "none") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_FGBG);
    } else if (strcmp(args->colors_arg, "2") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_FGBG_BGFG);
    } else if (strcmp(args->colors_arg, "16") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_INDEXED_16);
    } else if (strcmp(args->colors_arg, "240") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_INDEXED_240);
    } else if (strcmp(args->colors_arg, "256") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_INDEXED_256);
    } else if (strcmp(args->colors_arg, "full") == 0) {
      canvas_config_set_canvas_mode(config, CANVAS_MODE_TRUECOLOR);
    }
  }
  if (args->fg_color_arg) {
    canvas_config_set_fg_color(config, parse_hex_color(args->fg_color_arg));
  }
  if (args->bg_color_arg) {
    canvas_config_set_bg_color(config, parse_hex_color(args->bg_color_arg));
  }
}

static void resolve_cell_geometry(ProgramOptions *args) {
  enum { K_FALLBACK_CELL_WIDTH = 10 };
  if (args->cell_px_w > 0 && args->cell_px_h > 0) {
    return;
  }
  struct winsize window_size = {0};
  if (isatty(STDOUT_FILENO) &&
      ioctl(STDOUT_FILENO, TIOCGWINSZ, &window_size) == 0 &&
      window_size.ws_col > 0 && window_size.ws_row > 0) {
    args->cell_px_w = window_size.ws_xpixel / window_size.ws_col;
    args->cell_px_h = window_size.ws_ypixel / window_size.ws_row;
  }

  if (args->cell_px_w <= 0 || args->cell_px_h <= 0) {
    args->cell_px_w = K_FALLBACK_CELL_WIDTH;
    double height = fmax(
        1.0, round((double)K_FALLBACK_CELL_WIDTH / args->cell_aspect_ratio));
    args->cell_px_h = (int)height;
  }
}

static CanvasConfig *build_canvas_config(const ProgramOptions *args) {
  CanvasConfig *config = canvas_config_new();
  canvas_config_set_geometry(
      config,
      (Dimensions){.width = (int)args->width, .height = (int)args->height});
  canvas_config_set_cell_geometry(
      config,
      (Dimensions){.width = args->cell_px_w, .height = args->cell_px_h});

  apply_pixel_mode(config, args);
  apply_color_settings(config, args);
  apply_render_options(config, args);

  SymbolMap *symbol_map = symbol_map_new();
  char *symbols = (char *)map_lookup(args->render_options, "--symbols");
  symbol_map_apply_selectors(symbol_map, symbols ? symbols : "all", NULL);
  canvas_config_set_symbol_map(config, symbol_map);
  symbol_map_unref(symbol_map);

  if (map_lookup(args->render_options, "--fg-only")) {
    canvas_config_set_fg_only_enabled(config, true);
  }

  char *colorspace = (char *)map_lookup(args->render_options, "--color-space");
  if (colorspace) {
    if (strcmp(colorspace, "rgb") == 0) {
      canvas_config_set_color_space(config, COLOR_SPACE_RGB);
    } else if (strcmp(colorspace, "din99d") == 0) {
      canvas_config_set_color_space(config, COLOR_SPACE_DIN99D);
    }
  }

  char *fill = (char *)map_lookup(args->render_options, "--fill");
  const char *fill_selectors =
      map_lookup(args->render_options, "--fill-symbols");
  if (fill_selectors) {
    SymbolMap *fill_map = symbol_map_new();
    symbol_map_apply_selectors(fill_map, fill_selectors, NULL);
    canvas_config_set_fill_symbol_map(config, fill_map);
    symbol_map_unref(fill_map);
  } else if (fill && *fill) {
    SymbolMap *fill_map = symbol_map_new();
    for (const char *symbol = fill; *symbol != '\0';
         symbol = utf8_next(symbol)) {
      uint32_t codepoint = utf8_codepoint(symbol);
      symbol_map_add_by_range(fill_map, codepoint, codepoint);
    }
    canvas_config_set_fill_symbol_map(config, fill_map);
    symbol_map_unref(fill_map);
  }

  return config;
}

AppResult configure_canvas(Canvas **canvas_out, const ProgramOptions *args) {
  CanvasConfig *config = build_canvas_config(args);
  *canvas_out = canvas_new(config);
  canvas_config_unref(config);

  if (!*canvas_out) {
    report_error(APP_ERROR_RENDER_CONFIG,
                 "Chafa could not create a %s canvas of %ux%u "
                 "cells (%dx%d pixels per cell)",
                 0,
                 args->format_arg,
                 args->width,
                 args->height,
                 args->cell_px_w,
                 args->cell_px_h);
    return APP_ERROR_RENDER_CONFIG;
  }
  return APP_SUCCESS;
}

char *video_cache_settings(const ProgramOptions *args) {
  StringBuffer *settings = string_new("");
  const double start = args->clip_start > 0.0 ? args->clip_start : 0.0;
  char *filters = video_filter_chain(args);
  string_append_format(
      settings, "clip:%a:%a;filters:%s;", start, args->clip_duration, filters);
  free(filters);
  if (args->chroma) {
    string_append_format(settings,
                         "chroma:%" PRIx32 ":%a;",
                         args->chroma_color,
                         (double)fmaxf(args->chroma_similarity, 0.0F));
  }
  if (strcmp(args->format_arg, "symbols") == 0) {
    const char *fill = map_lookup(args->render_options, "--fill");
    if (!fill || map_contains(args->render_options, "--fill-symbols")) {
      fill = "";
    }
    string_append_format(settings,
                         "overrides:%d:%d;fill:%zu:%s;",
                         args->fg_color_arg != NULL,
                         args->bg_color_arg != NULL,
                         strlen(fill),
                         fill);
  }
  CanvasConfig *config = build_canvas_config(args);
  canvas_config_append_cache_settings(
      config, settings, args->alpha_threshold_set);
  canvas_config_unref(config);
  return string_release(settings, false);
}

AppResult resolve_geometry(ProgramOptions *args) {
  MediaInfo info = {0};
  AppResult err = probe_media(args->filename, &info);
  if (err) {
    return err;
  }
  int video_width = info.width;
  int video_height = info.height;
  args->native_fps = info.fps;
  args->video_duration = info.duration;
  if (video_width <= 0 || video_height <= 0) {
    report_error(APP_ERROR_AV_STREAM_INFO,
                 "Video '%s' reports invalid dimensions %dx%d",
                 0,
                 args->filename,
                 video_width,
                 video_height);
    return APP_ERROR_AV_STREAM_INFO;
  }
  if (!isfinite(args->native_fps) || args->native_fps <= 0.0) {
    const double fallback_fps = 25.0;
    args->native_fps = fallback_fps;
  }
  if (args->crop.width > 0) {
    if (args->crop.width > video_width || args->crop.height > video_height ||
        args->crop.left > video_width - args->crop.width ||
        args->crop.top > video_height - args->crop.height) {
      report_error(
          APP_ERROR_INVALID_ARGUMENT,
          "--crop %d:%d:%d:%d exceeds the %dx%d source frame of '%s'; crop "
          "coordinates apply before rotation",
          0,
          args->crop.width,
          args->crop.height,
          args->crop.left,
          args->crop.top,
          video_width,
          video_height,
          args->filename);
      return APP_ERROR_INVALID_ARGUMENT;
    }
    video_width = args->crop.width;
    video_height = args->crop.height;
  }
  if (args->rotation == QUARTER_TURN || args->rotation == THREE_QUARTER_TURN) {
    int original_width = video_width;
    video_width = video_height;
    video_height = original_width;
  }

  if (args->fps <= 0.0) {
    args->fps = args->native_fps;
  } else if (args->fps > args->native_fps) {
    report_error(APP_ERROR_INVALID_ARGUMENT,
                 "--fps %.3f exceeds the source rate of %.3f FPS for '%s'",
                 0,
                 args->fps,
                 args->native_fps,
                 args->filename);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (args->height == 0) {
    double height = fmax(1.0,
                         round((double)args->width * args->cell_aspect_ratio *
                               (double)video_height / (double)video_width));
    if (!isfinite(height) || height > UINT16_MAX) {
      report_error(
          APP_ERROR_INVALID_ARGUMENT,
          "--size %u with cell aspect %.3f produces a height of %.0f cells "
          "(maximum %u); choose a smaller width or provide WxH",
          0,
          args->width,
          args->cell_aspect_ratio,
          height,
          (unsigned int)UINT16_MAX);
      return APP_ERROR_INVALID_ARGUMENT;
    }
    args->height = (uint32_t)height;
  }

  resolve_cell_geometry(args);
  const uint64_t max_canvas_pixels = UINT64_C(64) * 1024 * 1024;
  uint64_t canvas_pixels = (uint64_t)args->width * args->height *
                           (uint64_t)args->cell_px_w *
                           (uint64_t)args->cell_px_h;
  if (canvas_pixels > max_canvas_pixels) {
    report_error(APP_ERROR_INVALID_ARGUMENT,
                 "Canvas %ux%u cells at %dx%d pixels per cell needs %" PRIu64
                 " pixels (maximum %" PRIu64 "); reduce --size or --cell-size",
                 0,
                 args->width,
                 args->height,
                 args->cell_px_w,
                 args->cell_px_h,
                 canvas_pixels,
                 max_canvas_pixels);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return APP_SUCCESS;
}

double selected_video_duration(const ProgramOptions *args) {
  double remaining = fmax(0.0, args->video_duration - args->clip_start);
  if (args->clip_duration > 0.0) {
    return remaining > 0.0 ? fmin(remaining, args->clip_duration)
                           : args->clip_duration;
  }
  return remaining;
}

AppResult get_video_frame_count(const ProgramOptions *args,
                                size_t *frame_count_out) {
  double count = ceil(selected_video_duration(args) * args->native_fps);
  *frame_count_out =
      isfinite(count) && count >= 1.0 && count <= INT_MAX ? (size_t)count : 1;
  return APP_SUCCESS;
}

static void apply_symbol_colors(Canvas *canvas, const ProgramOptions *args) {
  if (strcmp(args->format_arg, "symbols") != 0 ||
      (!args->fg_color_arg && !args->bg_color_arg)) {
    return;
  }

  int fg_override = -1;
  int bg_override = -1;
  if (args->fg_color_arg) {
    uint32_t color = parse_hex_color(args->fg_color_arg);
    fg_override = (int)color;
  }
  if (args->bg_color_arg) {
    uint32_t color = parse_hex_color(args->bg_color_arg);
    bg_override = (int)color;
  }

  for (int row = 0; row < (int)args->height; row++) {
    for (int col = 0; col < (int)args->width; col++) {
      int fg_color = 0;
      int bg_color = 0;
      canvas_get_colors_at(canvas, col, row, &fg_color, &bg_color);
      if (fg_color >= 0 && fg_override >= 0) {
        fg_color = fg_override;
      }
      if (bg_color >= 0 && bg_override >= 0) {
        bg_color = bg_override;
      }
      canvas_set_colors_at(
          canvas,
          (CellPosition){.column = col, .row = row},
          (CellColors){.foreground = fg_color, .background = bg_color});
    }
  }
}

static void apply_chroma_key(const ProgramOptions *args,
                             const MediaImage *image) {
  const int channel_max = 255;
  const double max_distance_squared = 3.0 * channel_max * channel_max;
  double tolerance = (double)args->chroma_similarity;
  double threshold_squared = max_distance_squared * tolerance * tolerance;
  const unsigned red_shift = 16U;
  const unsigned green_shift = 8U;
  int red = (int)((args->chroma_color >> red_shift) & UINT32_C(255));
  int green = (int)((args->chroma_color >> green_shift) & UINT32_C(255));
  int blue = (int)(args->chroma_color & UINT32_C(255));

  for (int row = 0; row < image->height; row++) {
    uint8_t *pixel = image->pixels + ((size_t)row * (size_t)image->stride);
    for (int col = 0; col < image->width; col++, pixel += 4) {
      int red_difference = pixel[0] - red;
      int green_difference = pixel[1] - green;
      int blue_difference = pixel[2] - blue;
      int distance_squared = (red_difference * red_difference) +
                             (green_difference * green_difference) +
                             (blue_difference * blue_difference);
      if ((double)distance_squared <= threshold_squared) {
        pixel[3] = 0;
      }
    }
  }
}

static bool source_pixels_are_clear(const MediaImage *image,
                                    const CropRect *area,
                                    float alpha_cutoff) {
  for (int row = area->top; row < area->top + area->height; row++) {
    const uint8_t *pixel = image->pixels +
                           ((size_t)row * (size_t)image->stride) +
                           ((size_t)area->left * 4);
    for (int col = 0; col < area->width; col++, pixel += 4) {
      if ((float)pixel[3] >= alpha_cutoff) {
        return false;
      }
    }
  }
  return true;
}

static float get_alpha_cutoff(const CanvasConfig *config) {
  const float alpha_steps = 256.0F;
  return alpha_steps *
         (1.0F - canvas_config_get_transparency_threshold(config));
}

static void fill_transparent_symbols(Canvas *canvas,
                                     const ProgramOptions *args,
                                     const MediaImage *image) {
  const char *fill = map_lookup(args->render_options, "--fill");
  if (!fill || !*fill || map_contains(args->render_options, "--fill-symbols") ||
      strcmp(args->format_arg, "symbols") != 0) {
    return;
  }

  const CanvasConfig *config = canvas_peek_config(canvas);
  float alpha_cutoff = get_alpha_cutoff(config);
  int foreground = (int)canvas_config_get_fg_color(config);
  const char *next = fill;
  for (int row = 0; row < (int)args->height; row++) {
    int top = (int)(((int64_t)row * image->height) / args->height);
    int bottom = (int)(((int64_t)(row + 1) * image->height) / args->height);
    for (int col = 0; col < (int)args->width; col++) {
      int left = (int)(((int64_t)col * image->width) / args->width);
      int right = (int)(((int64_t)(col + 1) * image->width) / args->width);
      CropRect area = {.width = MAX_VALUE(1, right - left),
                       .height = MAX_VALUE(1, bottom - top),
                       .left = left,
                       .top = top};
      if (!source_pixels_are_clear(image, &area, alpha_cutoff)) {
        continue;
      }

      uint32_t glyph = utf8_codepoint(next);
      next = utf8_next(next);
      if (!*next) {
        next = fill;
      }
      unsigned int unicode_flags = unicode_character_flags(glyph);
      if ((unicode_flags & UNICODE_PRINT) &&
          !(unicode_flags & (UNICODE_ZERO_WIDTH | UNICODE_WIDE))) {
        CellPosition position = {.column = col, .row = row};
        (void)canvas_set_char_at(canvas, position, glyph);
        canvas_set_colors_at(
            canvas,
            position,
            (CellColors){.foreground = foreground, .background = -1});
      }
    }
  }
}

static void apply_pixel_alpha_cutoff(Canvas *canvas, const MediaImage *image) {
  float cutoff = get_alpha_cutoff(canvas_peek_config(canvas));
  for (int row = 0; row < image->height; row++) {
    uint8_t *pixel = image->pixels + ((size_t)row * (size_t)image->stride);
    for (int col = 0; col < image->width; col++, pixel += 4) {
      if ((float)pixel[3] < cutoff) {
        pixel[3] = 0;
      }
    }
  }
}

StringBuffer *render_image(Canvas *canvas,
                           const MediaImage *image,
                           const ProgramOptions *args) {
  if (args->chroma) {
    apply_chroma_key(args, image);
  }
  if (args->alpha_threshold_set && strcmp(args->format_arg, "symbols") != 0) {
    apply_pixel_alpha_cutoff(canvas, image);
  }
  canvas_draw_all_pixels(canvas,
                         PIXEL_RGBA8_UNASSOCIATED,
                         image->pixels,
                         image->width,
                         image->height,
                         image->stride);
  fill_transparent_symbols(canvas, args, image);
  apply_symbol_colors(canvas, args);
  return canvas_print(canvas, NULL);
}

static AppResult write_preview(const StringBuffer *preview,
                               const ProgramOptions *args) {
  if (fwrite(preview->str, 1, preview->len, stdout) != preview->len ||
      fputc('\n', stdout) == EOF || fflush(stdout) != 0) {
    report_error(
        APP_ERROR_FILE_IO,
        "Could not write the %zu-byte %s preview of '%s' to standard output",
        errno,
        preview->len,
        args->format_arg,
        args->filename);
    return APP_ERROR_FILE_IO;
  }
  return APP_SUCCESS;
}

AppResult preview_video_frame(const ProgramOptions *args) {
  const double midpoint = 0.5;
  double duration = selected_video_duration(args);
  double requested = args->preview_seconds >= 0.0 ? args->preview_seconds
                                                  : duration * midpoint;
  if (duration > 0.0 && requested >= duration) {
    report_error(APP_ERROR_INVALID_ARGUMENT,
                 "Frame time %.3f s is outside the selected range of "
                 "%.3f s in '%s' (start %.3f s)",
                 0,
                 requested,
                 duration,
                 args->filename,
                 args->clip_start);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  MediaReader *media = NULL;
  Canvas *canvas = NULL;
  MediaImage image = {0};
  set_render_thread_count(args->render_threads);
  AppResult err = open_media_video(args, &media);
  if (!err) {
    err = read_media_at(&media, &image, args->clip_start + requested);
  }
  if (!err && !image.pixels) {
    err = APP_ERROR_INVALID_ARGUMENT;
    report_error(APP_ERROR_INVALID_ARGUMENT,
                 "No video frame was found at %.3f s in '%s'",
                 0,
                 args->clip_start + requested,
                 args->filename);
  }
  if (!err) {
    err = configure_canvas(&canvas, args);
  }
  if (!err) {
    StringBuffer *preview = render_image(canvas, &image, args);
    if (preview) {
      err = write_preview(preview, args);
      string_release(preview, true);
    } else {
      err = APP_ERROR_MEMORY_ALLOCATION;
      report_error(APP_ERROR_MEMORY_ALLOCATION,
                   "Chafa could not render a %s preview from '%s' at %.3f s",
                   0,
                   args->format_arg,
                   args->filename,
                   args->clip_start + requested);
    }
  }
  release_media_image(&image);
  if (canvas) {
    canvas_unref(canvas);
  }
  close_media(&media);
  return err;
}
