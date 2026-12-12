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

#include "internal/indexed-image.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "internal/batch.h"
#include "internal/color-hash.h"
#include "internal/color.h"
#include "internal/dither.h"
#include "internal/math-util.h"
#include "internal/palette.h"
#include "render-threads.h"
#include "renderer-support.h"
#include "scaler/scale.h"
#include "support.h"

enum { ALPHA_LOOKUP_COUNT = UINT8_MAX + 1 };
static const uint32_t SIXEL_COLOR_HASH_MASK = UINT32_C(0xfefefe00);
typedef struct {
  IndexedImage *indexed_image;
  ColorSpace color_space;
  PixelType src_pixel_type;
  const void *src_pixels;
  int src_width, src_height, src_rowstride;
  int dest_width, dest_height;
  float quality;

  ScaleCtx *scale_ctx;
  uint32_t *scaled_data;

  /* BG color with alpha multiplier 255-0 */
  uint32_t bg_color_lut[ALPHA_LOOKUP_COUNT];
} DrawPixelsCtx;

static void gen_color_lut_rgba8(uint32_t *color_lut, Color col) {
  int element_index = 0;

  for (element_index = 0; element_index < ALPHA_LOOKUP_COUNT; element_index++) {
    Color ncol;

    ncol.ch[0] =
        (uint8_t)((col.ch[0] * (UINT8_MAX - element_index)) / UINT8_MAX);
    ncol.ch[1] =
        (uint8_t)((col.ch[1] * (UINT8_MAX - element_index)) / UINT8_MAX);
    ncol.ch[2] =
        (uint8_t)((col.ch[2] * (UINT8_MAX - element_index)) / UINT8_MAX);
    ncol.ch[3] = 0;

    color8_store_to_rgba8(ncol, &color_lut[element_index]);
  }
}

static void post_scale_row(void *row_inout, int width, void *user_data) {
  const DrawPixelsCtx *ctx = user_data;
  uint32_t *row_inout_u32 = row_inout;
  uint32_t *row_inout_end = row_inout_u32 + width;

  /* Composite on solid background color */

  for (; row_inout_u32 < row_inout_end; row_inout_u32++) {
    Color color = color8_fetch_from_rgba8(row_inout_u32);
    *row_inout_u32 += ctx->bg_color_lut[color.ch[3]];
  }
}

/* The palette's background color, opaque and in RGB */
static Color get_bg_color(const Palette *palette) {
  Color background =
      *palette_get_color(palette, COLOR_SPACE_RGB, PALETTE_INDEX_BG);

  background.ch[3] = UINT8_MAX;
  return background;
}

static void draw_pixels_pass_1_worker(BatchInfo *batch, void *context) {
  const DrawPixelsCtx *ctx = context;
  scale_batch_full(ctx->scale_ctx,
                   ctx->scaled_data +
                       ((size_t)ctx->dest_width * (size_t)(batch->first_row)),
                   batch->first_row,
                   batch->n_rows);
}

static int quantize_pixel(const Palette *palette,
                          ColorSpace color_space,
                          ColorHash *color_hash,
                          Color color) {
  Color cached_color;
  int index = 0;

  if ((int)(color.ch[3]) < palette_get_alpha_threshold(palette)) {
    return palette_get_transparent_index(palette);
  }

  /* Fully transparent must carry the BG color for alpha thresholding */
  if (color.ch[3] == 0) {
    color = get_bg_color(palette);
  }

  /* Sixel color resolution is only slightly less than 7 bits per channel,
   * so eliminate the low-order bits to get better hash performance. Also
   * mask out the alpha channel. */
  cached_color = color8_from_u32(color8_to_u32(color) &
                                 renderer_from_be32(SIXEL_COLOR_HASH_MASK));

  index = color_hash_lookup(color_hash, color8_to_u32(cached_color));

  if (index < 0) {
    if (color_space == COLOR_SPACE_DIN99D) {
      color_rgb_to_din99d(&color, &color);
    }

    index = palette_lookup_nearest(palette, color_space, &color, NULL) -
            palette_get_first_color(palette);

    /* Don't insert transparent pixels, since color hash does not store
     * transparency */
    if (index != palette_get_transparent_index(palette)) {
      color_hash_replace(
          color_hash, color8_to_u32(cached_color), (uint8_t)(index));
    }
  }

  return index;
}

