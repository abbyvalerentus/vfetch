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

#include "internal/canvas-printer.h"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "internal/canvas-internal.h"
#include "internal/color.h"
#include "internal/private.h"
#include "symbol-map.h"

typedef struct {
  Canvas *canvas;
  TermInfo *term_info;

  uint32_t cur_char;
  int n_reps;
  unsigned int cur_inverted : 1;
  unsigned int cur_bold : 1;
  uint32_t cur_fg;
  uint32_t cur_bg;

  /* For direct-color mode */
  Color cur_fg_direct;
  Color cur_bg_direct;
} PrintCtx;

static int cmp_colors(Color color_a, Color color_b) {
  return memcmp(&color_a, &color_b, sizeof(Color));
}

static Color threshold_alpha(Color col, int alpha_threshold) {
  col.ch[3] = col.ch[3] < alpha_threshold ? 0 : UINT8_MAX;
  return col;
}

static char *flush_chars(PrintCtx *ctx, char *out) {
  enum { UTF8_BUFFER_BYTES = 8 };
  char buf[UTF8_BUFFER_BYTES];
  int len = 0;

  if (!ctx->cur_char) {
    return out;
  }

  len = utf8_encode(ctx->cur_char, buf);

  if ((ctx->canvas->config.optimizations & OPTIMIZATION_REPEAT_CELLS) &&
      term_info_have_seq(ctx->term_info, TERM_SEQ_REPEAT_CHAR) &&
      ctx->n_reps > 1 && ctx->n_reps * len > len + 4 /* ESC [#b */) {
    memcpy(out, buf, (unsigned long)(len));
    out += len;

    out = term_info_emit_repeat_char(
        ctx->term_info, out, (unsigned int)(ctx->n_reps - 1));

    ctx->n_reps = 0;
  } else {
    do {
      memcpy(out, buf, (unsigned long)(len));
      out += len;
      ctx->n_reps--;
    } while (ctx->n_reps != 0);
  }

  ctx->cur_char = 0;
  return out;
}

static char *queue_char(PrintCtx *ctx, char *out, uint32_t code_point) {
  if (ctx->cur_char == code_point) {
    ctx->n_reps++;
  } else {
    if (ctx->cur_char) {
      out = flush_chars(ctx, out);
    }

    ctx->cur_char = code_point;
    ctx->n_reps = 1;
  }

  return out;
}

static char *reset_fg(PrintCtx *ctx, char *out) {
  out = term_info_emit_reset_color_fg(ctx->term_info, out);

  ctx->cur_fg = PALETTE_INDEX_TRANSPARENT;
  ctx->cur_fg_direct.ch[3] = 0;

  return out;
}

static char *reset_attributes(PrintCtx *ctx, char *out) {
  out = term_info_emit_reset_attributes(ctx->term_info, out);

  ctx->cur_inverted = false;
  ctx->cur_bold = false;
  ctx->cur_fg = PALETTE_INDEX_TRANSPARENT;
  ctx->cur_bg = PALETTE_INDEX_TRANSPARENT;
  ctx->cur_fg_direct.ch[3] = 0;
  ctx->cur_bg_direct.ch[3] = 0;

  return out;
}

static char *prepare_truecolor_attributes(PrintCtx *ctx,
                                          char *out,
                                          Color foreground,
                                          Color background,
                                          bool inverted) {
  if (!ctx->canvas->config.fg_only_enabled &&
      ((ctx->cur_inverted && !inverted) ||
       (ctx->cur_fg_direct.ch[3] != 0 && foreground.ch[3] == 0) ||
       (ctx->cur_bg_direct.ch[3] != 0 && background.ch[3] == 0))) {
    out = flush_chars(ctx, out);
    out = reset_attributes(ctx, out);
  }

  if (!ctx->cur_inverted && inverted) {
    out = flush_chars(ctx, out);
    out = term_info_emit_invert_colors(ctx->term_info, out);
  }

  return out;
}

