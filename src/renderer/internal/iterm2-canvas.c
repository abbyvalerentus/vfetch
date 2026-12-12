/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2021-2025 Hans Petter Jansson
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

#include "internal/iterm2-canvas.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "internal/base64.h"
#include "internal/batch.h"
#include "internal/math-util.h"
#include "render-threads.h"
#include "renderer-support.h"
#include "scaler/scale.h"

/* We support iTerm2 images by embedding them as uncompressed TIFF files.
 *
 * See: https://www.adobe.io/open/standards/TIFF.html */

typedef enum {
  TIFF_TYPE_NONE = 0,
  TIFF_TYPE_BYTE,
  TIFF_TYPE_ASCII,
  TIFF_TYPE_SHORT,
  TIFF_TYPE_LONG,
  TIFF_TYPE_RATIONAL,
  TIFF_TYPE_SBYTE,
  TIFF_TYPE_UNDEF,
  TIFF_TYPE_SSHORT,
  TIFF_TYPE_SLONG,
  TIFF_TYPE_SRATIONAL,
  TIFF_TYPE_FLOAT,
  TIFF_TYPE_DOUBLE
} TiffType;

typedef enum {
  TIFF_TAG_NONE = 0,
  TIFF_TAG_NEW_SUB_FILE_TYPE = 254,
  TIFF_TAG_SUB_FILE_TYPE = 255,
  TIFF_TAG_IMAGE_WIDTH = 256,
  TIFF_TAG_IMAGE_LENGTH = 257,
  TIFF_TAG_BITS_PER_SAMPLE = 258,
  TIFF_TAG_COMPRESSION = 259,
  TIFF_TAG_PHOTOMETRIC_INTERPRETATION = 262,
  TIFF_TAG_MAKE = 271,
  TIFF_TAG_MODEL = 272,
  TIFF_TAG_STRIP_OFFSETS = 273,
  TIFF_TAG_ORIENTATION = 274,
  TIFF_TAG_SAMPLES_PER_PIXEL = 277,
  TIFF_TAG_ROWS_PER_STRIP = 278,
  TIFF_TAG_STRIP_BYTE_COUNTS = 279,
  TIFF_TAG_MIN_SAMPLE_VALUE = 280,
  TIFF_TAG_MAX_SAMPLE_VALUE = 281,
  TIFF_TAG_X_RESOLUTION = 282,
  TIFF_TAG_Y_RESOLUTION = 283,
  TIFF_TAG_PLANAR_CONFIGURATION = 284,
  TIFF_TAG_EXTRA_SAMPLES = 338
} TiffTagId;

typedef enum {
  TIFF_EXTRA_SAMPLE_UNSPECIFIED = 0,
  TIFF_EXTRA_SAMPLE_ASSOC_ALPHA = 1,
  TIFF_EXTRA_SAMPLE_UNASSOC_ALPHA = 2
} TiffExtraSampleType;

enum {
  TIFF_PHOTOMETRIC_INTERPRETATION_RGB = 2,
  TIFF_ORIENTATION_TOPLEFT = 1,
  TIFF_PLANAR_CONFIGURATION_CONTIGUOUS = 1
};

typedef struct {
  uint16_t tag_id;
  uint16_t type;
  uint32_t count;
  uint32_t data;
} TiffTag;

typedef struct {
  Iterm2Canvas *iterm2_canvas;
  StringBuffer *out_str;
} BuildCtx;

typedef struct {
  Iterm2Canvas *iterm2_canvas;
  ScaleCtx *scale_ctx;
} DrawCtx;

Iterm2Canvas *iterm2_canvas_new(int width, int height) {
  enum { TIFF_HEADER_RESERVE = 4096 };
  Iterm2Canvas *iterm2_canvas = NULL;
  size_t image_size = 0;

  if (width <= 0 || height <= 0) {
    return NULL;
  }

  /* We wrap pixel data in a TIFF container with u32 offsets. Reject
   * dimensions whose payload plus header overhead can't be represented
   * in the wire format. */
  const size_t max_pixels =
      (UINT32_MAX - TIFF_HEADER_RESERVE) / sizeof(uint32_t);
  if ((size_t)width > max_pixels / (size_t)height) {
    return NULL;
  }
  image_size = (size_t)width * (size_t)height * sizeof(uint32_t);

  iterm2_canvas = allocate_array((size_t)(1), sizeof(Iterm2Canvas), false);
  iterm2_canvas->width = width;
  iterm2_canvas->height = height;

  iterm2_canvas->rgba_image = malloc((image_size));
  if (!iterm2_canvas->rgba_image) {
    free(iterm2_canvas);
    return NULL;
  }

  return iterm2_canvas;
}

