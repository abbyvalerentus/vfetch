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

#include "internal/sixel-canvas.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "internal/batch.h"
#include "internal/bitfield.h"
#include "internal/color.h"
#include "internal/indexed-image.h"
#include "internal/math-util.h"
#include "internal/passthrough-encoder.h"
#include "internal/string-util.h"
#include "render-threads.h"
#include "renderer-support.h"

enum {
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
  PACKED_BYTE_3_SHIFT = 3 * CHAR_BIT,
  PACKED_BYTE_4_SHIFT = 4 * CHAR_BIT,
  PACKED_BYTE_5_SHIFT = 5 * CHAR_BIT,
  SIXEL_CELL_HEIGHT = 6,
  SIXEL_PEN_COUNT = UINT8_MAX + 1,
  SIXEL_MAX_COLOR_PERCENT = 100,
  SIXEL_BITS_MASK = (1 << SIXEL_CELL_HEIGHT) - 1,
  SIXEL_MAX_PALETTE_ENTRY = 20,
  SIXEL_ROW_COLUMN_CAPACITY = 256,
  SIXEL_ROW_HEADER_COLUMNS = 5,
  SIXEL_UPPER_NIBBLE_BITS = 4,
  SIXEL_UPPER_PAIR_BITS = 2,
};
static const uint64_t SIXEL_HIGH_NIBBLES = UINT64_C(0x0000f0f0f0f0f0f0);
static const uint64_t SIXEL_HIGH_PAIRS = UINT64_C(0x00000c0c0c0c0c0c);
static const uint64_t SIXEL_NEXT_BITS = UINT64_C(0x0000020202020202);

typedef struct {
  SixelCanvas *sixel_canvas;
  PassthroughEncoder *ptenc;
} BuildSixelsCtx;

typedef struct {
  /* Lower six bytes are vertical pixel strip; LSB is bottom pixel */
  uint64_t d;
} SixelData;

typedef struct {
  SixelData *data;
  Bitfield filter_bits;
} SixelRow;

SixelCanvas *sixel_canvas_new(Dimensions dimensions,
                              ColorSpace color_space,
                              const Palette *palette,
                              const Dither *dither) {
  SixelCanvas *sixel_canvas = NULL;

  sixel_canvas = allocate_array((size_t)(1), sizeof(SixelCanvas), false);
  sixel_canvas->width = dimensions.width;
  sixel_canvas->height = dimensions.height;
  sixel_canvas->color_space = color_space;
  sixel_canvas->image = indexed_image_new(
      dimensions.width,
      round_up_to_multiple_of(dimensions.height, SIXEL_CELL_HEIGHT),
      palette,
      dither);

  if (!sixel_canvas->image) {
    free(sixel_canvas);
    sixel_canvas = NULL;
  }

  return sixel_canvas;
}

void sixel_canvas_destroy(SixelCanvas *sixel_canvas) {
  indexed_image_destroy(sixel_canvas->image);
  free(sixel_canvas);
}

void sixel_canvas_draw_all_pixels(SixelCanvas *sixel_canvas,
                                  PixelType src_pixel_type,
                                  const void *src_pixels,
                                  int src_width,
                                  int src_height,
                                  int src_rowstride,
                                  Align halign,
                                  Align valign,
                                  Tuck tuck,
                                  float quality) {
  RENDERER_RETURN_IF_INVALID(sixel_canvas != NULL);
  RENDERER_RETURN_IF_INVALID(src_pixel_type < PIXEL_MAX);
  RENDERER_RETURN_IF_INVALID(src_pixels != NULL);
  RENDERER_RETURN_IF_INVALID(src_width >= 0);
  RENDERER_RETURN_IF_INVALID(src_height >= 0);

  if (src_width == 0 || src_height == 0) {
    return;
  }

  indexed_image_draw_pixels(
      sixel_canvas->image,
      sixel_canvas->color_space,
      src_pixel_type,
      src_pixels,
      src_width,
      src_height,
      src_rowstride,
      sixel_canvas->width,
      sixel_canvas->height,
      (ImageAlignment){.horizontal = halign, .vertical = valign, .tuck = tuck},
      quality);
}

enum { FILTER_BANK_WIDTH = 64 };

static void filter_set(SixelRow *srow, uint8_t pen, int bank) {
  bitfield_set_bit(&srow->filter_bits,
                   (unsigned int)((bank * SIXEL_PEN_COUNT) + (int)pen),
                   true);
}