static char *emit_attributes_truecolor(PrintCtx *ctx,
                                       char *out,
                                       Color foreground,
                                       Color background,
                                       bool inverted) {
  if (ctx->canvas->config.optimizations & OPTIMIZATION_REUSE_ATTRIBUTES) {
    out = prepare_truecolor_attributes(
        ctx, out, foreground, background, inverted);

    if (cmp_colors(foreground, ctx->cur_fg_direct)) {
      if (cmp_colors(background, ctx->cur_bg_direct) && background.ch[3] != 0) {
        out = flush_chars(ctx, out);
        out = term_info_emit_set_color_fgbg_direct(ctx->term_info,
                                                   out,
                                                   foreground.ch[0],
                                                   foreground.ch[1],
                                                   foreground.ch[2],
                                                   background.ch[0],
                                                   background.ch[1],
                                                   background.ch[2]);
      } else if (foreground.ch[3] != 0) {
        out = flush_chars(ctx, out);
        out = term_info_emit_set_color_fg_direct(ctx->term_info,
                                                 out,
                                                 foreground.ch[0],
                                                 foreground.ch[1],
                                                 foreground.ch[2]);
      }
    } else if (cmp_colors(background, ctx->cur_bg_direct) &&
               background.ch[3] != 0) {
      out = flush_chars(ctx, out);
      out = term_info_emit_set_color_bg_direct(ctx->term_info,
                                               out,
                                               background.ch[0],
                                               background.ch[1],
                                               background.ch[2]);
    }
  } else {
    out = flush_chars(ctx, out);
    out = reset_attributes(ctx, out);
    if (inverted) {
      out = term_info_emit_invert_colors(ctx->term_info, out);
    }

    if (foreground.ch[3] != 0) {
      if (background.ch[3] != 0) {
        out = term_info_emit_set_color_fgbg_direct(ctx->term_info,
                                                   out,
                                                   foreground.ch[0],
                                                   foreground.ch[1],
                                                   foreground.ch[2],
                                                   background.ch[0],
                                                   background.ch[1],
                                                   background.ch[2]);
      } else {
        out = term_info_emit_set_color_fg_direct(ctx->term_info,
                                                 out,
                                                 foreground.ch[0],
                                                 foreground.ch[1],
                                                 foreground.ch[2]);
      }
    } else if (background.ch[3] != 0) {
      out = term_info_emit_set_color_bg_direct(ctx->term_info,
                                               out,
                                               background.ch[0],
                                               background.ch[1],
                                               background.ch[2]);
    }
  }

  ctx->cur_fg_direct = foreground;
  ctx->cur_bg_direct = background;
  ctx->cur_inverted = inverted;
  return out;
}

static char *emit_ansi_truecolor(PrintCtx *ctx,
                                 char *out,
                                 size_t element_index,
                                 size_t i_max) {
  for (; element_index < i_max; element_index++) {
    CanvasCell *cell = &ctx->canvas->cells[element_index];
    Color foreground;
    Color background;

    /* Wide symbols have a zero code point in the rightmost cell */
    if (cell->c == 0) {
      continue;
    }

    unpack_color(cell->fg_color, &foreground);
    foreground =
        threshold_alpha(foreground, ctx->canvas->config.alpha_threshold);
    unpack_color(cell->bg_color, &background);
    background =
        threshold_alpha(background, ctx->canvas->config.alpha_threshold);

    bool inverted = foreground.ch[3] == 0 && background.ch[3] != 0;
    if (inverted) {
      Color transparent = foreground;
      foreground = background;
      background = transparent;
    }
    out = emit_attributes_truecolor(ctx, out, foreground, background, inverted);

    if (foreground.ch[3] == 0 && background.ch[3] == 0) {
      out = queue_char(ctx, out, ' ');
      if (element_index < i_max - 1 &&
          ctx->canvas->cells[element_index + 1].c == 0) {
        out = queue_char(ctx, out, ' ');
      }
    } else {
      out = queue_char(ctx, out, cell->c);
    }
  }

  return out;
}

