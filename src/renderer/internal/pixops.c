/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2020-2025 Hans Petter Jansson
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

#include "internal/pixops.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "internal/batch.h"
#include "internal/math-util.h"
#include "internal/private.h"
#include "internal/scaler/scale.h"
#include "render-threads.h"
#include "renderer-support.h"
#include "support.h"
#include "symbol-map.h"

/* Fixed point multiplier */
enum { FIXED_MULT = 4096 };

/* See rgb_to_intensity_fast () */
enum { INTENSITY_SCALE = 8, INTENSITY_MAX = (UINT8_MAX + 1) * INTENSITY_SCALE };

/* Normalization: Percentage of pixels to discard at extremes of histogram */
enum {
  INDEXED_16_CROP_PCT = 5,
  INDEXED_8_CROP_PCT = 10,
  INDEXED_2_CROP_PCT = 20
};

/* Ensure there's no overflow in normalize_ch() */
RENDERER_STATIC_ASSERT(INT64_C(255) * FIXED_MULT * INTENSITY_MAX <= INT32_MAX);
RENDERER_STATIC_ASSERT(-INT64_C(255) * FIXED_MULT * INTENSITY_MAX >= INT32_MIN);

typedef struct {
  int32_t c[INTENSITY_MAX];

  /* Transparent pixels are not sampled, so we must keep count */
  int n_samples;

  /* Lower and upper bounds */
  int32_t min, max;
} Histogram;

typedef struct {
  PixelType src_pixel_type;
  const void *src_pixels;
  int src_width, src_height;
  int src_rowstride;

  Pixel *dest_pixels;
  int dest_width, dest_height;

  const Palette *palette;
  const Dither *dither;
  ColorSpace color_space;
  bool preprocessing_enabled;
  int work_factor_int;

  /* Cached to avoid repeatedly calling palette functions */
  PaletteType palette_type;
  Color bg_color_rgb;

  /* Result of alpha detection is stored here */
  bool have_alpha;

  Histogram hist;
  ScaleCtx *scale_ctx;
} PrepareContext;

typedef struct {
  Histogram hist;
  bool have_alpha;
} PreparePixelsBatch1Ret;

static int rgb_to_intensity_fast(const Color *color) {
  /* Sum to 8x so we can divide by shifting later */
  return (color->ch[0] * 3) + (color->ch[1] * 4) + color->ch[2];
}

static void sum_histograms(const Histogram *hist_in, Histogram *hist_accum) {
  int element_index = 0;

  hist_accum->n_samples += hist_in->n_samples;

  for (element_index = 0; element_index < INTENSITY_MAX; element_index++) {
    hist_accum->c[element_index] += hist_in->c[element_index];
  }
}

static void histogram_calc_bounds(Histogram *hist, int crop_pct) {
  enum { CROP_SCALE = 1024, PERCENT_SCALE = 100 };
  int64_t pixels_crop = 0;
  int element_index = 0;
  int threshold = 0;

  pixels_crop =
      (hist->n_samples * (((int64_t)crop_pct * CROP_SCALE) / PERCENT_SCALE)) /
      CROP_SCALE;

  /* Find lower bound */

  for (element_index = 0, threshold = (int)(pixels_crop);
       element_index < INTENSITY_MAX;
       element_index++) {
    threshold -= hist->c[element_index];
    if (threshold <= 0) {
      break;
    }
  }

  hist->min = element_index;

  /* Find upper bound */

  for (element_index = INTENSITY_MAX - 1, threshold = (int)(pixels_crop);
       element_index >= 0;
       element_index--) {
    threshold -= hist->c[element_index];
    if (threshold <= 0) {
      break;
    }
  }

  hist->max = element_index;
}

typedef struct {
  int minimum;
  int factor;
} ChannelNormalization;