static bool filter_get(const SixelRow *srow, uint8_t pen, int bank) {
  return bitfield_get_bit(&srow->filter_bits,
                          (unsigned int)((bank * SIXEL_PEN_COUNT) + (int)pen));
}

static void fetch_sixel_row(SixelRow *srow, const uint8_t *pixels, int width) {
  const uint8_t *pixels_end = NULL;
  const uint8_t *cursor = NULL;
  SixelData *sdata = srow->data;
  int column = 0;

  /* The ordering of output bytes is 351240; this is the inverse of
   * 140325. see sixel_data_do_schar(). */

  for (pixels_end = pixels + width, column = 0; pixels < pixels_end;
       pixels++, column++) {
    uint64_t data = 0;
    int bank = column / FILTER_BANK_WIDTH;

    cursor = pixels;

    filter_set(srow, *cursor, bank);
    data = (uint64_t)*cursor;
    cursor += width;

    filter_set(srow, *cursor, bank);
    data |= (uint64_t)*cursor << PACKED_BYTE_3_SHIFT;
    cursor += width;

    filter_set(srow, *cursor, bank);
    data |= (uint64_t)*cursor << PACKED_BYTE_2_SHIFT;
    cursor += width;

    filter_set(srow, *cursor, bank);
    data |= (uint64_t)*cursor << PACKED_BYTE_5_SHIFT;
    cursor += width;

    filter_set(srow, *cursor, bank);
    data |= (uint64_t)*cursor << CHAR_BIT;
    cursor += width;

    filter_set(srow, *cursor, bank);
    data |= (uint64_t)*cursor << PACKED_BYTE_4_SHIFT;

    (sdata++)->d = data;
  }
}

static char sixel_data_to_schar(const SixelData *sdata, uint64_t expanded_pen) {
  uint64_t first = 0;
  char character = 0;

  first = ~(sdata->d ^ expanded_pen);

  /* Matching bytes will now contain 0xff. Any other value is a mismatch. */

  first &= (first & SIXEL_HIGH_NIBBLES) >> SIXEL_UPPER_NIBBLE_BITS;
  first &= (first & SIXEL_HIGH_PAIRS) >> SIXEL_UPPER_PAIR_BITS;
  first &= (first & SIXEL_NEXT_BITS) >> 1;

  /* Matching bytes will now contain 0x01. Misses contain 0x00. */

  first |= first >> (PACKED_BYTE_3_SHIFT - 1);
  first |= first >> (PACKED_BYTE_2_SHIFT - 2);
  first |= first >> (CHAR_BIT - SIXEL_UPPER_NIBBLE_BITS);

  /* Set bits are now packed in the lower 6 bits, reordered like this:
   *
   * 012345 -> 03/14/25 -> 14/0325 -> 140325 */

  character = (char)(first & SIXEL_BITS_MASK);

  return (char)('?' + character);
}

typedef struct {
  char character;
  int count;
} SixelRepeat;

static char *format_schar_reps(char *cursor, SixelRepeat repeat) {
  char rep_schar = repeat.character;
  int n_reps = repeat.count;
  assert(n_reps > 0);

  for (;;) {
    if (n_reps < 4) {
      do {
        *(cursor++) = rep_schar;
      } while (--n_reps);

      goto out;
    } else if (n_reps < UINT8_MAX) {
      *(cursor++) = '!';
      cursor = format_dec_u8(cursor, (uint8_t)(n_reps));
      *(cursor++) = rep_schar;
      goto out;
    } else {
      static const char limit[] = "!255";
      memcpy(cursor, limit, sizeof(limit) - 1U);
      cursor += sizeof(limit) - 1U;
      *(cursor++) = rep_schar;
      n_reps -= UINT8_MAX;

      if (n_reps == 0) {
        goto out;
      }
    }
  }

out:
  return cursor;
}

static char *format_pen(uint8_t pen, char *cursor) {
  *(cursor++) = '#';
  return format_dec_u8(cursor, pen);
}

typedef struct {
  char *cursor;
  uint8_t pen;
  bool need_pen;
  bool need_carriage_return;
  SixelRepeat repeat;
} SixelPenOutput;

static void emit_sixel_repeat(SixelPenOutput *output) {
  if (output->need_carriage_return) {
    *output->cursor++ = '$';
    output->need_carriage_return = false;
  }
  if (output->need_pen) {
    output->cursor = format_pen(output->pen, output->cursor);
    output->need_pen = false;
  }
  output->cursor = format_schar_reps(output->cursor, output->repeat);
}