static char *handle_attrs_with_reuse(PrintCtx *ctx,
                                     char *out,
                                     uint32_t foreground,
                                     uint32_t background,
                                     bool inverted,
                                     bool bold) {
  /* In FG-only mode, we can't use inverse color or bold because the
   * attribute reset would mess with the background color. */
  if (ctx->canvas->config.fg_only_enabled) {
    return out;
  }

  if ((ctx->cur_inverted && !inverted) || (ctx->cur_bold && !bold) ||
      (ctx->cur_fg != PALETTE_INDEX_TRANSPARENT &&
       foreground == PALETTE_INDEX_TRANSPARENT) ||
      (ctx->cur_bg != PALETTE_INDEX_TRANSPARENT &&
       background == PALETTE_INDEX_TRANSPARENT)) {
    out = flush_chars(ctx, out);
    out = reset_attributes(ctx, out);
  }

  if (!ctx->cur_inverted && inverted) {
    out = flush_chars(ctx, out);
    out = term_info_emit_invert_colors(ctx->term_info, out);
  }

  if (!ctx->cur_bold && bold) {
    out = flush_chars(ctx, out);
    out = term_info_emit_enable_bold(ctx->term_info, out);
  }

  return out;
}

static char *emit_attributes_256(PrintCtx *ctx,
                                 char *out,
                                 uint32_t foreground,
                                 uint32_t background,
                                 bool inverted) {
  if (ctx->canvas->config.optimizations & OPTIMIZATION_REUSE_ATTRIBUTES) {
    out = handle_attrs_with_reuse(
        ctx, out, foreground, background, inverted, false);

    if (foreground != ctx->cur_fg) {
      if (background != ctx->cur_bg &&
          background != PALETTE_INDEX_TRANSPARENT) {
        out = flush_chars(ctx, out);
        out = term_info_emit_set_color_fgbg_256(
            ctx->term_info, out, (uint8_t)(foreground), (uint8_t)(background));
      } else if (foreground != PALETTE_INDEX_TRANSPARENT) {
        out = flush_chars(ctx, out);
        out = term_info_emit_set_color_fg_256(
            ctx->term_info, out, (uint8_t)(foreground));
      }
    } else if (background != ctx->cur_bg &&
               background != PALETTE_INDEX_TRANSPARENT) {
      out = flush_chars(ctx, out);
      out = term_info_emit_set_color_bg_256(
          ctx->term_info, out, (uint8_t)(background));
    }
  } else {
    out = flush_chars(ctx, out);
    out = reset_attributes(ctx, out);
    if (inverted) {
      out = term_info_emit_invert_colors(ctx->term_info, out);
    }

    if (foreground != PALETTE_INDEX_TRANSPARENT) {
      if (background != PALETTE_INDEX_TRANSPARENT) {
        out = term_info_emit_set_color_fgbg_256(
            ctx->term_info, out, (uint8_t)(foreground), (uint8_t)(background));
      } else {
        out = term_info_emit_set_color_fg_256(
            ctx->term_info, out, (uint8_t)(foreground));
      }
    } else if (background != PALETTE_INDEX_TRANSPARENT) {
      out = term_info_emit_set_color_bg_256(
          ctx->term_info, out, (uint8_t)(background));
    }
  }

  ctx->cur_fg = foreground;
  ctx->cur_bg = background;
  ctx->cur_inverted = inverted;
  return out;
}