static int16_t normalize_ch(uint8_t value, ChannelNormalization normalization) {
  int target_value = value;

  target_value -= normalization.minimum;
  target_value *= normalization.factor;
  target_value /= FIXED_MULT;

  target_value = CLAMP(target_value, 0, 255);
  return (int16_t)(target_value);
}

static void normalize_rgb(const PrepareContext *ctx, const BatchInfo *batch) {
  const Histogram *hist = &ctx->hist;
  int width = ctx->dest_width;
  Pixel *first_pixel = NULL;
  Pixel *last_pixel = NULL;

  /* Make sure range is more or less sane */

  if (hist->min == hist->max) {
    return;
  }

  /* Adjust intensities */

  ChannelNormalization normalization = {
      .minimum = hist->min / INTENSITY_SCALE,
      .factor = ((INTENSITY_MAX - 1) * FIXED_MULT) / (hist->max - hist->min),
  };

  first_pixel = ctx->dest_pixels + ((ptrdiff_t)batch->first_row * width);
  last_pixel = first_pixel + ((ptrdiff_t)batch->n_rows * width);

  for (; first_pixel < last_pixel; first_pixel++) {
    first_pixel->col.ch[0] =
        (uint8_t)normalize_ch(first_pixel->col.ch[0], normalization);
    first_pixel->col.ch[1] =
        (uint8_t)normalize_ch(first_pixel->col.ch[1], normalization);
    first_pixel->col.ch[2] =
        (uint8_t)normalize_ch(first_pixel->col.ch[2], normalization);
  }
}

static const float SATURATION_WEIGHTS[] = {0.299F, 0.587F, 0.144F};

static void boost_saturation_rgb(Color *col) {
  int channel[3];
  float red = (float)col->ch[0];
  float green = (float)col->ch[1];
  float blue = (float)col->ch[2];
  float percentile = sqrtf((red * red * SATURATION_WEIGHTS[0]) +
                           (green * green * SATURATION_WEIGHTS[1]) +
                           (blue * blue * SATURATION_WEIGHTS[2]));

  channel[0] = (int)(percentile + (((float)col->ch[0] - percentile) * 2));
  channel[1] = (int)(percentile + (((float)col->ch[1] - percentile) * 2));
  channel[2] = (int)(percentile + (((float)col->ch[2] - percentile) * 2));

  col->ch[0] = (uint8_t)(CLAMP(channel[0], 0, 255));
  col->ch[1] = (uint8_t)(CLAMP(channel[1], 0, 255));
  col->ch[2] = (uint8_t)(CLAMP(channel[2], 0, 255));
}

typedef struct {
  int width;
  int height;
  int stride;
} GrainGeometry;

typedef struct {
  const ColorAccum *input;
  ColorAccum *output[4];
} GrainError;

static bool grain_has_visible_pixels(const Pixel *origin, GrainGeometry grain) {
  for (int row = 0; row < grain.height; ++row) {
    const Pixel *pixels = origin + ((ptrdiff_t)row * grain.stride);
    for (int column = 0; column < grain.width; ++column) {
      if (pixels[column].col.ch[3] != 0) {
        return true;
      }
    }
  }
  return false;
}

static void apply_grain_error(Pixel *origin,
                              GrainGeometry grain,
                              const ColorAccum *input,
                              ColorAccum *accum,
                              ColorAccum *residual) {
  for (int row = 0; row < grain.height; ++row) {
    Pixel *pixels = origin + ((ptrdiff_t)row * grain.stride);
    for (int column = 0; column < grain.width; ++column) {
      for (int channel = 0; channel < 3; ++channel) {
        Color *color = &pixels[column].col;
        int16_t sum = (int16_t)(color->ch[channel] + input->ch[channel]);
        int clamped = CLAMP(sum, 0, UINT8_MAX);
        residual->ch[channel] =
            (int16_t)(residual->ch[channel] + (sum - clamped));
        color->ch[channel] = (uint8_t)clamped;
        accum->ch[channel] = (int16_t)(accum->ch[channel] + clamped);
      }
    }
  }
}

