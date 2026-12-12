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

#include "term-db.h"
#include <stdbool.h>
#include <stddef.h>
#include "common.h"
#include "symbol-map.h"
#include "term-info.h"

/* ------- *
 * Helpers *
 * ------- */

/* ------------------------------ *
 * Definitions for terminal table *
 * ------------------------------ */

/* Sequence inheritance
 * --------------------
 *
 * For inherited seqs:
 *
 * - If either inner or outer sequence is NULL, use outer sequence.
 * - Otherwise, use inner sequence.

 * The last rule is a special case that allows for using the inner term's
 * sequences while clearing them if the outer term does not support the
 * sequence at all. This is useful for muxers (e.g. fbterm supports 256 colors,
 * but with private seqs; we want to use the inner mux' corresponding seqs).
 *
 * For sequences not listed as inheritable:
 *
 * - Always pick the inner sequence.
 */

/* These make the table more readable */

/* Common symbol capabilities */

typedef enum {
  TERM_TYPE_TERM,
  TERM_TYPE_MUX,
  TERM_TYPE_APP,

  TERM_TYPE_MAX
} TermType;

typedef enum {
  ENV_OP_INCL, /* Include if true */
  ENV_OP_EXCL  /* Exclude if not true */
} EnvOp;

typedef enum {
  ENV_CMP_ISSET,
  ENV_CMP_EXACT,
  ENV_CMP_PREFIX,
  ENV_CMP_SUFFIX,
  ENV_CMP_VER_GE
} EnvCmp;

typedef struct {
  EnvOp op;
  EnvCmp cmp;
  const char *key;
  const char *value;
  int priority;
} EnvRule;

typedef struct {
  TermSeq seq;
  const char *str;
} SeqStr;

typedef struct {
  PixelMode pixel_mode;
  bool need_passthrough;
} PixelModePassthrough;

enum { ENV_RULE_MAX = 8, SEQ_LIST_MAX = 12 };

typedef struct {
  const char *name;
  const char *variant;
  const char *version;
  const TermSeq *inherit_seqs;
  const PixelModePassthrough *pixel_pt;
  const SeqStr *seqs[SEQ_LIST_MAX];
  const EnvRule env_rules[ENV_RULE_MAX];
  TermType type;
  Passthrough passthrough;
  TermQuirks quirks;
  SymbolTags safe_symbol_tags;
} TermDef;