static char *
emit_ansi_256(PrintCtx *ctx, char *out, size_t element_index, size_t i_max) {
  for (; element_index < i_max; element_index++) {
    CanvasCell *cell = &ctx->canvas->cells[element_index];
    uint32_t foreground = 0;
    uint32_t background = 0;

    /* Wide symbols have a zero code point in the rightmost cell */
    if (cell->c == 0) {
      continue;
    }

    foreground = cell->fg_color;
    background = cell->bg_color;

    bool inverted = foreground == PALETTE_INDEX_TRANSPARENT &&
                    background != PALETTE_INDEX_TRANSPARENT;
    if (inverted) {
      foreground = background;
      background = PALETTE_INDEX_TRANSPARENT;
    }
    out = emit_attributes_256(ctx, out, foreground, background, inverted);

    if (foreground == PALETTE_INDEX_TRANSPARENT &&
        background == PALETTE_INDEX_TRANSPARENT) {
      out = queue_char(ctx, out, ' ');
      if (element_index < i_max - 1 &&
          ctx->canvas->cells[element_index + 1].c == 0) {
        out = queue_char(ctx, out, ' ');
      }
    } else {
      out = queue_char(ctx, out, cell->c);
    }
  }

  return out;
}

static char *emit_attributes_16(PrintCtx *ctx,
                                char *out,
                                uint32_t foreground,
                                uint32_t background,
                                bool inverted) {
  if (ctx->canvas->config.optimizations & OPTIMIZATION_REUSE_ATTRIBUTES) {
    out = handle_attrs_with_reuse(
        ctx, out, foreground, background, inverted, false);

    if (foreground != ctx->cur_fg) {
      if (background != ctx->cur_bg &&
          background != PALETTE_INDEX_TRANSPARENT) {
        out = flush_chars(ctx, out);
        out = term_info_emit_set_color_fgbg_16(
            ctx->term_info, out, (uint8_t)(foreground), (uint8_t)(background));
      } else if (foreground != PALETTE_INDEX_TRANSPARENT) {
        out = flush_chars(ctx, out);
        out = term_info_emit_set_color_fg_16(
            ctx->term_info, out, (uint8_t)(foreground));
      }
    } else if (background != ctx->cur_bg &&
               background != PALETTE_INDEX_TRANSPARENT) {
      out = flush_chars(ctx, out);
      out = term_info_emit_set_color_bg_16(
          ctx->term_info, out, (uint8_t)(background));
    }
  } else {
    out = flush_chars(ctx, out);
    out = reset_attributes(ctx, out);
    if (inverted) {
      out = term_info_emit_invert_colors(ctx->term_info, out);
    }

    if (foreground != PALETTE_INDEX_TRANSPARENT) {
      if (background != PALETTE_INDEX_TRANSPARENT) {
        out = term_info_emit_set_color_fgbg_16(
            ctx->term_info, out, (uint8_t)(foreground), (uint8_t)(background));
      } else {
        out = term_info_emit_set_color_fg_16(
            ctx->term_info, out, (uint8_t)(foreground));
      }
    } else if (background != PALETTE_INDEX_TRANSPARENT) {
      out = term_info_emit_set_color_bg_16(
          ctx->term_info, out, (uint8_t)(background));
    }
  }

  ctx->cur_fg = foreground;
  ctx->cur_bg = background;
  ctx->cur_inverted = inverted;
  return out;
}

/* Uses aixterm control codes for bright colors */
static char *
emit_ansi_16(PrintCtx *ctx, char *out, size_t element_index, size_t i_max) {
  for (; element_index < i_max; element_index++) {
    CanvasCell *cell = &ctx->canvas->cells[element_index];
    uint32_t foreground = 0;
    uint32_t background = 0;

    /* Wide symbols have a zero code point in the rightmost cell */
    if (cell->c == 0) {
      continue;
    }

    foreground = cell->fg_color;
    background = cell->bg_color;

    bool inverted = foreground == PALETTE_INDEX_TRANSPARENT &&
                    background != PALETTE_INDEX_TRANSPARENT;
    if (inverted) {
      foreground = background;
      background = PALETTE_INDEX_TRANSPARENT;
    }
    out = emit_attributes_16(ctx, out, foreground, background, inverted);

    if (foreground == PALETTE_INDEX_TRANSPARENT &&
        background == PALETTE_INDEX_TRANSPARENT) {
      out = queue_char(ctx, out, ' ');
      if (element_index < i_max - 1 &&
          ctx->canvas->cells[element_index + 1].c == 0) {
        out = queue_char(ctx, out, ' ');
      }
    } else {
      out = queue_char(ctx, out, cell->c);
    }
  }

  return out;
}