static void fs_dither_grain(const PrepareContext *ctx,
                            Pixel *origin,
                            GrainError grain_error) {
  enum { DIFFUSION_WEIGHT_SUM = 16 };
  const int weights[] = {7, 1, 5, 3};
  const Dither *dither = ctx->dither;
  const GrainGeometry grain = {
      .width = 1 << dither->grain_width_shift,
      .height = 1 << dither->grain_height_shift,
      .stride = ctx->dest_width,
  };

  /* Keep fully transparent padding flat. */
  if (!grain_has_visible_pixels(origin, grain)) {
    return;
  }

  const int grain_shift =
      dither->grain_width_shift + dither->grain_height_shift;
  ColorAccum residual = {0};
  ColorAccum accum = {0};
  Color average = {.ch = {0, 0, 0, UINT8_MAX}};
  apply_grain_error(origin, grain, grain_error.input, &accum, &residual);

  for (int channel = 0; channel < 3; ++channel) {
    average.ch[channel] = (uint8_t)(accum.ch[channel] >> grain_shift);
  }
  int pen =
      palette_lookup_nearest(ctx->palette, ctx->color_space, &average, NULL);
  const Color *color = palette_get_color(ctx->palette, ctx->color_space, pen);

  for (int channel = 0; channel < 3; ++channel) {
    const float error =
        (float)(residual.ch[channel] >> grain_shift) +
        ((float)(average.ch[channel] - color->ch[channel]) * dither->intensity);
    int16_t next_error =
        (int16_t)CLAMP(error, (float)INT16_MIN, (float)INT16_MAX);
    for (size_t neighbor = 0; neighbor < sizeof(weights) / sizeof(weights[0]);
         ++neighbor) {
      int16_t *target = &grain_error.output[neighbor]->ch[channel];
      const int delta = (next_error * weights[neighbor]) / DIFFUSION_WEIGHT_SUM;
      *target = (int16_t)CLAMP(*target + delta, INT16_MIN, INT16_MAX);
    }
  }
}

static void convert_rgb_to_din99d(const PrepareContext *ctx,
                                  const BatchInfo *batch) {
  Pixel *pixel =
      ctx->dest_pixels + ((ptrdiff_t)batch->first_row * ctx->dest_width);
  Pixel *end = pixel + ((ptrdiff_t)batch->n_rows * ctx->dest_width);
  for (; pixel < end; pixel++) {
    color_rgb_to_din99d(&pixel->col, &pixel->col);
  }
}

static void simple_dither(const PrepareContext *ctx, const BatchInfo *batch) {
  Pixel *pixel =
      ctx->dest_pixels + ((ptrdiff_t)batch->first_row * ctx->dest_width);
  for (int row = batch->first_row; row < batch->first_row + batch->n_rows;
       ++row) {
    for (int column = 0; column < ctx->dest_width; ++column) {
      pixel->col = dither_color(ctx->dither, pixel->col, column, row);
      pixel++;
    }
  }
}