static int quantize_pixel_with_error(const Palette *palette,
                                     ColorSpace color_space,
                                     Color color,
                                     ColorAccum *error_inout) {
  int index = 0;

  if ((int)(color.ch[3]) < palette_get_alpha_threshold(palette)) {
    int element_index = 0;

    /* Don't propagate error across transparency */
    for (element_index = 0; element_index < 4; element_index++) {
      error_inout->ch[element_index] = 0;
    }

    return palette_get_transparent_index(palette);
  }

  if (color.ch[3] == 0) {
    color = get_bg_color(palette);
  }

  if (color_space == COLOR_SPACE_DIN99D) {
    color_rgb_to_din99d(&color, &color);
  }

  index = palette_lookup_with_error(palette, color_space, color, error_inout) -
          palette_get_first_color(palette);

  return index;
}

static void draw_pixels_pass_2_nodither(BatchInfo *batch,
                                        const DrawPixelsCtx *ctx,
                                        ColorHash *chash) {
  const uint32_t *src_p = NULL;
  uint8_t *dest_p = NULL;
  uint8_t *dest_end_p = NULL;

  src_p =
      ctx->scaled_data + ((size_t)ctx->dest_width * (size_t)(batch->first_row));
  dest_p = ctx->indexed_image->pixels +
           ((size_t)ctx->dest_width * (size_t)(batch->first_row));
  dest_end_p = dest_p + ((size_t)ctx->dest_width * (size_t)(batch->n_rows));

  for (; dest_p < dest_end_p; src_p++, dest_p++) {
    Color col;
    int index = 0;

    col = color8_fetch_from_rgba8(src_p);
    index = quantize_pixel(
        &ctx->indexed_image->palette, ctx->color_space, chash, col);
    *dest_p = (uint8_t)(index);
  }
}

static void draw_pixels_pass_2_dither(BatchInfo *batch,
                                      const DrawPixelsCtx *ctx,
                                      ColorHash *chash) {
  const uint32_t *src_p = NULL;
  uint8_t *dest_p = NULL;
  uint8_t *dest_end_p = NULL;
  int column = 0;
  int row = 0;

  src_p =
      ctx->scaled_data + ((size_t)ctx->dest_width * (size_t)(batch->first_row));
  dest_p = ctx->indexed_image->pixels +
           ((size_t)ctx->dest_width * (size_t)(batch->first_row));
  dest_end_p = dest_p + ((size_t)ctx->dest_width * (size_t)(batch->n_rows));

  column = 0;
  row = batch->first_row;

  for (; dest_p < dest_end_p; src_p++, dest_p++) {
    Color col;
    int index = 0;

    col = color8_fetch_from_rgba8(src_p);
    col = dither_color(&ctx->indexed_image->dither, col, column, row);
    index = quantize_pixel(
        &ctx->indexed_image->palette, ctx->color_space, chash, col);
    *dest_p = (uint8_t)(index);

    if (++column >= ctx->dest_width) {
      column = 0;
      row++;
    }
  }
}

typedef struct {
  ColorAccum *forward;
  ColorAccum *next_forward;
  ColorAccum *next_same;
  ColorAccum *next_back;
} DiffusionNeighbors;

static const int DIFFUSION_WEIGHTS[] = {7, 1, 5, 3};

static void distribute_error(ColorAccum error,
                             DiffusionNeighbors neighbors,
                             float intensity) {
  ColorAccum *const targets[] = {
      neighbors.forward,
      neighbors.next_forward,
      neighbors.next_same,
      neighbors.next_back,
  };

  for (int channel = 0; channel < 3; ++channel) {
    for (size_t index = 0; index < sizeof(targets) / sizeof(targets[0]);
         ++index) {
      int16_t *component = &targets[index]->ch[channel];
      const float delta =
          (float)(error.ch[channel] * DIFFUSION_WEIGHTS[index]) * intensity;
      *component = (int16_t)CLAMP(
          (float)*component + delta, (float)INT16_MIN, (float)INT16_MAX);
    }
  }
}