static void
scan_sixel_pen(const SixelRow *row, int width, SixelPenOutput *output) {
  /* Assign the pen value to each of the lower six bytes. */
  uint64_t expanded_pen = output->pen;
  expanded_pen |= expanded_pen << CHAR_BIT;
  expanded_pen |= expanded_pen << PACKED_BYTE_2_SHIFT;
  expanded_pen |= expanded_pen << PACKED_BYTE_2_SHIFT;

  for (int column = 0; column < width;) {
    int step = MIN(FILTER_BANK_WIDTH, width - column);
    if (!filter_get(row, output->pen, column / FILTER_BANK_WIDTH)) {
      if (output->repeat.character != '?' && output->repeat.character != 0) {
        emit_sixel_repeat(output);
        output->repeat.count = 0;
      }
      output->repeat.character = '?';
      output->repeat.count += step;
      column += step;
      continue;
    }

    for (; step > 0; step--, column++) {
      char character = sixel_data_to_schar(&row->data[column], expanded_pen);
      if (character == output->repeat.character) {
        output->repeat.count++;
      } else {
        if (output->repeat.character != 0) {
          emit_sixel_repeat(output);
        }
        output->repeat = (SixelRepeat){.character = character, .count = 1};
      }
    }
  }
}

/* mlterm needs the first sixel row drawn to its full width, even if its
 * rightmost pixels are transparent. */
static char *build_sixel_row_ansi(const SixelCanvas *scanvas,
                                  const SixelRow *srow,
                                  char *cursor,
                                  bool force_full_width) {
  int pen = 0;
  bool row_started = false;
  const Palette *palette = &scanvas->image->palette;

  do {
    if (pen == palette_get_transparent_index(palette)) {
      continue;
    }
    SixelPenOutput output = {.cursor = cursor,
                             .pen = (uint8_t)pen,
                             .need_pen = true,
                             .need_carriage_return = row_started};
    scan_sixel_pen(srow, scanvas->width, &output);

    if (output.repeat.character != '?' || force_full_width) {
      emit_sixel_repeat(&output);
      force_full_width = false;
    }
    row_started = row_started || !output.need_pen;
    cursor = output.cursor;
  } while (++pen < palette_get_n_colors(palette));

  return cursor;
}

static void build_sixel_row_worker(BatchInfo *batch, void *context) {
  const BuildSixelsCtx *ctx = context;
  SixelRow srow;
  char *sixel_ansi = NULL;
  char *cursor = NULL;
  int n_sixel_rows = 0;
  int element_index = 0;

  n_sixel_rows = (batch->n_rows + SIXEL_CELL_HEIGHT - 1) / SIXEL_CELL_HEIGHT;
  srow.data = allocate_array(
      (sizeof(SixelData) * (size_t)ctx->sixel_canvas->width), 1U, false);
  bitfield_init(
      &srow.filter_bits,
      (unsigned int)(((ctx->sixel_canvas->width + FILTER_BANK_WIDTH - 1) /
                      FILTER_BANK_WIDTH) *
                     SIXEL_PEN_COUNT));

  sixel_ansi = cursor = allocate_array(
      ((SIXEL_ROW_COLUMN_CAPACITY *
        ((size_t)ctx->sixel_canvas->width + SIXEL_ROW_HEADER_COLUMNS) *
        (size_t)(n_sixel_rows)) +
       1),
      1U,
      false);

  for (element_index = 0; element_index < n_sixel_rows; element_index++) {
    bool is_global_first_row = batch->first_row + element_index == 0;
    bool is_global_last_row =
        batch->first_row + ((element_index + 1) * SIXEL_CELL_HEIGHT) >=
        ctx->sixel_canvas->height;

    fetch_sixel_row(
        &srow,
        ctx->sixel_canvas->image->pixels +
            ((size_t)ctx->sixel_canvas->image->width *
             (size_t)(batch->first_row + (element_index * SIXEL_CELL_HEIGHT))),
        ctx->sixel_canvas->image->width);
    cursor = build_sixel_row_ansi(
        ctx->sixel_canvas,
        &srow,
        cursor,
        (is_global_first_row) || (is_global_last_row) ? true : false);
    bitfield_clear(&srow.filter_bits);

    /* GNL after every row except final */
    if (!is_global_last_row) {
      *(cursor++) = '-';
    }
  }

  batch->ret_p = sixel_ansi;
  batch->ret_n = (int)(cursor - sixel_ansi);

  bitfield_deinit(&srow.filter_bits);
  free(srow.data);
}