void iterm2_canvas_destroy(Iterm2Canvas *iterm2_canvas) {
  free(iterm2_canvas->rgba_image);
  free(iterm2_canvas);
}

static void draw_pixels_worker(BatchInfo *batch, void *context) {
  const DrawCtx *ctx = context;
  scale_batch_full(
      ctx->scale_ctx,
      ((uint32_t *)ctx->iterm2_canvas->rgba_image) +
          ((size_t)ctx->iterm2_canvas->width * (size_t)(batch->first_row)),
      batch->first_row,
      batch->n_rows);
}

void iterm2_canvas_draw_all_pixels(Iterm2Canvas *iterm2_canvas,
                                   PixelType src_pixel_type,
                                   const void *src_pixels,
                                   int src_width,
                                   int src_height,
                                   int src_rowstride,
                                   Color bg_color,
                                   Align halign,
                                   Align valign,
                                   Tuck tuck) {
  uint8_t bg_color_rgba[4];
  DrawCtx ctx;
  bool flatten_alpha = false;

  RENDERER_RETURN_IF_INVALID(iterm2_canvas != NULL);
  RENDERER_RETURN_IF_INVALID(src_pixel_type < PIXEL_MAX);
  RENDERER_RETURN_IF_INVALID(src_pixels != NULL);
  RENDERER_RETURN_IF_INVALID(src_width >= 0);
  RENDERER_RETURN_IF_INVALID(src_height >= 0);

  if (src_width == 0 || src_height == 0) {
    return;
  }

  flatten_alpha = bg_color.ch[3] == 0;
  bg_color.ch[3] = UINT8_MAX;
  color8_store_to_rgba8(bg_color, bg_color_rgba);

  PixelRect placement = tuck_and_align((ImageLayout){
      .source = {.width = src_width, .height = src_height},
      .destination = {.width = iterm2_canvas->width,
                      .height = iterm2_canvas->height},
      .alignment = {.horizontal = halign, .vertical = valign, .tuck = tuck},
  });

  ctx.iterm2_canvas = iterm2_canvas;
  ctx.scale_ctx = scale_new_full((ScaleRequest){
      .src_pixels = (const uint32_t *)src_pixels,
      .src_pixel_type = (ScalePixelType)src_pixel_type,
      .src_width = (uint32_t)(src_width),
      .src_height = (uint32_t)(src_height),
      .src_rowstride = (uint32_t)(src_rowstride),
      .color_pixel = flatten_alpha ? bg_color_rgba : NULL,
      .color_pixel_type = SCALE_PIXEL_RGBA8_UNASSOCIATED,
      .dest_pixels = NULL,
      .dest_pixel_type = SCALE_PIXEL_RGBA8_UNASSOCIATED,
      .dest_width = (uint32_t)(iterm2_canvas->width),
      .dest_height = (uint32_t)(iterm2_canvas->height),
      .dest_rowstride =
          (uint32_t)((unsigned long)(iterm2_canvas->width) * sizeof(uint32_t)),
      .placement_x = placement.x * SCALE_SUBPIXEL_MUL,
      .placement_y = placement.y * SCALE_SUBPIXEL_MUL,
      .placement_width = (uint32_t)placement.width * SCALE_SUBPIXEL_MUL,
      .placement_height = (uint32_t)placement.height * SCALE_SUBPIXEL_MUL,
      .composite_op = SCALE_COMPOSITE_SRC_CLEAR_DEST,
      .flags = SCALE_NO_FLAGS,
      .post_row_func = NULL,
      .user_data = &ctx});

  render_batches((BatchRequest){.context = &ctx,
                                .process = draw_pixels_worker,
                                .finish = NULL,
                                .rows = iterm2_canvas->height,
                                .batch_count = resolve_render_thread_count(),
                                .unit = 1});

  scale_destroy(ctx.scale_ctx);
}

static void
encode_tag(Base64 *base64, StringBuffer *string, const TiffTag *tag) {
  base64_encode(base64, string, tag, sizeof(*tag));
}

static void generate_tag(Base64 *base64, StringBuffer *string, TiffTag tag) {
  tag.tag_id = renderer_to_le16(tag.tag_id);
  tag.type = renderer_to_le16(tag.type);
  tag.count = renderer_to_le32(tag.count);
  tag.data = renderer_to_le32(tag.data);

  encode_tag(base64, string, &tag);
}

