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

#include "internal/kitty-canvas.h"
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "canvas-config.h"
#include "internal/base64.h"
#include "internal/batch.h"
#include "internal/math-util.h"
#include "internal/passthrough-encoder.h"
#include "render-threads.h"
#include "renderer-support.h"
#include "scaler/scale.h"

typedef struct {
  KittyCanvas *kitty_canvas;
  StringBuffer *out_str;
} BuildCtx;

typedef struct {
  KittyCanvas *kitty_canvas;
  ScaleCtx *scale_ctx;
} DrawCtx;

/* Kitty's cell-based placeholders use Unicode diacritics to encode each
 * cell's row/col offsets. The below table maps integers to code points
 * using this scheme. */

enum { ROWCOLUMN_UNICHAR = 0x10eeeeU, ENCODING_DIACRITIC_MAX = 297 };
enum { KITTY_RGBA_PIXEL_BITS = sizeof(uint32_t) * CHAR_BIT };

static const uint32_t ENCODING_DIACRITICS[ENCODING_DIACRITIC_MAX] = {
    0x0305,
    0x030d,
    0x030e,
    0x0310,
    0x0312,
    0x033d,
    0x033e,
    0x033f,
    0x0346,
    0x034a,
    0x034b,
    0x034c,
    0x0350,
    0x0351,
    0x0352,
    0x0357,
    0x035b,
    0x0363,
    0x0364,
    0x0365,
    0x0366,
    0x0367,
    0x0368,
    0x0369,
    0x036a,
    0x036b,
    0x036c,
    0x036d,
    0x036e,
    0x036f,
    0x0483,
    0x0484,
    0x0485,
    0x0486,
    0x0487,
    0x0592,
    0x0593,
    0x0594,
    0x0595,
    0x0597,
    0x0598,
    0x0599,
    0x059c,
    0x059d,
    0x059e,
    0x059f,
    0x05a0,
    0x05a1,
    0x05a8,
    0x05a9,
    0x05ab,
    0x05ac,
    0x05af,
    0x05c4,
    0x0610,
    0x0611,
    0x0612,
    0x0613,
    0x0614,
    0x0615,
    0x0616,
    0x0617,
    0x0657,
    0x0658,
    0x0659,
    0x065a,
    0x065b,
    0x065d,
    0x065e,
    0x06d6,
    0x06d7,
    0x06d8,
    0x06d9,
    0x06da,
    0x06db,
    0x06dc,
    0x06df,
    0x06e0,
    0x06e1,
    0x06e2,
    0x06e4,
    0x06e7,
    0x06e8,
    0x06eb,
    0x06ec,
    0x0730,
    0x0732,
    0x0733,
    0x0735,
    0x0736,
    0x073a,
    0x073d,
    0x073f,
    0x0740,
    0x0741,
    0x0743,
    0x0745,
    0x0747,
    0x0749,
    0x074a,
    0x07eb,
    0x07ec,
    0x07ed,
    0x07ee,
    0x07ef,
    0x07f0,
    0x07f1,
    0x07f3,
    0x0816,
    0x0817,
    0x0818,
    0x0819,
    0x081b,
    0x081c,
    0x081d,
    0x081e,
    0x081f,
    0x0820,
    0x0821,
    0x0822,
    0x0823,
    0x0825,
    0x0826,
    0x0827,
    0x0829,
    0x082a,
    0x082b,
    0x082c,

    /* 128 */

    0x082d,
    0x0951,
    0x0953,
    0x0954,
    0x0f82,
    0x0f83,
    0x0f86,
    0x0f87,
    0x135d,
    0x135e,
    0x135f,
    0x17dd,
    0x193a,
    0x1a17,
    0x1a75,
    0x1a76,
    0x1a77,
    0x1a78,
    0x1a79,
    0x1a7a,
    0x1a7b,
    0x1a7c,
    0x1b6b,
    0x1b6d,
    0x1b6e,
    0x1b6f,
    0x1b70,
    0x1b71,
    0x1b72,
    0x1b73,
    0x1cd0,
    0x1cd1,
    0x1cd2,
    0x1cda,
    0x1cdb,
    0x1ce0,
    0x1dc0,
    0x1dc1,
    0x1dc3,
    0x1dc4,
    0x1dc5,
    0x1dc6,
    0x1dc7,
    0x1dc8,
    0x1dc9,
    0x1dcb,
    0x1dcc,
    0x1dd1,
    0x1dd2,
    0x1dd3,
    0x1dd4,
    0x1dd5,
    0x1dd6,
    0x1dd7,
    0x1dd8,
    0x1dd9,
    0x1dda,
    0x1ddb,
    0x1ddc,
    0x1ddd,
    0x1dde,
    0x1ddf,
    0x1de0,
    0x1de1,
    0x1de2,
    0x1de3,
    0x1de4,
    0x1de5,
    0x1de6,
    0x1dfe,
    0x20d0,
    0x20d1,
    0x20d4,
    0x20d5,
    0x20d6,
    0x20d7,
    0x20db,
    0x20dc,
    0x20e1,
    0x20e7,
    0x20e9,
    0x20f0,
    0x2cef,
    0x2cf0,
    0x2cf1,
    0x2de0,
    0x2de1,
    0x2de2,
    0x2de3,
    0x2de4,
    0x2de5,
    0x2de6,
    0x2de7,
    0x2de8,
    0x2de9,
    0x2dea,
    0x2deb,
    0x2dec,
    0x2ded,
    0x2dee,
    0x2def,
    0x2df0,
    0x2df1,
    0x2df2,
    0x2df3,
    0x2df4,
    0x2df5,
    0x2df6,
    0x2df7,
    0x2df8,
    0x2df9,
    0x2dfa,
    0x2dfb,
    0x2dfc,
    0x2dfd,
    0x2dfe,
    0x2dff,
    0xa66f,
    0xa67c,
    0xa67d,
    0xa6f0,
    0xa6f1,
    0xa8e0,
    0xa8e1,
    0xa8e2,
    0xa8e3,
    0xa8e4,
    0xa8e5,

    /* 256 */

    0xa8e6,
    0xa8e7,
    0xa8e8,
    0xa8e9,
    0xa8ea,
    0xa8eb,
    0xa8ec,
    0xa8ed,
    0xa8ee,
    0xa8ef,
    0xa8f0,
    0xa8f1,
    0xaab0,
    0xaab2,
    0xaab3,
    0xaab7,
    0xaab8,
    0xaabe,
    0xaabf,
    0xaac1,
    0xfe20,
    0xfe21,
    0xfe22,
    0xfe23,
    0xfe24,
    0xfe25,
    0xfe26,
    0x10a0f,
    0x10a38,
    0x1d185,
    0x1d186,
    0x1d187,
    0x1d188,
    0x1d189,
    0x1d1aa,
    0x1d1ab,
    0x1d1ac,
    0x1d1ad,
    0x1d242,
    0x1d243,
    0x1d244

    /* 297 */
};