static uint8_t fs_dither_pixel(const DrawPixelsCtx *ctx,
                               const uint32_t *inpixel_p,
                               ColorAccum error_in,
                               DiffusionNeighbors neighbors) {
  Color col = color8_fetch_from_rgba8(inpixel_p);
  uint8_t index = 0;

  if (col.ch[3] == 0) {
    /* Keep transparency flat (for padding + alpha threshold) */
    col = get_bg_color(&ctx->indexed_image->palette);
    col.ch[3] = 0;
    memset(&error_in, 0, sizeof(error_in));
    return (uint8_t)quantize_pixel_with_error(
        &ctx->indexed_image->palette, ctx->color_space, col, &error_in);
  }

  index = (uint8_t)quantize_pixel_with_error(
      &ctx->indexed_image->palette, ctx->color_space, col, &error_in);
  distribute_error(error_in, neighbors, ctx->indexed_image->dither.intensity);
  return index;
}

static void fs_dither_row(const DrawPixelsCtx *ctx,
                          const uint32_t *inrow_p,
                          uint8_t *outrow_p,
                          ColorAccum *error_row,
                          ColorAccum *next_error_row,
                          int row) {
  int width = ctx->dest_width;
  int column = 0;

  if (width == 1) {
    *outrow_p =
        fs_dither_pixel(ctx,
                        inrow_p,
                        *error_row,
                        (DiffusionNeighbors){.forward = next_error_row,
                                             .next_forward = next_error_row,
                                             .next_same = next_error_row,
                                             .next_back = next_error_row});
    return;
  }

  if (row & 1) {
    /* Forwards pass */

    outrow_p[0] =
        fs_dither_pixel(ctx,
                        &inrow_p[0],
                        error_row[0],
                        (DiffusionNeighbors){.forward = &error_row[1],
                                             .next_forward = &next_error_row[1],
                                             .next_same = &next_error_row[0],
                                             .next_back = &next_error_row[1]});

    for (column = 1; column < width - 1; column++) {
      outrow_p[column] = fs_dither_pixel(
          ctx,
          &inrow_p[column],
          error_row[column],
          (DiffusionNeighbors){.forward = &error_row[column + 1],
                               .next_forward = &next_error_row[column + 1],
                               .next_same = &next_error_row[column],
                               .next_back = &next_error_row[column - 1]});
    }

    outrow_p[column] = fs_dither_pixel(
        ctx,
        &inrow_p[column],
        error_row[column],
        (DiffusionNeighbors){.forward = &next_error_row[column],
                             .next_forward = &next_error_row[column],
                             .next_same = &next_error_row[column - 1],
                             .next_back = &next_error_row[column - 1]});
  } else {
    /* Backwards pass */

    column = width - 1;

    outrow_p[column] = fs_dither_pixel(
        ctx,
        &inrow_p[column],
        error_row[column],
        (DiffusionNeighbors){.forward = &error_row[column - 1],
                             .next_forward = &next_error_row[column - 1],
                             .next_same = &next_error_row[column],
                             .next_back = &next_error_row[column - 1]});

    for (column--; column >= 1; column--) {
      outrow_p[column] = fs_dither_pixel(
          ctx,
          &inrow_p[column],
          error_row[column],
          (DiffusionNeighbors){.forward = &error_row[column - 1],
                               .next_forward = &next_error_row[column - 1],
                               .next_same = &next_error_row[column],
                               .next_back = &next_error_row[column + 1]});
    }

    outrow_p[0] =
        fs_dither_pixel(ctx,
                        &inrow_p[0],
                        error_row[0],
                        (DiffusionNeighbors){.forward = &next_error_row[0],
                                             .next_forward = &next_error_row[0],
                                             .next_same = &next_error_row[1],
                                             .next_back = &next_error_row[1]});
  }
}