static char *emit_attributes_16_8(PrintCtx *ctx,
                                  char *out,
                                  uint32_t foreground,
                                  uint32_t background,
                                  bool inverted) {
  enum { BASE_ANSI_COLOR_MASK = 7 };
  bool bold = foreground > BASE_ANSI_COLOR_MASK &&
              foreground < PALETTE_INDEX_TRANSPARENT;
  if (ctx->canvas->config.optimizations & OPTIMIZATION_REUSE_ATTRIBUTES) {
    out = handle_attrs_with_reuse(
        ctx, out, foreground, background, inverted, bold);

    bool fg_changed = foreground != ctx->cur_fg;
    bool bg_changed =
        background != ctx->cur_bg && background != PALETTE_INDEX_TRANSPARENT;
    if (fg_changed && bg_changed) {
      out = flush_chars(ctx, out);
      out = term_info_emit_set_color_fgbg_8(ctx->term_info,
                                            out,
                                            foreground & BASE_ANSI_COLOR_MASK,
                                            (uint8_t)background);
    } else if (fg_changed && foreground != PALETTE_INDEX_TRANSPARENT) {
      out = flush_chars(ctx, out);
      out = term_info_emit_set_color_fg_8(
          ctx->term_info, out, foreground & BASE_ANSI_COLOR_MASK);
    } else if (bg_changed) {
      out = flush_chars(ctx, out);
      out = term_info_emit_set_color_bg_8(
          ctx->term_info, out, (uint8_t)(background));
    }
  } else {
    out = flush_chars(ctx, out);
    out = reset_attributes(ctx, out);
    if (inverted) {
      out = term_info_emit_invert_colors(ctx->term_info, out);
    }
    if (foreground > BASE_ANSI_COLOR_MASK) {
      out = term_info_emit_enable_bold(ctx->term_info, out);
    }

    if (foreground != PALETTE_INDEX_TRANSPARENT) {
      if (background != PALETTE_INDEX_TRANSPARENT) {
        out = term_info_emit_set_color_fgbg_8(ctx->term_info,
                                              out,
                                              foreground & BASE_ANSI_COLOR_MASK,
                                              (uint8_t)(background));
      } else {
        out = term_info_emit_set_color_fg_8(
            ctx->term_info, out, foreground & BASE_ANSI_COLOR_MASK);
      }
    } else if (background != PALETTE_INDEX_TRANSPARENT) {
      out = term_info_emit_set_color_bg_8(
          ctx->term_info, out, (uint8_t)(background));
    }
  }

  ctx->cur_fg = foreground;
  ctx->cur_bg = background;
  ctx->cur_inverted = inverted;
  ctx->cur_bold = bold;
  return out;
}

/* Uses bold for bright FG colors. */
static char *
emit_ansi_16_8(PrintCtx *ctx, char *out, size_t element_index, size_t i_max) {
  for (; element_index < i_max; element_index++) {
    CanvasCell *cell = &ctx->canvas->cells[element_index];
    uint32_t foreground = 0;
    uint32_t background = 0;

    /* Wide symbols have a zero code point in the rightmost cell */
    if (cell->c == 0) {
      continue;
    }

    foreground = cell->fg_color;
    background = cell->bg_color;

    bool inverted = foreground == PALETTE_INDEX_TRANSPARENT &&
                    background != PALETTE_INDEX_TRANSPARENT;
    if (inverted) {
      foreground = background;
      background = PALETTE_INDEX_TRANSPARENT;
    }
    out = emit_attributes_16_8(ctx, out, foreground, background, inverted);

    if (foreground == PALETTE_INDEX_TRANSPARENT &&
        background == PALETTE_INDEX_TRANSPARENT) {
      out = queue_char(ctx, out, ' ');
      if (element_index < i_max - 1 &&
          ctx->canvas->cells[element_index + 1].c == 0) {
        out = queue_char(ctx, out, ' ');
      }
    } else {
      out = queue_char(ctx, out, cell->c);
    }
  }

  return out;
}