KittyCanvas *kitty_canvas_new(int width, int height) {
  KittyCanvas *kitty_canvas = NULL;

  kitty_canvas = allocate_array((size_t)(1), sizeof(KittyCanvas), true);
  kitty_canvas->width = width;
  kitty_canvas->height = height;
  kitty_canvas->rgba_image =
      malloc(((size_t)width * (size_t)(height) * sizeof(uint32_t)));

  if (!kitty_canvas->rgba_image) {

    free(kitty_canvas);
    kitty_canvas = NULL;
  }

  return kitty_canvas;
}

void kitty_canvas_destroy(KittyCanvas *kitty_canvas) {
  free(kitty_canvas->rgba_image);
  free(kitty_canvas);
}

static void draw_pixels_worker(BatchInfo *batch, void *context) {
  const DrawCtx *ctx = context;
  scale_batch_full(
      ctx->scale_ctx,
      ((uint32_t *)ctx->kitty_canvas->rgba_image) +
          ((size_t)ctx->kitty_canvas->width * (size_t)(batch->first_row)),
      batch->first_row,
      batch->n_rows);
}

void kitty_canvas_draw_all_pixels(KittyCanvas *kitty_canvas,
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

  RENDERER_RETURN_IF_INVALID(kitty_canvas != NULL);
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
      .destination = {.width = kitty_canvas->width,
                      .height = kitty_canvas->height},
      .alignment = {.horizontal = halign, .vertical = valign, .tuck = tuck},
  });

  ctx.kitty_canvas = kitty_canvas;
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
      .dest_width = (uint32_t)(kitty_canvas->width),
      .dest_height = (uint32_t)(kitty_canvas->height),
      .dest_rowstride =
          (uint32_t)((unsigned long)(kitty_canvas->width) * sizeof(uint32_t)),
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
                                .rows = kitty_canvas->height,
                                .batch_count = resolve_render_thread_count(),
                                .unit = 1});

  scale_destroy(ctx.scale_ctx);
}