static void draw_pixels_pass_2_fs(BatchInfo *batch, const DrawPixelsCtx *ctx) {
  ColorAccum *error_row[2];
  const uint32_t *src_p = NULL;
  uint8_t *dest_end_p = NULL;
  uint8_t *dest_p = NULL;
  int row = 0;

  error_row[0] =
      allocate_array(((size_t)ctx->dest_width * sizeof(ColorAccum)), 1U, false);
  error_row[1] =
      allocate_array(((size_t)ctx->dest_width * sizeof(ColorAccum)), 1U, false);

  src_p =
      ctx->scaled_data + ((size_t)ctx->dest_width * (size_t)(batch->first_row));
  dest_p = ctx->indexed_image->pixels +
           ((size_t)ctx->dest_width * (size_t)(batch->first_row));
  dest_end_p = dest_p + ((size_t)ctx->dest_width * (size_t)(batch->n_rows));

  row = batch->first_row;

  memset(error_row[0], 0, (size_t)ctx->dest_width * sizeof(ColorAccum));

  for (; dest_p < dest_end_p;
       src_p += ctx->dest_width, dest_p += ctx->dest_width, row++) {
    ColorAccum *error_row_temp = NULL;

    memset(error_row[1], 0, (size_t)ctx->dest_width * sizeof(ColorAccum));

    fs_dither_row(ctx, src_p, dest_p, error_row[0], error_row[1], row);

    error_row_temp = error_row[0];
    error_row[0] = error_row[1];
    error_row[1] = error_row_temp;
  }

  free(error_row[1]);
  free(error_row[0]);
}

static void draw_pixels_pass_2_worker(BatchInfo *batch, void *context) {
  const DrawPixelsCtx *ctx = context;
  ColorHash chash;

  color_hash_init(&chash);

  switch (ctx->indexed_image->dither.mode) {
    case DITHER_MODE_NONE:
      draw_pixels_pass_2_nodither(batch, ctx, &chash);
      break;

    case DITHER_MODE_ORDERED:
    case DITHER_MODE_NOISE:
      draw_pixels_pass_2_dither(batch, ctx, &chash);
      break;

    case DITHER_MODE_DIFFUSION:
      draw_pixels_pass_2_fs(batch, ctx);
      break;

    case DITHER_MODE_MAX:
    default:
      abort();
      break;
  }

  color_hash_deinit(&chash);
}

static void draw_pixels(DrawPixelsCtx *ctx) {
  render_batches((BatchRequest){.context = ctx,
                                .process = draw_pixels_pass_1_worker,
                                .finish = NULL,
                                .rows = ctx->dest_height,
                                .batch_count = resolve_render_thread_count(),
                                .unit = 1});

  palette_generate(&ctx->indexed_image->palette,
                   (PaletteSamples){.pixels = ctx->scaled_data,
                                    .count = (size_t)ctx->dest_width *
                                             (size_t)ctx->dest_height,
                                    .color_space = ctx->color_space,
                                    .quality = ctx->quality});

  /* Single thread only for diffusion; it's a fully serial operation */
  render_batches((BatchRequest){
      .context = ctx,
      .process = draw_pixels_pass_2_worker,
      .finish = NULL,
      .rows = ctx->dest_height,
      .batch_count = ctx->indexed_image->dither.mode == DITHER_MODE_DIFFUSION
                         ? 1
                         : resolve_render_thread_count(),
      .unit = 1});
}

IndexedImage *indexed_image_new(int width,
                                int height,
                                const Palette *palette,
                                const Dither *dither) {
  IndexedImage *indexed_image = NULL;

  indexed_image = allocate_array((size_t)(1), sizeof(IndexedImage), true);
  indexed_image->width = width;
  indexed_image->height = height;

  indexed_image->pixels = malloc(((size_t)width * (size_t)(height)));
  if (!indexed_image->pixels) {

    free(indexed_image);
    return NULL;
  }

  palette_copy(palette, &indexed_image->palette);
  palette_set_transparent_index(&indexed_image->palette, UINT8_MAX);

  dither_copy(dither, &indexed_image->dither);

  return indexed_image;
}