void iterm2_canvas_build_ansi(Iterm2Canvas *iterm2_canvas,
                              TermInfo *term_info,
                              StringBuffer *out_str,
                              int width_cells,
                              int height_cells) {
  enum {
    TIFF_LITTLE_ENDIAN_MAGIC = 0x002a4949,
    TIFF_TAG_COUNT = 11,
    TIFF_SAMPLE_BITS = 8
  };
  char seq[TERM_SEQ_LENGTH_MAX + 1];
  Base64 base64;
  uint32_t u32 = 0;
  uint16_t u16 = 0;
  size_t image_size = (size_t)iterm2_canvas->width *
                      (size_t)iterm2_canvas->height * sizeof(uint32_t);

  *term_info_emit_begin_iterm2_image(term_info,
                                     seq,
                                     (unsigned int)(width_cells),
                                     (unsigned int)(height_cells)) = '\0';
  string_append(out_str, seq);

  base64_init(&base64);

  /* Header and directory offset */

  u32 = renderer_to_le32(TIFF_LITTLE_ENDIAN_MAGIC);
  base64_encode(&base64, out_str, &u32, sizeof(u32));
  u32 = renderer_to_le32((uint32_t)(image_size + (sizeof(uint32_t) * 2)));
  base64_encode(&base64, out_str, &u32, sizeof(u32));

  /* Image data */

  base64_encode(&base64, out_str, iterm2_canvas->rgba_image, image_size);

  /* IFD */

  u16 = renderer_to_le16(TIFF_TAG_COUNT);
  base64_encode(&base64, out_str, &u16, sizeof(u16));

  /* Tags */

  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_IMAGE_WIDTH,
                         .type = TIFF_TYPE_LONG,
                         .count = 1,
                         .data = (uint32_t)(iterm2_canvas->width)});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_IMAGE_LENGTH,
                         .type = TIFF_TYPE_LONG,
                         .count = 1,
                         .data = (uint32_t)(iterm2_canvas->height)});

  /* For BitsPerSample, the data field points to external data towards the end
   * of file */
  generate_tag(
      &base64,
      out_str,
      (TiffTag){.tag_id = TIFF_TAG_BITS_PER_SAMPLE,
                .type = TIFF_TYPE_SHORT,
                .count = 4,
                .data = (uint32_t)(image_size + (sizeof(uint32_t) * 2) +
                                   sizeof(uint16_t) +
                                   (sizeof(TiffTag) * TIFF_TAG_COUNT) +
                                   sizeof(uint32_t))});

  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_PHOTOMETRIC_INTERPRETATION,
                         .type = TIFF_TYPE_SHORT,
                         .count = 1,
                         .data = TIFF_PHOTOMETRIC_INTERPRETATION_RGB});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_STRIP_OFFSETS,
                         .type = TIFF_TYPE_LONG,
                         .count = 1,
                         .data = sizeof(uint32_t) * 2});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_ORIENTATION,
                         .type = TIFF_TYPE_SHORT,
                         .count = 1,
                         .data = TIFF_ORIENTATION_TOPLEFT});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_SAMPLES_PER_PIXEL,
                         .type = TIFF_TYPE_SHORT,
                         .count = 1,
                         .data = 4});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_ROWS_PER_STRIP,
                         .type = TIFF_TYPE_LONG,
                         .count = 1,
                         .data = (uint32_t)(iterm2_canvas->height)});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_STRIP_BYTE_COUNTS,
                         .type = TIFF_TYPE_LONG,
                         .count = 1,
                         .data = (uint32_t)image_size});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_PLANAR_CONFIGURATION,
                         .type = TIFF_TYPE_SHORT,
                         .count = 1,
                         .data = TIFF_PLANAR_CONFIGURATION_CONTIGUOUS});
  generate_tag(&base64,
               out_str,
               (TiffTag){.tag_id = TIFF_TAG_EXTRA_SAMPLES,
                         .type = TIFF_TYPE_SHORT,
                         .count = 1,
                         .data = TIFF_EXTRA_SAMPLE_UNASSOC_ALPHA});

  /* Next IFD offset (terminator) */

  u32 = renderer_to_le32(0);
  base64_encode(&base64, out_str, &u32, sizeof(u32));

  /* Bits per sample external data */

  u16 = renderer_to_le16(TIFF_SAMPLE_BITS);
  base64_encode(&base64, out_str, &u16, sizeof(u16));
  base64_encode(&base64, out_str, &u16, sizeof(u16));
  base64_encode(&base64, out_str, &u16, sizeof(u16));
  base64_encode(&base64, out_str, &u16, sizeof(u16));

  base64_encode_end(&base64, out_str);
  base64_deinit(&base64);

  *term_info_emit_end_iterm2_image(term_info, seq) = '\0';
  string_append(out_str, seq);
}