static void
encode_chunk(StringBuffer *string, const uint8_t *start, const uint8_t *end) {
  Base64 base64;

  base64_init(&base64);
  base64_encode(&base64, string, start, (size_t)(end - start));
  base64_encode_end(&base64, string);
  base64_deinit(&base64);
}

static void end_passthrough(PassthroughEncoder *ptenc) {
  char buf[TERM_SEQ_LENGTH_MAX + 1];

  if (ptenc->mode == PASSTHROUGH_SCREEN) {
    int element_index = 0;

    *term_info_emit_end_screen_passthrough(ptenc->term_info, buf) = '\0';

    for (element_index = 0; buf[element_index]; element_index++) {
      passthrough_encoder_flush(ptenc);
      passthrough_encoder_append_len(ptenc, buf + element_index, 1);
    }
  } else if (ptenc->mode == PASSTHROUGH_TMUX) {
    *term_info_emit_end_tmux_passthrough(ptenc->term_info, buf) = '\0';

    passthrough_encoder_flush(ptenc);
    string_append(ptenc->out, buf);
  }

  passthrough_encoder_flush(ptenc);
}

static void build_image_chunks(KittyCanvas *kitty_canvas,
                               PassthroughEncoder *ptenc) {
  enum { SCREEN_CHUNK_BYTES = 63, KITTY_CHUNK_BYTES = 510 };
  const uint8_t *pixels = NULL;
  const uint8_t *last = NULL;
  char seq[TERM_SEQ_LENGTH_MAX + 1];

  last = ((uint8_t *)kitty_canvas->rgba_image) +
         ((size_t)kitty_canvas->width * (size_t)kitty_canvas->height *
          sizeof(uint32_t));

  for (pixels = kitty_canvas->rgba_image; pixels < last;) {
    size_t chunk_size = ptenc->mode == PASSTHROUGH_SCREEN ? SCREEN_CHUNK_BYTES
                                                          : KITTY_CHUNK_BYTES;
    const uint8_t *end = pixels + MIN((size_t)(last - pixels), chunk_size);

    *term_info_emit_begin_kitty_image_chunk(ptenc->term_info, seq) = '\0';
    passthrough_encoder_append(ptenc, seq);

    encode_chunk(ptenc->out, pixels, end);

    *term_info_emit_end_kitty_image_chunk(ptenc->term_info, seq) = '\0';
    passthrough_encoder_append(ptenc, seq);
    passthrough_encoder_reset(ptenc);
    end_passthrough(ptenc);

    pixels = end;
  }

  *term_info_emit_end_kitty_image(ptenc->term_info, seq) = '\0';
  passthrough_encoder_append(ptenc, seq);
  passthrough_encoder_reset(ptenc);
  end_passthrough(ptenc);
}