void indexed_image_destroy(IndexedImage *indexed_image) {
  dither_deinit(&indexed_image->dither);
  free(indexed_image->pixels);
  free(indexed_image);
}

void indexed_image_draw_pixels(IndexedImage *indexed_image,
                               ColorSpace color_space,
                               PixelType src_pixel_type,
                               const void *src_pixels,
                               int src_width,
                               int src_height,
                               int src_rowstride,
                               int dest_width,
                               int dest_height,
                               ImageAlignment alignment,
                               float quality) {
  DrawPixelsCtx ctx;

  RENDERER_RETURN_IF_INVALID(dest_width == indexed_image->width);
  RENDERER_RETURN_IF_INVALID(dest_height <= indexed_image->height);

  dest_width = MIN(dest_width, indexed_image->width);
  dest_height = MIN(dest_height, indexed_image->height);

  ctx.indexed_image = indexed_image;
  ctx.color_space = color_space;
  ctx.src_pixel_type = src_pixel_type;
  ctx.src_pixels = src_pixels;
  ctx.src_width = src_width;
  ctx.src_height = src_height;
  ctx.src_rowstride = src_rowstride;
  ctx.dest_width = dest_width;
  ctx.dest_height = dest_height;
  ctx.quality = quality;

  gen_color_lut_rgba8(ctx.bg_color_lut,
                      *palette_get_color(&indexed_image->palette,
                                         COLOR_SPACE_RGB,
                                         PALETTE_INDEX_BG));

  PixelRect placement = tuck_and_align((ImageLayout){
      .source = {.width = src_width, .height = src_height},
      .destination = {.width = dest_width, .height = dest_height},
      .alignment = alignment,
  });

  /* FIXME: Save temp memory by sampling the image in strips. Palette
   * will need a batch API for this. */
  ctx.scaled_data = renderer_try_allocate(
      ((size_t)dest_width * (size_t)(dest_height)), sizeof(uint32_t));
  if (!ctx.scaled_data) {
    return;
  }

  ctx.scale_ctx = scale_new_full((ScaleRequest){
      .src_pixels = (const uint32_t *)src_pixels,
      .src_pixel_type = (ScalePixelType)src_pixel_type,
      .src_width = (uint32_t)(src_width),
      .src_height = (uint32_t)(src_height),
      .src_rowstride = (uint32_t)(src_rowstride),
      .color_pixel = NULL,
      .color_pixel_type = SCALE_PIXEL_RGBA8_UNASSOCIATED,
      .dest_pixels = NULL,
      .dest_pixel_type = SCALE_PIXEL_RGBA8_PREMULTIPLIED,
      .dest_width = (uint32_t)(dest_width),
      .dest_height = (uint32_t)(dest_height),
      .dest_rowstride = (uint32_t)((size_t)dest_width * sizeof(uint32_t)),
      .placement_x = placement.x * SCALE_SUBPIXEL_MUL,
      .placement_y = placement.y * SCALE_SUBPIXEL_MUL,
      .placement_width = (uint32_t)placement.width * SCALE_SUBPIXEL_MUL,
      .placement_height = (uint32_t)placement.height * SCALE_SUBPIXEL_MUL,
      .composite_op = SCALE_COMPOSITE_SRC_CLEAR_DEST,
      .flags = SCALE_DISABLE_SRGB_LINEARIZATION,
      .post_row_func = post_scale_row,
      .user_data = &ctx});

  draw_pixels(&ctx);

  memset(indexed_image->pixels +
             ((size_t)indexed_image->width * (size_t)(dest_height)),
         palette_get_transparent_index(&indexed_image->palette),
         (size_t)indexed_image->width *
             (size_t)((indexed_image->height - dest_height)));

  scale_destroy(ctx.scale_ctx);
  free(ctx.scaled_data);
}