static void diffuse_grain_row(const PrepareContext *ctx,
                              int row,
                              ColorAccum *error_row[2]) {
  const Dither *dither = ctx->dither;
  Pixel *pixels = ctx->dest_pixels;
  Pixel *pixel = NULL;
  const int width = ctx->dest_width;
  const int grain_width = 1 << dither->grain_width_shift;
  const int width_grains = width >> dither->grain_width_shift;
  int column = 0;

  if (!(row & 1)) {
    /* --- Forwards pass --- */

    pixel = pixels + (((ptrdiff_t)row << dither->grain_height_shift) * width);

    /* Leftmost */
    fs_dither_grain(ctx,
                    pixel,
                    (GrainError){.input = error_row[0],
                                 .output = {error_row[0] + 1,
                                            error_row[1] + 1,
                                            error_row[1],
                                            error_row[1] + 1}});

    if (width_grains >= 2) {
      pixel += grain_width;

      for (column = 1; ((column + 1) << dither->grain_width_shift) < width;
           column++) {
        fs_dither_grain(ctx,
                        pixel,
                        (GrainError){.input = error_row[0] + column,
                                     .output = {error_row[0] + column + 1,
                                                error_row[1] + column + 1,
                                                error_row[1] + column,
                                                error_row[1] + column - 1}});
        pixel += grain_width;
      }

      /* Rightmost */
      fs_dither_grain(ctx,
                      pixel,
                      (GrainError){.input = error_row[0] + column,
                                   .output = {error_row[1] + column,
                                              error_row[1] + column,
                                              error_row[1] + column - 1,
                                              error_row[1] + column - 1}});
    }
  } else {
    /* --- Backwards pass --- */

    if (width_grains >= 2) {
      pixel = pixels +
              (((ptrdiff_t)row << dither->grain_height_shift) * width) + width -
              grain_width;

      /* Rightmost */
      fs_dither_grain(
          ctx,
          pixel,
          (GrainError){.input = error_row[0] + width_grains - 1,
                       .output = {error_row[0] + width_grains - 2,
                                  error_row[1] + width_grains - 2,
                                  error_row[1] + width_grains - 1,
                                  error_row[1] + width_grains - 2}});

      pixel -= grain_width;

      for (column = width_grains - 2; column > 0; column--) {
        fs_dither_grain(ctx,
                        pixel,
                        (GrainError){.input = error_row[0] + column,
                                     .output = {error_row[0] + column - 1,
                                                error_row[1] + column - 1,
                                                error_row[1] + column,
                                                error_row[1] + column + 1}});
        pixel -= grain_width;
      }
    } else {
      pixel = pixels + (((ptrdiff_t)row << dither->grain_height_shift) * width);
    }

    /* Leftmost */
    fs_dither_grain(ctx,
                    pixel,
                    (GrainError){.input = error_row[0],
                                 .output = {error_row[1],
                                            error_row[1],
                                            error_row[1] + 1,
                                            error_row[1] + 1}});
  }
}

static void fs_dither(const PrepareContext *ctx, const BatchInfo *batch) {
  const Dither *dither = ctx->dither;
  const int width_grains = ctx->dest_width >> dither->grain_width_shift;
  const int grain_height = 1 << dither->grain_height_shift;
  const int first_row = batch->first_row >> dither->grain_height_shift;
  const int n_rows = batch->n_rows >> dither->grain_height_shift;
  const size_t stride = (size_t)width_grains + 2U;

  assert(ctx->dest_width % (1 << dither->grain_width_shift) == 0);
  assert(batch->first_row % grain_height == 0);
  assert(batch->n_rows % grain_height == 0);

  /* Each error row has its own padding on both sides. */
  ColorAccum *errors = allocate_array(stride * 2U, sizeof(*errors), true);
  ColorAccum *error_row[2] = {errors + 1, errors + stride + 1};

  for (int row = first_row; row < first_row + n_rows; ++row) {
    memset(error_row[1] - 1, 0, stride * sizeof(*errors));
    diffuse_grain_row(ctx, row, error_row);

    ColorAccum *previous = error_row[0];
    error_row[0] = error_row[1];
    error_row[1] = previous;
  }

  free(errors);
}