static void build_immediate(KittyCanvas *kitty_canvas,
                            TermInfo *term_info,
                            StringBuffer *out_str,
                            int width_cells,
                            int height_cells) {
  PassthroughEncoder ptenc;
  char seq[TERM_SEQ_LENGTH_MAX + 1];

  passthrough_encoder_begin(&ptenc, PASSTHROUGH_NONE, term_info, out_str);

  *term_info_emit_begin_kitty_immediate_image_v1(
      term_info,
      seq,
      KITTY_RGBA_PIXEL_BITS,
      (unsigned int)(kitty_canvas->width),
      (unsigned int)(kitty_canvas->height),
      (unsigned int)(width_cells),
      (unsigned int)(height_cells)) = '\0';
  passthrough_encoder_append(&ptenc, seq);
  passthrough_encoder_flush(&ptenc);

  build_image_chunks(kitty_canvas, &ptenc);

  passthrough_encoder_end(&ptenc);
}

static bool screen_is_wide_diacritic(int diacritic_index) {
  enum {
    HEBREW_ACCENT_SEGOL = 0x0592,
    ARABIC_SMALL_HIGH_ZAIN = 0x0617,
    ARABIC_INVERTED_DAMMA = 0x0657,
  };
  uint32_t code_point = ENCODING_DIACRITICS[diacritic_index];
  return code_point == HEBREW_ACCENT_SEGOL ||
         code_point == ARABIC_SMALL_HIGH_ZAIN ||
         code_point == ARABIC_INVERTED_DAMMA;
}

static void build_begin_row(TermInfo *term_info,
                            StringBuffer *out_str,
                            int width_cells,
                            int row,
                            Passthrough passthrough) {
  char seq[(TERM_SEQ_LENGTH_MAX * 2) + 1];
  char *header_start = NULL;

  if (row > 0) {
    /* Screen advances the cursor by one position too much for some of the
     * diacritics. We compensate for the first few, since they will come up
     * fairly frequently. We don't compensate for every single instance,
     * since Screen only exhibits this behavior when printing and scrolling
     * up in the current dpy, and not when scrolling down or redrawing after
     * switching dpys, making the corrected graphics illegible in those
     * cases.
     *
     * I.e. there's no perfect workaround here, so we try to make the common
     * case look good and the uncommon case not terrible.
     *
     * Another option would've been to save/restore the cursor position
     * between rows, but we don't want to clobber the register, as the CLI
     * tool uses it to home the cursor between animation frames. It's
     * also good policy in general to reserve it for client use. */

    header_start = term_info_emit_cursor_left(
        term_info,
        seq,
        (unsigned int)width_cells +
            ((passthrough == (unsigned int)(PASSTHROUGH_SCREEN) &&
              screen_is_wide_diacritic(row))
                 ? 1
                 : 0));
    header_start = term_info_emit_cursor_down_scroll(term_info, header_start);
    string_append_len(out_str, seq, (size_t)(header_start - seq));
  }
}

typedef struct {
  Dimensions cells;
  int id;
  Passthrough passthrough;
} KittyPlacement;