static char *emit_ansi_fgbg_bgfg(PrintCtx *ctx,
                                 char *out,
                                 size_t element_index,
                                 size_t i_max) {
  uint32_t blank_symbol = 0;

  if (symbol_map_has_symbol(&ctx->canvas->config.symbol_map, ' ')) {
    blank_symbol = ' ';
  } else if (symbol_map_has_symbol(&ctx->canvas->config.symbol_map,
                                   CODEPOINT_FULL_BLOCK /* Solid block */)) {
    blank_symbol = CODEPOINT_FULL_BLOCK;
  }

  for (; element_index < i_max; element_index++) {
    CanvasCell *cell = &ctx->canvas->cells[element_index];
    bool invert = false;
    uint32_t code_point = cell->c;

    /* Wide symbols have a zero code point in the rightmost cell */
    if (code_point == 0) {
      continue;
    }

    /* Replace with blank symbol only if this is a single-width cell */
    if (cell->fg_color == cell->bg_color && blank_symbol != 0 &&
        (element_index == i_max - 1 ||
         (ctx->canvas->cells[element_index + 1].c != 0))) {
      code_point = blank_symbol;
      if (blank_symbol == CODEPOINT_FULL_BLOCK) {
        invert = true;
      }
    }

    if (cell->bg_color == PALETTE_INDEX_FG) {
      invert ^= true;
    }

    bool reuse =
        ctx->canvas->config.optimizations & OPTIMIZATION_REUSE_ATTRIBUTES;
    if (!reuse || ctx->cur_inverted != invert) {
      out = flush_chars(ctx, out);
      if (invert) {
        out = term_info_emit_invert_colors(ctx->term_info, out);
      } else {
        out = reset_attributes(ctx, out);
      }
      if (reuse) {
        ctx->cur_inverted = invert;
      }
    }

    out = queue_char(ctx, out, code_point);
  }

  return out;
}

static char *
emit_ansi_fgbg(PrintCtx *ctx, char *out, size_t element_index, size_t i_max) {
  for (; element_index < i_max; element_index++) {
    CanvasCell *cell = &ctx->canvas->cells[element_index];

    /* Wide symbols have a zero code point in the rightmost cell */
    if (cell->c == 0) {
      continue;
    }

    out = queue_char(ctx, out, cell->c);
  }

  return out;
}

static void prealloc_string(StringBuffer *string, int n_cells) {
  enum { UTF8_BYTES_PER_CELL = 6 };
  size_t needed_len = 0;

  /* Each cell produces at most three control sequences and six bytes
   * for the UTF-8 character. Each row may add one seq and one newline. */
  needed_len = (((size_t)n_cells + 1) *
                ((TERM_SEQ_LENGTH_MAX * 3) + UTF8_BYTES_PER_CELL)) +
               1;

  if (string->capacity - string->len < needed_len) {
    size_t current_len = string->len;
    string_resize(string, string->len + (needed_len * 2));
    string->len = current_len;
  }
}