static void prepare_pixels_1_inner(PreparePixelsBatch1Ret *ret,
                                   PrepareContext *prep_ctx,
                                   const uint8_t *data_p,
                                   Pixel *pixel_out) {
  Color *col = &pixel_out->col;

  col->ch[0] = data_p[0];
  col->ch[1] = data_p[1];
  col->ch[2] = data_p[2];
  col->ch[3] = data_p[3];

  ret->have_alpha = ret->have_alpha || col->ch[3] != UINT8_MAX;

  if (col->ch[3] == 0) {
    /* Make sure transparency carries BG color for correct alpha
     * thresholding. */
    col->ch[0] = prep_ctx->bg_color_rgb.ch[0];
    col->ch[1] = prep_ctx->bg_color_rgb.ch[1];
    col->ch[2] = prep_ctx->bg_color_rgb.ch[2];
  }

  if (prep_ctx->preprocessing_enabled &&
      (prep_ctx->palette_type == PALETTE_TYPE_FIXED_16 ||
       prep_ctx->palette_type == PALETTE_TYPE_FIXED_8)) {
    boost_saturation_rgb(col);
  }

  /* Build histogram */
  if (col->ch[3] > UINT8_MAX / 2) {
    int value = rgb_to_intensity_fast(col);
    ret->hist.c[value]++;
    ret->hist.n_samples++;
  }
}

static void prepare_pixels_1_worker_nearest(BatchInfo *batch, void *context) {
  PrepareContext *prep_ctx = context;
  Pixel *pixel = NULL;
  int dest_y = 0;
  int pixel_x = 0;
  int pixel_y = 0;
  int x_inc = 0;
  int y_inc = 0;
  const uint8_t *data = NULL;
  int n_rows = 0;
  int rowstride = 0;
  PreparePixelsBatch1Ret *ret = NULL;

  ret = allocate_array((size_t)(1), sizeof(PreparePixelsBatch1Ret), true);
  batch->ret_p = ret;

  dest_y = batch->first_row;
  data = prep_ctx->src_pixels;
  n_rows = batch->n_rows;
  rowstride = prep_ctx->src_rowstride;

  x_inc = (prep_ctx->src_width * FIXED_MULT) / (prep_ctx->dest_width);
  y_inc = (prep_ctx->src_height * FIXED_MULT) / (prep_ctx->dest_height);

  pixel = prep_ctx->dest_pixels + ((ptrdiff_t)dest_y * prep_ctx->dest_width);

  for (pixel_y = dest_y; pixel_y < dest_y + n_rows; pixel_y++) {
    const uint8_t *data_row_p = NULL;

    data_row_p =
        data + (((ptrdiff_t)(pixel_y * y_inc) / FIXED_MULT) * rowstride);

    for (pixel_x = 0; pixel_x < prep_ctx->dest_width; pixel_x++) {
      const uint8_t *data_p =
          data_row_p + (((ptrdiff_t)(pixel_x * x_inc) / FIXED_MULT) * 4);
      prepare_pixels_1_inner(ret, prep_ctx, data_p, pixel++);
    }
  }
}

static void prepare_pixels_1_worker_smooth(BatchInfo *batch, void *context) {
  PrepareContext *prep_ctx = context;
  Pixel *pixel = NULL;
  Pixel *pixel_max = NULL;
  uint8_t *scaled_data = NULL;
  const uint8_t *data_p = NULL;
  PreparePixelsBatch1Ret *ret = NULL;

  ret = allocate_array((size_t)(1), sizeof(PreparePixelsBatch1Ret), true);
  batch->ret_p = ret;

  scaled_data = allocate_array(((size_t)prep_ctx->dest_width *
                                (size_t)(batch->n_rows) * sizeof(uint32_t)),
                               1U,
                               false);
  scale_batch_full(
      prep_ctx->scale_ctx, scaled_data, batch->first_row, batch->n_rows);

  data_p = scaled_data;
  pixel = prep_ctx->dest_pixels +
          ((size_t)batch->first_row * (size_t)(prep_ctx->dest_width));
  pixel_max = pixel + ((size_t)(batch->n_rows) * (size_t)prep_ctx->dest_width);

  while (pixel < pixel_max) {
    prepare_pixels_1_inner(ret, prep_ctx, data_p, pixel++);
    data_p += 4;
  }

  free(scaled_data);
}

static void pass_1_post(BatchInfo *batch, void *context) {
  PrepareContext *prep_ctx = context;
  PreparePixelsBatch1Ret *ret = batch->ret_p;

  if (prep_ctx->preprocessing_enabled) {
    sum_histograms(&ret->hist, &prep_ctx->hist);
  }

  prep_ctx->have_alpha = prep_ctx->have_alpha || ret->have_alpha;
  free(ret);
}