static void build_unicode_placement(TermInfo *term_info,
                                    StringBuffer *out_str,
                                    KittyPlacement placement) {
  enum { PLACEHOLDER_MAX_BYTES = 6 * 3 };
  char seq[(TERM_SEQ_LENGTH_MAX * 2) + 1];
  char *header_start = NULL;
  char *row = NULL;
  int row_ofs = 0;
  int element_index = 0;
  int inner_index = 0;

  assert(placement.id >= 1);
  assert(placement.id <= UINT8_MAX);

  int width_cells = MIN(placement.cells.width, ENCODING_DIACRITIC_MAX - 1);
  int height_cells = MIN(placement.cells.height, ENCODING_DIACRITIC_MAX - 1);

  row = allocate_array(
      ((size_t)width_cells * PLACEHOLDER_MAX_BYTES) + 1U, 1U, false);

  for (element_index = 0; element_index < height_cells; element_index++) {
    /* Reposition after previous row */

    build_begin_row(
        term_info, out_str, width_cells, element_index, placement.passthrough);

    /* Encode the image ID in the foreground color */

    header_start =
        term_info_emit_set_color_fg_256(term_info, seq, (uint8_t)placement.id);
    string_append_len(out_str, seq, (size_t)(header_start - seq));

    /* Print the row */

    row_ofs = 0;

    for (inner_index = 0; inner_index < width_cells; inner_index++) {
      row_ofs += utf8_encode(ROWCOLUMN_UNICHAR, row + row_ofs);

      /* Screen has issues with some diacritics. We can compensate for this once
       * per row, but doing it for every col is pushing it. So we omit all
       * offsets except the row offsets in the first col. This harms overlapping
       * images and horizontal scrolling, but oh well. */

      if (placement.passthrough != PASSTHROUGH_SCREEN || inner_index == 0) {
        row_ofs +=
            utf8_encode(ENCODING_DIACRITICS[element_index], row + row_ofs);
      }
      if (placement.passthrough != PASSTHROUGH_SCREEN) {
        row_ofs += utf8_encode(ENCODING_DIACRITICS[inner_index], row + row_ofs);
      }
    }

    string_append_len(out_str, row, (size_t)(row_ofs));
  }

  /* Reset foreground color */

  header_start = term_info_emit_reset_color_fg(term_info, seq);
  string_append_len(out_str, seq, (size_t)(header_start - seq));

  free(row);
}

static void build_unicode_virtual(KittyCanvas *kitty_canvas,
                                  TermInfo *term_info,
                                  StringBuffer *out_str,
                                  int width_cells,
                                  int height_cells,
                                  int placement_id,
                                  Passthrough passthrough) {
  PassthroughEncoder ptenc;
  char seq[TERM_SEQ_LENGTH_MAX + 1];

  passthrough_encoder_begin(&ptenc, passthrough, term_info, out_str);

  *term_info_emit_begin_kitty_immediate_virt_image_v1(
      term_info,
      seq,
      KITTY_RGBA_PIXEL_BITS,
      (unsigned int)(kitty_canvas->width),
      (unsigned int)(kitty_canvas->height),
      (unsigned int)(width_cells),
      (unsigned int)(height_cells),
      (unsigned int)(placement_id)) = '\0';
  passthrough_encoder_append(&ptenc, seq);
  passthrough_encoder_reset(&ptenc);
  end_passthrough(&ptenc);

  build_image_chunks(kitty_canvas, &ptenc);

  end_passthrough(&ptenc);
  passthrough_encoder_end(&ptenc);

  build_unicode_placement(
      term_info,
      out_str,
      (KittyPlacement){.cells = {.width = width_cells, .height = height_cells},
                       .id = placement_id,
                       .passthrough = passthrough});
}

void kitty_canvas_build_ansi(KittyCanvas *kitty_canvas,
                             TermInfo *term_info,
                             StringBuffer *out_str,
                             int width_cells,
                             int height_cells,
                             int placement_id,
                             Passthrough passthrough) {
  if (passthrough == PASSTHROUGH_NONE) {
    build_immediate(
        kitty_canvas, term_info, out_str, width_cells, height_cells);
  } else {
    /* Make IDs in the first <256 range predictable, but as the range
     * cycles we add one to skip over every ID==0 */
    if (placement_id < 1) {
      placement_id = 1;
    } else if (placement_id > UINT8_MAX) {
      placement_id = 1 + (placement_id % UINT8_MAX);
    }

    build_unicode_virtual(kitty_canvas,
                          term_info,
                          out_str,
                          width_cells,
                          height_cells,
                          placement_id,
                          passthrough);
  }
}