static void build_sixel_row_post(BatchInfo *batch, void *context) {
  BuildSixelsCtx *ctx = context;
  passthrough_encoder_append_len(ctx->ptenc, batch->ret_p, batch->ret_n);
  free(batch->ret_p);
}

static void build_sixel_palette(SixelCanvas *sixel_canvas,
                                PassthroughEncoder *ptenc) {
  char str[(SIXEL_PEN_COUNT * SIXEL_MAX_PALETTE_ENTRY) + 1];
  char *cursor = str;
  int first_color = 0;
  int pen = 0;

  first_color = palette_get_first_color(&sixel_canvas->image->palette);

  for (pen = 0; pen < palette_get_n_colors(&sixel_canvas->image->palette);
       pen++) {
    const Color *col = NULL;

    if (pen == palette_get_transparent_index(&sixel_canvas->image->palette)) {
      continue;
    }

    col = palette_get_color(
        &sixel_canvas->image->palette, COLOR_SPACE_RGB, first_color + pen);
    *(cursor++) = '#';
    cursor = format_dec_u8(cursor, (uint8_t)(pen));
    *(cursor++) = ';';
    *(cursor++) = '2'; /* Color space: RGB */
    *(cursor++) = ';';

    /* Sixel color channel range is 0..100 */

    cursor = format_dec_u8(
        cursor, (uint8_t)((col->ch[0] * SIXEL_MAX_COLOR_PERCENT) / UINT8_MAX));
    *(cursor++) = ';';
    cursor = format_dec_u8(
        cursor, (uint8_t)((col->ch[1] * SIXEL_MAX_COLOR_PERCENT) / UINT8_MAX));
    *(cursor++) = ';';
    cursor = format_dec_u8(
        cursor, (uint8_t)((col->ch[2] * SIXEL_MAX_COLOR_PERCENT) / UINT8_MAX));
  }

  passthrough_encoder_append_len(ptenc, str, (int)(cursor - str));
}

static void end_sixels(PassthroughEncoder *ptenc, TermInfo *term_info) {
  char buf[TERM_SEQ_LENGTH_MAX + 1];
  int element_index = 0;

  *term_info_emit_end_sixels(term_info, buf) = '\0';

  if (ptenc->mode == PASSTHROUGH_SCREEN) {
    /* In GNU Screen, the end of an emitted sixel passthrough sequence should
     * look something like this: \e P \e \e \\ \e P \\ \e \\ */

    for (element_index = 0; buf[element_index]; element_index++) {
      passthrough_encoder_flush(ptenc);
      passthrough_encoder_append_len(ptenc, buf + element_index, 1);
    }
  } else {
    passthrough_encoder_append(ptenc, buf);
  }

  passthrough_encoder_flush(ptenc);
}

void sixel_canvas_build_ansi(SixelCanvas *sixel_canvas,
                             TermInfo *term_info,
                             StringBuffer *str,
                             Passthrough passthrough) {
  PassthroughEncoder ptenc;
  BuildSixelsCtx ctx;
  char buf[TERM_SEQ_LENGTH_MAX + 1];

  assert(sixel_canvas->image->height % SIXEL_CELL_HEIGHT == 0);

  char raster_attributes[TERM_SEQ_LENGTH_MAX];
  const int length = snprintf(raster_attributes,
                              sizeof(raster_attributes),
                              "\"1;1;%d;%d",
                              sixel_canvas->width,
                              sixel_canvas->height);
  if (length < 0 || (size_t)length >= sizeof(raster_attributes)) {
    return;
  }

  passthrough_encoder_begin(&ptenc, passthrough, term_info, str);

  *term_info_emit_begin_sixels(term_info, buf, 0, 1, 0) = '\0';
  passthrough_encoder_append(&ptenc, buf);

  passthrough_encoder_append(&ptenc, raster_attributes);

  ctx.sixel_canvas = sixel_canvas;
  ctx.ptenc = &ptenc;

  build_sixel_palette(sixel_canvas, &ptenc);

  render_batches((BatchRequest){.context = &ctx,
                                .process = build_sixel_row_worker,
                                .finish = build_sixel_row_post,
                                .rows = sixel_canvas->image->height,
                                .batch_count = resolve_render_thread_count(),
                                .unit = SIXEL_CELL_HEIGHT});

  end_sixels(&ptenc, term_info);
  passthrough_encoder_end(&ptenc);
}