static void prepare_pixels_pass_1(PrepareContext *prep_ctx) {
  BatchFunction batch_func = NULL;

  /* First pass
   * ----------
   *
   * - Scale and convert pixel format
   * - Apply local preprocessing like saturation boost (optional)
   * - Generate histogram for later passes (e.g. for normalization)
   * - Figure out if we have alpha transparency
   */

  batch_func = ((prep_ctx->work_factor_int < 3 &&
                 prep_ctx->src_pixel_type == PIXEL_RGBA8_UNASSOCIATED)
                    ? prepare_pixels_1_worker_nearest
                    : prepare_pixels_1_worker_smooth);

  render_batches((BatchRequest){.context = prep_ctx,
                                .process = batch_func,
                                .finish = pass_1_post,
                                .rows = prep_ctx->dest_height,
                                .batch_count = resolve_render_thread_count(),
                                .unit = 1});

  /* Generate final histogram */
  if (prep_ctx->preprocessing_enabled) {
    switch (prep_ctx->palette_type) {
      case PALETTE_TYPE_FIXED_16:
        histogram_calc_bounds(&prep_ctx->hist, INDEXED_16_CROP_PCT);
        break;
      case PALETTE_TYPE_FIXED_8:
        histogram_calc_bounds(&prep_ctx->hist, INDEXED_8_CROP_PCT);
        break;
      case PALETTE_TYPE_DYNAMIC_256:
      case PALETTE_TYPE_FIXED_256:
      case PALETTE_TYPE_FIXED_240:
      case PALETTE_TYPE_FIXED_FGBG:
      default:
        histogram_calc_bounds(&prep_ctx->hist, INDEXED_2_CROP_PCT);
        break;
    }
  }
}

static void composite_alpha_on_bg(const PrepareContext *ctx,
                                  const BatchInfo *batch) {
  Color bg_color = ctx->bg_color_rgb;
  Pixel *first_pixel =
      ctx->dest_pixels + ((size_t)batch->first_row * (size_t)ctx->dest_width);
  Pixel *last_pixel =
      first_pixel + ((size_t)batch->n_rows * (size_t)ctx->dest_width);

  /* FIXME: This is slow and bad. We should fix it with a new Scalescale
   * compositing mode. */

  for (; first_pixel < last_pixel; first_pixel++) {
    first_pixel->col.ch[0] =
        (uint8_t)((first_pixel->col.ch[0] * (uint32_t)first_pixel->col.ch[3] +
                   bg_color.ch[0] *
                       (UINT8_MAX - (uint32_t)first_pixel->col.ch[3])) /
                  UINT8_MAX);
    first_pixel->col.ch[1] =
        (uint8_t)((first_pixel->col.ch[1] * (uint32_t)first_pixel->col.ch[3] +
                   bg_color.ch[1] *
                       (UINT8_MAX - (uint32_t)first_pixel->col.ch[3])) /
                  UINT8_MAX);
    first_pixel->col.ch[2] =
        (uint8_t)((first_pixel->col.ch[2] * (uint32_t)first_pixel->col.ch[3] +
                   bg_color.ch[2] *
                       (UINT8_MAX - (uint32_t)first_pixel->col.ch[3])) /
                  UINT8_MAX);
  }
}