static char *build_ansi_row(PrintCtx *ctx, int row, char *out) {
  Canvas *canvas = NULL;
  size_t element_index = 0;
  size_t i_max = 0;

  canvas = ctx->canvas;
  element_index = (size_t)row * (size_t)canvas->config.width;
  i_max = (size_t)(row + 1) * (size_t)canvas->config.width;

  if (row == 0 && canvas->config.canvas_mode != CANVAS_MODE_FGBG) {
    if (canvas->config.fg_only_enabled) {
      out = reset_fg(ctx, out);
    } else {
      out = reset_attributes(ctx, out);
    }
  }

  switch (canvas->config.canvas_mode) {
    case CANVAS_MODE_TRUECOLOR:
      out = emit_ansi_truecolor(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_INDEXED_256:
    case CANVAS_MODE_INDEXED_240:
      out = emit_ansi_256(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_INDEXED_16:
      out = emit_ansi_16(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_INDEXED_16_8:
      out = emit_ansi_16_8(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_INDEXED_8:
      out = emit_ansi_16(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_FGBG_BGFG:
      out = emit_ansi_fgbg_bgfg(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_FGBG:
      out = emit_ansi_fgbg(ctx, out, element_index, i_max);
      break;
    case CANVAS_MODE_MAX:
      abort();
      break;
    default:
      abort();
  }

  out = flush_chars(ctx, out);

  /* Avoid control codes in FGBG mode. Don't reset attributes when BG
   * is held, to preserve any BG color set previously. */
  if (canvas->config.canvas_mode != CANVAS_MODE_FGBG) {
    if (canvas->config.fg_only_enabled) {
      out = reset_fg(ctx, out);
    } else {
      out = reset_attributes(ctx, out);
    }
  }

  return out;
}

static StringBuffer *build_ansi_gstring(Canvas *canvas, TermInfo *term_info) {
  StringBuffer *string = string_new("");
  PrintCtx ctx = {0};
  int element_index = 0;

  ctx.canvas = canvas;
  ctx.term_info = term_info;

  for (element_index = 0; element_index < canvas->config.height;
       element_index++) {
    char *out = NULL;

    prealloc_string(string, canvas->config.width);
    out = string->str + string->len;

    out = build_ansi_row(&ctx, element_index, out);

    /* Rows end in a newline, except for the last one. This allows for
     * filling the display area while avoiding a blank bottom row. */
    if (element_index < canvas->config.height - 1) {
      *(out++) = '\n';
    }

    *out = '\0';
    string->len = (size_t)(out - string->str);
  }

  return string;
}

static void build_ansi_gstring_array(Canvas *canvas,
                                     TermInfo *term_info,
                                     StringBuffer ***array_out,
                                     int *array_len_out) {
  PrintCtx ctx = {0};
  StringBuffer **array = NULL;
  int element_index = 0;

  ctx.canvas = canvas;
  ctx.term_info = term_info;

  array = (StringBuffer **)allocate_array(
      (size_t)canvas->config.height + 1U, sizeof(StringBuffer *), false);

  for (element_index = 0; element_index < canvas->config.height;
       element_index++) {
    StringBuffer *string = string_new("");
    char *out = NULL;

    prealloc_string(string, canvas->config.width);
    out = string->str + string->len;

    out = build_ansi_row(&ctx, element_index, out);
    *out = '\0';

    string->len = (size_t)(out - string->str);
    array[element_index] = string;
  }

  array[canvas->config.height] = NULL;
  *array_out = array;

  if (array_len_out) {
    *array_len_out = canvas->config.height;
  }
}

StringBuffer *canvas_print_symbols(Canvas *canvas, TermInfo *term_info) {
  assert(canvas != NULL);
  assert(term_info != NULL);

  return build_ansi_gstring(canvas, term_info);
}

void canvas_print_symbol_rows(Canvas *canvas,
                              TermInfo *term_info,
                              StringBuffer ***array_out,
                              int *array_len_out) {
  assert(canvas != NULL);
  assert(term_info != NULL);
  assert(array_out != NULL);

  build_ansi_gstring_array(canvas, term_info, array_out, array_len_out);
}