static const SeqStr VT220_SEQS[] = {
    {TERM_SEQ_RESET_TERMINAL_SOFT, "\033[!p"},
    {TERM_SEQ_RESET_TERMINAL_HARD, "\033c"},
    {TERM_SEQ_RESET_ATTRIBUTES, "\033[0m"},
    {TERM_SEQ_CLEAR, "\033[2J"},
    {TERM_SEQ_ENABLE_BOLD, "\033[1m"},
    {TERM_SEQ_INVERT_COLORS, "\033[7m"},
    {TERM_SEQ_CURSOR_TO_TOP_LEFT, "\033[0H"},
    {TERM_SEQ_CURSOR_TO_BOTTOM_LEFT, "\033[9999;1H"},
    {TERM_SEQ_CURSOR_TO_POS, "\033[%2;%1H"},
    {TERM_SEQ_CURSOR_UP, "\033[%1A"},
    {TERM_SEQ_CURSOR_UP_1, "\033[A"},
    {TERM_SEQ_CURSOR_DOWN, "\033[%1B"},
    {TERM_SEQ_CURSOR_DOWN_1, "\033[B"},
    {TERM_SEQ_CURSOR_LEFT, "\033[%1D"},
    {TERM_SEQ_CURSOR_LEFT_1, "\033[D"},
    {TERM_SEQ_CURSOR_RIGHT, "\033[%1C"},
    {TERM_SEQ_CURSOR_RIGHT_1, "\033[C"},
    {TERM_SEQ_CURSOR_UP_SCROLL, "\033M"},
    {TERM_SEQ_CURSOR_DOWN_SCROLL, "\033D"},
    {TERM_SEQ_INSERT_CELLS, "\033[%1@"},
    {TERM_SEQ_DELETE_CELLS, "\033[%1P"},
    {TERM_SEQ_INSERT_ROWS, "\033[%1L"},
    {TERM_SEQ_DELETE_ROWS, "\033[%1M"},
    {TERM_SEQ_SET_SCROLLING_ROWS, "\033[%1;%2r"},
    {TERM_SEQ_ENABLE_INSERT, "\033[4h"},
    {TERM_SEQ_DISABLE_INSERT, "\033[4l"},
    {TERM_SEQ_ENABLE_CURSOR, "\033[?25h"},
    {TERM_SEQ_DISABLE_CURSOR, "\033[?25l"},
    {TERM_SEQ_ENABLE_ECHO, "\033[12l"},
    {TERM_SEQ_DISABLE_ECHO, "\033[12h"},
    {TERM_SEQ_ENABLE_WRAP, "\033[?7h"},
    {TERM_SEQ_DISABLE_WRAP, "\033[?7l"},
    {TERM_SEQ_RESET_SCROLLING_ROWS, "\033[r"},
    {TERM_SEQ_SAVE_CURSOR_POS, "\033[s"},
    {TERM_SEQ_RESTORE_CURSOR_POS, "\033[u"},

    /* These are actually xterm seqs, but we'll allow it */

    {TERM_SEQ_ENABLE_ALT_SCREEN, "\033[1049h"},
    {TERM_SEQ_DISABLE_ALT_SCREEN, "\033[1049l"},

    {TERM_SEQ_QUERY_PRIMARY_DEVICE_ATTRIBUTES, "\033[0c"},
    {TERM_SEQ_PRIMARY_DEVICE_ATTRIBUTES, "\033[?%vc"},

    {TERM_SEQ_RESET_DEFAULT_FG, "\033]110\033\\"},
    {TERM_SEQ_SET_DEFAULT_FG, "\033]10;rgb:%1/%2/%3\033\\"},
    {TERM_SEQ_QUERY_DEFAULT_FG, "\033]10;?\033\\"},

    {TERM_SEQ_RESET_DEFAULT_BG, "\033]111\033\\"},
    {TERM_SEQ_SET_DEFAULT_BG, "\033]11;rgb:%1/%2/%3\033\\"},
    {TERM_SEQ_QUERY_DEFAULT_BG, "\033]11;?\033\\"},

    /* XTWINOPS */

    {TERM_SEQ_QUERY_TEXT_AREA_SIZE_CELLS, "\033[18t"},
    {TERM_SEQ_TEXT_AREA_SIZE_CELLS, "\033[8;%1;%2t"},

    {TERM_SEQ_QUERY_TEXT_AREA_SIZE_PX, "\033[14t"},
    {TERM_SEQ_TEXT_AREA_SIZE_PX, "\033[4;%1;%2t"},

    {TERM_SEQ_QUERY_CELL_SIZE_PX, "\033[16t"},
    {TERM_SEQ_CELL_SIZE_PX, "\033[6;%1;%2t"},

    /* OSC 8 hyperlinks */

    {TERM_SEQ_BEGIN_HYPERLINK, "\033]8;;"},
    {TERM_SEQ_BEGIN_HYPERLINK_ANCHOR, "\033\\"},
    {TERM_SEQ_END_HYPERLINK, "\033]8;;\033\\"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr SIXEL_SEQS[] = {
    {TERM_SEQ_BEGIN_SIXELS, "\033P%1;%2;%3q"},
    {TERM_SEQ_END_SIXELS, "\033\\"},
    {TERM_SEQ_ENABLE_SIXEL_SCROLLING, "\033[?80l"},
    {TERM_SEQ_DISABLE_SIXEL_SCROLLING, "\033[?80h"},
    {TERM_SEQ_SET_SIXEL_ADVANCE_DOWN, "\033[?8452l"},
    {TERM_SEQ_SET_SIXEL_ADVANCE_RIGHT, "\033[?8452h"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr COLOR_DIRECT_SEQS[] = {
    /* ISO 8613-6 */
    {TERM_SEQ_SET_COLOR_FG_DIRECT, "\033[38;2;%1;%2;%3m"},
    {TERM_SEQ_SET_COLOR_BG_DIRECT, "\033[48;2;%1;%2;%3m"},
    {TERM_SEQ_SET_COLOR_FGBG_DIRECT, "\033[38;2;%1;%2;%3;48;2;%4;%5;%6m"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr COLOR_256_SEQS[] = {
    {TERM_SEQ_SET_COLOR_FG_256, "\033[38;5;%1m"},
    {TERM_SEQ_SET_COLOR_BG_256, "\033[48;5;%1m"},
    {TERM_SEQ_SET_COLOR_FGBG_256, "\033[38;5;%1;48;5;%2m"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr COLOR_16_SEQS[] = {
    {TERM_SEQ_SET_COLOR_FG_16, "\033[%1m"},
    {TERM_SEQ_SET_COLOR_BG_16, "\033[%1m"},
    {TERM_SEQ_SET_COLOR_FGBG_16, "\033[%1;%2m"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr COLOR_8_SEQS[] = {
    {TERM_SEQ_SET_COLOR_FG_8, "\033[%1m"},
    {TERM_SEQ_SET_COLOR_BG_8, "\033[%1m"},
    {TERM_SEQ_SET_COLOR_FGBG_8, "\033[%1;%2m"},

    /* ECMA-48 3rd ed. March 1984 */
    {TERM_SEQ_RESET_COLOR_FG, "\033[39m"},
    {TERM_SEQ_RESET_COLOR_BG, "\033[49m"},
    {TERM_SEQ_RESET_COLOR_FGBG, "\033[39;49m"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr KITTY_SEQS[] = {
    {TERM_SEQ_BEGIN_KITTY_IMMEDIATE_IMAGE_V1,
     "\033_Ga=T,f=%1,s=%2,v=%3,c=%4,r=%5,m=1,q=2\033\\"},
    {TERM_SEQ_END_KITTY_IMAGE, "\033_Gm=0\033\\"},
    {TERM_SEQ_BEGIN_KITTY_IMAGE_CHUNK, "\033_Gm=1;"},
    {TERM_SEQ_END_KITTY_IMAGE_CHUNK, "\033\\"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr KITTY_VIRT_SEQS[] = {
    {TERM_SEQ_BEGIN_KITTY_IMMEDIATE_VIRT_IMAGE_V1,
     "\033_Ga=T,U=1,q=2,f=%1,s=%2,v=%3,c=%4,r=%5,i=%6,m=1\033\\"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr ITERM2_SEQS[] = {
    {TERM_SEQ_BEGIN_ITERM2_IMAGE,
     "\033]1337;File=inline=1;width=%1;height=%2;preserveAspectRatio=0:"},
    {TERM_SEQ_END_ITERM2_IMAGE, "\a"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr TMUX_SEQS[] = {
    {TERM_SEQ_BEGIN_TMUX_PASSTHROUGH, "\033Ptmux;"},
    {TERM_SEQ_END_TMUX_PASSTHROUGH, "\033\\"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr SCREEN_SEQS[] = {
    {TERM_SEQ_BEGIN_SCREEN_PASSTHROUGH, "\033P"},
    {TERM_SEQ_END_SCREEN_PASSTHROUGH, "\033\\"},

    {TERM_SEQ_MAX, NULL}};

static const SeqStr *const FALLBACK_LIST[] = {VT220_SEQS,
                                              COLOR_DIRECT_SEQS,
                                              COLOR_256_SEQS,
                                              COLOR_16_SEQS,
                                              COLOR_8_SEQS,
                                              SIXEL_SEQS,
                                              KITTY_SEQS,
                                              KITTY_VIRT_SEQS,
                                              ITERM2_SEQS,
                                              SCREEN_SEQS,
                                              TMUX_SEQS,
                                              NULL};

/* Parse various version formats into a single integer for comparisons.
 * E.g. "1.2.3", "20240912", "XTerm(388)". */
static void add_seqs(TermInfo *term_info, const SeqStr *seqstr) {
  int element_index = 0;

  if (!seqstr) {
    return;
  }

  for (element_index = 0; seqstr[element_index].str; element_index++) {
    term_info_set_seq(
        term_info, seqstr[element_index].seq, seqstr[element_index].str, NULL);
  }
}

static void add_seq_list(TermInfo *term_info, const SeqStr *const *seqlist) {
  int element_index = 0;

  if (!seqlist) {
    return;
  }

  for (element_index = 0; seqlist[element_index]; element_index++) {
    add_seqs(term_info, seqlist[element_index]);
  }
}

/* Terminal identifiers have three parts: name, variant and version.
 * Either or both of variant and version can be omitted. If version is
 * present but variant isn't, variant is replaced with a "*" placeholder.
 *
 * Examples of syntactically valid identifiers:
 *
 * vte
 * vte-256color
 * mlterm-*-3.9.3
 * xterm-256color-XTerm(389)
 */
TermInfo *term_db_get_fallback_info(void) {
  TermInfo *term_info = NULL;

  term_info = term_info_new();
  add_seq_list(term_info, FALLBACK_LIST);

  return term_info;
}