static void prepare_pixels_2_worker(BatchInfo *batch, void *context) {
  PrepareContext *prep_ctx = context;
  if (prep_ctx->preprocessing_enabled &&
      (prep_ctx->palette_type == PALETTE_TYPE_FIXED_16 ||
       prep_ctx->palette_type == PALETTE_TYPE_FIXED_8 ||
       prep_ctx->palette_type == PALETTE_TYPE_FIXED_FGBG)) {
    normalize_rgb(prep_ctx, batch);
  }

  if (prep_ctx->have_alpha) {
    composite_alpha_on_bg(prep_ctx, batch);
  }

  DitherMode mode = prep_ctx->dither->mode;
  if (mode == DITHER_MODE_ORDERED || mode == DITHER_MODE_NOISE) {
    simple_dither(prep_ctx, batch);
  }
  if (prep_ctx->color_space == COLOR_SPACE_DIN99D) {
    convert_rgb_to_din99d(prep_ctx, batch);
  }
  if (mode == DITHER_MODE_DIFFUSION) {
    fs_dither(prep_ctx, batch);
  }
}

static bool need_pass_2(PrepareContext *prep_ctx) {
  if ((prep_ctx->preprocessing_enabled &&
       (prep_ctx->palette_type == PALETTE_TYPE_FIXED_16 ||
        prep_ctx->palette_type == PALETTE_TYPE_FIXED_8 ||
        prep_ctx->palette_type == PALETTE_TYPE_FIXED_FGBG)) ||
      prep_ctx->have_alpha || prep_ctx->color_space == COLOR_SPACE_DIN99D ||
      prep_ctx->dither->mode != DITHER_MODE_NONE) {
    return true;
  }

  return false;
}

static void prepare_pixels_pass_2(PrepareContext *prep_ctx) {
  int n_batches = 0;
  int batch_unit = 1;

  /* Second pass
   * -----------
   *
   * - Normalization (optional)
   * - Dithering (optional)
   * - Color space conversion; DIN99d (optional)
   */

  if (!need_pass_2(prep_ctx)) {
    return;
  }

  n_batches = resolve_render_thread_count();

  /* Floyd-Steinberg diffusion needs the batch size to be a multiple of the
   * grain height. It also needs to run in a single thread to propagate the
   * quantization error correctly. */
  if (prep_ctx->dither->mode == DITHER_MODE_DIFFUSION) {
    n_batches = 1;
    batch_unit = 1 << prep_ctx->dither->grain_height_shift;
  }

  render_batches((BatchRequest){.context = prep_ctx,
                                .process = prepare_pixels_2_worker,
                                .finish = NULL,
                                .rows = prep_ctx->dest_height,
                                .batch_count = n_batches,
                                .unit = batch_unit});
}

void prepare_pixel_data_for_symbols(SymbolPixelRequest request) {
  PrepareContext prep_ctx = {0};

  /* Convert the destination dimensions from symbol matrix geometry to real
   * geometry (just for the calculation) for correct image sizing. */
  PixelRect placement = tuck_and_align((ImageLayout){
      .source = {.width = request.src_width, .height = request.src_height},
      .destination = {.width = (request.dest_width / SYMBOL_WIDTH_PIXELS) *
                               request.cell_width,
                      .height = (request.dest_height / SYMBOL_HEIGHT_PIXELS) *
                                request.cell_height},
      .alignment = {.horizontal = request.halign,
                    .vertical = request.valign,
                    .tuck = request.tuck},
  });

  /* Rounding the placement edges to cell boundaries prevents artifacts
   * in the first/last row/col containing the actual image,
   * when tuck == FIT or SHRINK_TO_FIT. */

  /* First image row/col rounds *down* to the nearest cell boundary. */
  placement.x -= placement.x % request.cell_width;
  placement.y -= placement.y % request.cell_height;

  /* Last image row/col rounds *up* to the nearest cell boundary.
   *
   * Note: If the left/top edge is on a cell boundary (which it already is),
   * and the width/height is a multiple of the cell width/height,
   * then the right/bottom edge is also on a cell boundary. */
  placement.width =
      round_up_to_multiple_of(placement.width, request.cell_width);
  placement.height =
      round_up_to_multiple_of(placement.height, request.cell_height);

  /* Convert the placement dimensions from real geometry to symbol matrix
   * geometry. */
  placement.x = (placement.x / request.cell_width) * SYMBOL_WIDTH_PIXELS;
  placement.y = (placement.y / request.cell_height) * SYMBOL_HEIGHT_PIXELS;
  placement.width =
      (placement.width / request.cell_width) * SYMBOL_WIDTH_PIXELS;
  placement.height =
      (placement.height / request.cell_height) * SYMBOL_HEIGHT_PIXELS;

  prep_ctx.palette = request.palette;
  prep_ctx.dither = request.dither;
  prep_ctx.color_space = request.color_space;
  prep_ctx.preprocessing_enabled = request.preprocessing_enabled;
  prep_ctx.work_factor_int = request.work_factor;

  prep_ctx.palette_type = palette_get_type(request.palette);
  prep_ctx.bg_color_rgb =
      *palette_get_color(request.palette, COLOR_SPACE_RGB, PALETTE_INDEX_BG);

  prep_ctx.src_pixel_type = request.src_pixel_type;
  prep_ctx.src_pixels = request.src_pixels;
  prep_ctx.src_width = request.src_width;
  prep_ctx.src_height = request.src_height;
  prep_ctx.src_rowstride = request.src_rowstride;

  prep_ctx.dest_pixels = request.dest_pixels;
  prep_ctx.dest_width = request.dest_width;
  prep_ctx.dest_height = request.dest_height;

  prep_ctx.scale_ctx = scale_new_full((ScaleRequest){
      .src_pixels = prep_ctx.src_pixels,
      .src_pixel_type = (ScalePixelType)prep_ctx.src_pixel_type,
      .src_width = (uint32_t)(prep_ctx.src_width),
      .src_height = (uint32_t)(prep_ctx.src_height),
      .src_rowstride = (uint32_t)(prep_ctx.src_rowstride),
      .color_pixel = NULL,
      .color_pixel_type = SCALE_PIXEL_RGBA8_UNASSOCIATED,
      .dest_pixels = NULL,
      .dest_pixel_type = SCALE_PIXEL_RGBA8_UNASSOCIATED,
      .dest_width = (uint32_t)(prep_ctx.dest_width),
      .dest_height = (uint32_t)(prep_ctx.dest_height),
      .dest_rowstride =
          (uint32_t)((unsigned long)(prep_ctx.dest_width) * sizeof(uint32_t)),
      .placement_x = placement.x * SCALE_SUBPIXEL_MUL,
      .placement_y = placement.y * SCALE_SUBPIXEL_MUL,
      .placement_width = (uint32_t)placement.width * SCALE_SUBPIXEL_MUL,
      .placement_height = (uint32_t)placement.height * SCALE_SUBPIXEL_MUL,
      .composite_op = SCALE_COMPOSITE_SRC_CLEAR_DEST,
      .flags = SCALE_NO_FLAGS,
      .post_row_func = NULL,
      .user_data = &prep_ctx});

  prepare_pixels_pass_1(&prep_ctx);
  prepare_pixels_pass_2(&prep_ctx);

  scale_destroy(prep_ctx.scale_ctx);
}

void sort_pixel_index_by_channel(uint8_t *index,
                                 const Pixel *pixels,
                                 int channel) {
  size_t offsets[UINT8_MAX + 1U] = {0};

  assert(channel >= 0 && (size_t)channel < sizeof(pixels[0].col.ch) /
                                               sizeof(pixels[0].col.ch[0]));

  for (int pixel = 0; pixel < SYMBOL_N_PIXELS; ++pixel) {
    ++offsets[pixels[pixel].col.ch[channel]];
  }

  size_t start = 0U;
  for (size_t value = 0U; value < sizeof(offsets) / sizeof(offsets[0]);
       ++value) {
    const size_t count = offsets[value];
    offsets[value] = start;
    start += count;
  }
  for (int pixel = 0; pixel < SYMBOL_N_PIXELS; ++pixel) {
    index[offsets[pixels[pixel].col.ch[channel]]++] = (uint8_t)pixel;
  }
}
