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

#include "term-info.h"
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"
#include "internal/string-util.h"
#include "renderer-support.h"
#include "support.h"
#include "symbol-map.h"

/**
 * SECTION:chafa-term-info
 * @title: TermInfo
 * @short_description: Describes a particular terminal type
 *
 * A #TermInfo describes the characteristics of one particular kind
 * of display terminal. It stores control sequences that can be used to
 * move the cursor, change text attributes, mark the beginning and end of
 * sixel graphics data, etc.
 *
 * #TermInfo also implements an efficient low-level API for formatting
 * these sequences with marshaled arguments so they can be sent to the
 * terminal.
 **/

/**
 * TermSeq:
 * @TERM_SEQ_RESET_TERMINAL_SOFT: Reset the terminal to configured
 * defaults.
 * @TERM_SEQ_RESET_TERMINAL_HARD: Reset the terminal to factory defaults.
 * @TERM_SEQ_RESET_ATTRIBUTES: Reset active graphics rendition (colors and
 * other attributes) to terminal defaults.
 * @TERM_SEQ_CLEAR: Clear the screen.
 * @TERM_SEQ_INVERT_COLORS: Invert foreground and background colors
 * (disable with RESET_ATTRIBUTES).
 * @TERM_SEQ_CURSOR_TO_TOP_LEFT: Move cursor to top left of screen.
 * @TERM_SEQ_CURSOR_TO_BOTTOM_LEFT: Move cursor to bottom left of screen.
 * @TERM_SEQ_CURSOR_TO_POS: Move cursor to specific position.
 * @TERM_SEQ_CURSOR_UP_1: Move cursor up one cell.
 * @TERM_SEQ_CURSOR_UP: Move cursor up N cells.
 * @TERM_SEQ_CURSOR_DOWN_1: Move cursor down one cell.
 * @TERM_SEQ_CURSOR_DOWN: Move cursor down N cells.
 * @TERM_SEQ_CURSOR_LEFT_1: Move cursor left one cell.
 * @TERM_SEQ_CURSOR_LEFT: Move cursor left N cells.
 * @TERM_SEQ_CURSOR_RIGHT_1: Move cursor right one cell.
 * @TERM_SEQ_CURSOR_RIGHT: Move cursor right N cells.
 * @TERM_SEQ_CURSOR_UP_SCROLL: Move cursor up one cell. Scroll area
 * contents down when at the edge.
 * @TERM_SEQ_CURSOR_DOWN_SCROLL: Move cursor down one cell. Scroll area
 * contents up when at the edge.
 * @TERM_SEQ_INSERT_CELLS: Insert blank cells at cursor position.
 * @TERM_SEQ_DELETE_CELLS: Delete cells at cursor position.
 * @TERM_SEQ_INSERT_ROWS: Insert rows at cursor position.
 * @TERM_SEQ_DELETE_ROWS: Delete rows at cursor position.
 * @TERM_SEQ_SET_SCROLLING_ROWS: Set scrolling area extents.
 * @TERM_SEQ_ENABLE_INSERT: Enable insert mode.
 * @TERM_SEQ_DISABLE_INSERT: Disable insert mode.
 * @TERM_SEQ_ENABLE_CURSOR: Show the cursor.
 * @TERM_SEQ_DISABLE_CURSOR: Hide the cursor.
 * @TERM_SEQ_ENABLE_ECHO: Make the terminal echo input locally.
 * @TERM_SEQ_DISABLE_ECHO: Don't echo input locally.
 * @TERM_SEQ_ENABLE_WRAP: Make cursor wrap around to the next row after
 * output in the final column.
 * @TERM_SEQ_DISABLE_WRAP: Make cursor stay in place after output to the
 * final column.
 * @TERM_SEQ_SET_COLOR_FG_DIRECT: Set foreground color
 * (directcolor/truecolor).
 * @TERM_SEQ_SET_COLOR_BG_DIRECT: Set background color
 * (directcolor/truecolor).
 * @TERM_SEQ_SET_COLOR_FGBG_DIRECT: Set foreground and background color
 * (directcolor/truecolor).
 * @TERM_SEQ_SET_COLOR_FG_256: Set foreground color (256 colors).
 * @TERM_SEQ_SET_COLOR_BG_256: Set background color (256 colors).
 * @TERM_SEQ_SET_COLOR_FGBG_256: Set foreground and background colors (256
 * colors).
 * @TERM_SEQ_SET_COLOR_FG_16: Set foreground color (16 colors).
 * @TERM_SEQ_SET_COLOR_BG_16: Set background color (16 colors).
 * @TERM_SEQ_SET_COLOR_FGBG_16: Set foreground and background colors (16
 * colors).
 * @TERM_SEQ_BEGIN_SIXELS: Begin sixel image data.
 * @TERM_SEQ_END_SIXELS: End sixel image data.
 * @TERM_SEQ_REPEAT_CHAR: Repeat previous character N times.
 * @TERM_SEQ_BEGIN_KITTY_IMMEDIATE_IMAGE_V1: Begin upload of Kitty image
 * for immediate display at cursor.
 * @TERM_SEQ_END_KITTY_IMAGE: End of Kitty image upload.
 * @TERM_SEQ_BEGIN_KITTY_IMAGE_CHUNK: Begin Kitty image data chunk.
 * @TERM_SEQ_END_KITTY_IMAGE_CHUNK: End Kitty image data chunk.
 * @TERM_SEQ_BEGIN_ITERM2_IMAGE: Begin iTerm2 image data.
 * @TERM_SEQ_END_ITERM2_IMAGE: End of iTerm2 image data.
 * @TERM_SEQ_ENABLE_SIXEL_SCROLLING: Enable sixel scrolling.
 * @TERM_SEQ_DISABLE_SIXEL_SCROLLING: Disable sixel scrolling.
 * @TERM_SEQ_ENABLE_BOLD: Enable boldface (disable with RESET_ATTRIBUTES).
 * @TERM_SEQ_SET_COLOR_FG_8: Set foreground color (8 colors).
 * @TERM_SEQ_SET_COLOR_BG_8: Set background color (8 colors).
 * @TERM_SEQ_SET_COLOR_FGBG_8: Set foreground and background colors (8
 * colors).
 * @TERM_SEQ_RESET_DEFAULT_FG: Reset the default FG color to the
 * terminal's default.
 * @TERM_SEQ_SET_DEFAULT_FG: Set the default FG to a specific RGB color.
 * @TERM_SEQ_QUERY_DEFAULT_FG: Query the default FG color.
 * @TERM_SEQ_RESET_DEFAULT_BG: Reset the default BG color to the
 * terminal's default.
 * @TERM_SEQ_SET_DEFAULT_BG: Set the default BG to a specific RGB color.
 * @TERM_SEQ_QUERY_DEFAULT_BG: Query the default BG color.
 * @TERM_SEQ_QUERY_PRIMARY_DEVICE_ATTRIBUTES: Query the primary device
 * attributes.
 * @TERM_SEQ_PRIMARY_DEVICE_ATTRIBUTES: Indicate the primary device
 * attributes.
 * @TERM_SEQ_QUERY_CELL_SIZE_PX: Query the character cell size in pixels.
 * @TERM_SEQ_CELL_SIZE_PX: Indicate the character cell size in pixels.
 * @TERM_SEQ_QUERY_TEXT_AREA_SIZE_CELLS: Query the text area size in
 * character cells.
 * @TERM_SEQ_TEXT_AREA_SIZE_CELLS: Indicate the text area size in
 * character cells.
 * @TERM_SEQ_QUERY_TEXT_AREA_SIZE_PX: Query the text area size in pixels.
 * @TERM_SEQ_TEXT_AREA_SIZE_PX: Indicate the text area size in pixels.
 * @TERM_SEQ_RETURN_KEY: Return key.
 * @TERM_SEQ_BACKSPACE_KEY: Backspace key.
 * @TERM_SEQ_TAB_KEY: Tab key.
 * @TERM_SEQ_TAB_SHIFT_KEY: Shift + tab key.
 * @TERM_SEQ_UP_KEY: Up key.
 * @TERM_SEQ_UP_CTRL_KEY: Ctrl + up key.
 * @TERM_SEQ_UP_SHIFT_KEY: Shift + up key.
 * @TERM_SEQ_DOWN_KEY: Down key.
 * @TERM_SEQ_DOWN_CTRL_KEY: Ctrl + down key.
 * @TERM_SEQ_DOWN_SHIFT_KEY: Shift + down key.
 * @TERM_SEQ_LEFT_KEY: Left key.
 * @TERM_SEQ_LEFT_CTRL_KEY: Ctrl + left key.
 * @TERM_SEQ_LEFT_SHIFT_KEY: Shift + left key.
 * @TERM_SEQ_RIGHT_KEY: Right key.
 * @TERM_SEQ_RIGHT_CTRL_KEY: Ctrl + right key.
 * @TERM_SEQ_RIGHT_SHIFT_KEY: Shift + right key.
 * @TERM_SEQ_PAGE_UP_KEY: Page up key.
 * @TERM_SEQ_PAGE_UP_CTRL_KEY: Ctrl + page up key.
 * @TERM_SEQ_PAGE_UP_SHIFT_KEY: Shift + page up key.
 * @TERM_SEQ_PAGE_DOWN_KEY: Page down key.
 * @TERM_SEQ_PAGE_DOWN_CTRL_KEY: Ctrl + page down key.
 * @TERM_SEQ_PAGE_DOWN_SHIFT_KEY: Shift + page down key.
 * @TERM_SEQ_HOME_KEY: Home key.
 * @TERM_SEQ_HOME_CTRL_KEY: Ctrl + home key.
 * @TERM_SEQ_HOME_SHIFT_KEY: Shift + home key.
 * @TERM_SEQ_END_KEY: End key.
 * @TERM_SEQ_END_CTRL_KEY: Ctrl + end key.
 * @TERM_SEQ_END_SHIFT_KEY: Shift + end key.
 * @TERM_SEQ_INSERT_KEY: Insert key.
 * @TERM_SEQ_INSERT_CTRL_KEY: Ctrl + insert key.
 * @TERM_SEQ_INSERT_SHIFT_KEY: Shift + insert key.
 * @TERM_SEQ_DELETE_KEY: Delete key.
 * @TERM_SEQ_DELETE_CTRL_KEY: Ctrl + delete key.
 * @TERM_SEQ_DELETE_SHIFT_KEY: Shift + delete key.
 * @TERM_SEQ_F1_KEY: F1 key.
 * @TERM_SEQ_F1_CTRL_KEY: Ctrl + F1 key.
 * @TERM_SEQ_F1_SHIFT_KEY: Shift + F1 key.
 * @TERM_SEQ_F2_KEY: F2 key.
 * @TERM_SEQ_F2_CTRL_KEY: Ctrl + F2 key.
 * @TERM_SEQ_F2_SHIFT_KEY: Shift + F2 key.
 * @TERM_SEQ_F3_KEY: F3 key.
 * @TERM_SEQ_F3_CTRL_KEY: Ctrl + F3 key.
 * @TERM_SEQ_F3_SHIFT_KEY: Shift + F3 key.
 * @TERM_SEQ_F4_KEY: F4 key.
 * @TERM_SEQ_F4_CTRL_KEY: Ctrl + F4 key.
 * @TERM_SEQ_F4_SHIFT_KEY: Shift + F4 key.
 * @TERM_SEQ_F5_KEY: F5 key.
 * @TERM_SEQ_F5_CTRL_KEY: Ctrl + F5 key.
 * @TERM_SEQ_F5_SHIFT_KEY: Shift + F5 key.
 * @TERM_SEQ_F6_KEY: F6 key.
 * @TERM_SEQ_F6_CTRL_KEY: Ctrl + F6 key.
 * @TERM_SEQ_F6_SHIFT_KEY: Shift + F6 key.
 * @TERM_SEQ_F7_KEY: F7 key.
 * @TERM_SEQ_F7_CTRL_KEY: Ctrl + F7 key.
 * @TERM_SEQ_F7_SHIFT_KEY: Shift + F7 key.
 * @TERM_SEQ_F8_KEY: F8 key.
 * @TERM_SEQ_F8_CTRL_KEY: Ctrl + F8 key.
 * @TERM_SEQ_F8_SHIFT_KEY: Shift + F8 key.
 * @TERM_SEQ_F9_KEY: F9 key.
 * @TERM_SEQ_F9_CTRL_KEY: Ctrl + F9 key.
 * @TERM_SEQ_F9_SHIFT_KEY: Shift + F9 key.
 * @TERM_SEQ_F10_KEY: F10 key.
 * @TERM_SEQ_F10_CTRL_KEY: Ctrl + F10 key.
 * @TERM_SEQ_F10_SHIFT_KEY: Shift + F10 key.
 * @TERM_SEQ_F11_KEY: F11 key.
 * @TERM_SEQ_F11_CTRL_KEY: Ctrl + F11 key.
 * @TERM_SEQ_F11_SHIFT_KEY: Shift + F11 key.
 * @TERM_SEQ_F12_KEY: F12 key.
 * @TERM_SEQ_F12_CTRL_KEY: Ctrl + F12 key.
 * @TERM_SEQ_F12_SHIFT_KEY: Shift + F12 key.
 * @TERM_SEQ_RESET_COLOR_FG: Reset foreground color to the default.
 * @TERM_SEQ_RESET_COLOR_BG: Reset background color to the default.
 * @TERM_SEQ_RESET_COLOR_FGBG: Reset foreground and background colors to
 * the default.
 * @TERM_SEQ_RESET_SCROLLING_ROWS: Reset scrolling area extent to that of
 * the entire screen.
 * @TERM_SEQ_SAVE_CURSOR_POS: Save the cursor's position.
 * @TERM_SEQ_RESTORE_CURSOR_POS: Move cursor to the last saved position.
 * @TERM_SEQ_SET_SIXEL_ADVANCE_DOWN: After showing a sixel image, leave
 * cursor somewhere on the row below the image.
 * @TERM_SEQ_SET_SIXEL_ADVANCE_RIGHT: After showing a sixel image, leave
 * cursor to the right of the last row.
 * @TERM_SEQ_ENABLE_ALT_SCREEN: Switch to the alternate screen buffer.
 * @TERM_SEQ_DISABLE_ALT_SCREEN: Switch back to the regular screen buffer.
 * @TERM_SEQ_BEGIN_SCREEN_PASSTHROUGH: Begins OSC passthrough for the GNU
 * Screen multiplexer.
 * @TERM_SEQ_END_SCREEN_PASSTHROUGH: Ends OSC passthrough for the GNU
 * Screen multiplexer.
 * @TERM_SEQ_BEGIN_TMUX_PASSTHROUGH: Begins OSC passthrough for the tmux
 * multiplexer.
 * @TERM_SEQ_END_TMUX_PASSTHROUGH: Ends OSC passthrough for the tmux
 * multiplexer.
 * @TERM_SEQ_BEGIN_KITTY_IMMEDIATE_VIRT_IMAGE_V1: Begin upload of virtual
 * Kitty image for immediate display at cursor.
 * @TERM_SEQ_QUERY_PRIMARY_DEVICE_ATTRIBUTES: Queries the terminal for its
 * primary device attributes.
 * @TERM_SEQ_PRIMARY_DEVICE_ATTRIBUTES: The terminal's primary device
 * attributes.
 * @TERM_SEQ_BEGIN_HYPERLINK: Begins an OSC 8-style hyperlink. The URL
 * follows this.
 * @TERM_SEQ_BEGIN_HYPERLINK_ANCHOR: Separates an OSC 8-style hyperlink
 * URL from its anchor (label). The label follows this.
 * @TERM_SEQ_END_HYPERLINK: Ends an OSC 8-style hyperlink. Closes both the
 * preceding #TERM_SEQ_BEGIN_HYPERLINK and
 * #TERM_SEQ_BEGIN_HYPERLINK_ANCHOR.
 * @TERM_SEQ_MAX: Last control sequence plus one.
 *
 * An enumeration of the control sequences supported by #TermInfo.
 **/

#define ARG_INDEX_SENTINEL 255

typedef struct {
  uint8_t is_varargs : 1;
  uint8_t pre_len;
  uint8_t arg_index;
} SeqArgInfo;

struct TermInfo {
  int refs;
  char *name;
  char seq_str[TERM_SEQ_MAX][TERM_SEQ_LENGTH_MAX];
  SeqArgInfo seq_args[TERM_SEQ_MAX][TERM_SEQ_ARGS_MAX];
  char *unparsed_str[TERM_SEQ_MAX];
  uint8_t pixel_passthrough_needed[PIXEL_MODE_MAX];
  uint8_t inherit_seq[TERM_SEQ_MAX];
  TermQuirks quirks;
  SymbolTags safe_symbol_tags;
};

typedef enum { SEQ_TYPE_FIXARGS, SEQ_TYPE_VARARGS } SeqType;

typedef struct {
  unsigned int seq_type : 8;
  unsigned int n_args : 8;
  unsigned int type_size : 8;
} SeqMeta;

static const SeqMeta SEQ_META[TERM_SEQ_MAX] = {
#define TERM_SEQ_DEF(name, NAME, n_args, arg_proc, arg_type, args)             \
  [TERM_SEQ_##NAME] = {SEQ_TYPE_FIXARGS, n_args, sizeof(arg_type)},
#define TERM_SEQ_DEF_VARARGS(name, NAME, arg_type)                             \
  [TERM_SEQ_##                                                                 \
      NAME] = {SEQ_TYPE_VARARGS, TERM_SEQ_ARGS_MAX - 1, sizeof(arg_type)},
#include "term-seq-def.inc"
#undef TERM_SEQ_DEF         /* TERM_SEQ_DEF */
#undef TERM_SEQ_DEF_VARARGS /* TERM_SEQ_DEF_VARARGS */
};

/* Avoid memcpy() because it inlines to a sizeable amount of code (it
 * doesn't know our strings are always short). We also take the liberty
 * of unconditionally copying a byte even if n=0. This simplifies the
 * generated assembly quite a bit. */
static void copy_bytes(char *out, const char *input, int n) {
  int element_index = 0;

  do {
    *(out++) = *(input++);
    element_index++;
  } while (element_index < n);
}

static void copy_seq(const TermInfo *src, TermInfo *dest, int seq) {
  free(dest->unparsed_str[seq]);
  dest->unparsed_str[seq] = NULL;

  if (src->unparsed_str[seq]) {
    dest->unparsed_str[seq] = duplicate_string(src->unparsed_str[seq]);
  }
  memcpy(&dest->seq_str[seq][0], &src->seq_str[seq][0], TERM_SEQ_LENGTH_MAX);
  memcpy(&dest->seq_args[seq][0],
         &src->seq_args[seq][0],
         TERM_SEQ_ARGS_MAX * sizeof(SeqArgInfo));

  dest->inherit_seq[seq] = src->inherit_seq[seq];
}

static bool parse_seq_args(char *out,
                           SeqArgInfo *arg_info,
                           const char *input,
                           const SeqMeta *meta,
                           ErrorDetail **error) {
  int element_index = 0;
  int inner_index = 0;
  int third_index = 0;
  int pre_len = 0;
  int arg_len_max = meta->type_size == 1 ? 3 : 4;

  assert(meta->n_args < TERM_SEQ_ARGS_MAX);

  for (third_index = 0; third_index < TERM_SEQ_ARGS_MAX; third_index++) {
    arg_info[third_index].is_varargs = false;
    arg_info[third_index].pre_len = 0;
    arg_info[third_index].arg_index = ARG_INDEX_SENTINEL;
  }

  for (element_index = 0, inner_index = 0, third_index = 0;
       inner_index < TERM_SEQ_LENGTH_MAX && third_index < TERM_SEQ_ARGS_MAX &&
       input[element_index];
       element_index++) {
    char character = input[element_index];

    if (character != '%') {
      out[inner_index++] = character;
      pre_len++;
      continue;
    }

    character = input[++element_index];
    if (character == '%') {
      out[inner_index++] = '%';
      pre_len++;
      continue;
    }

    bool is_varargs = character == 'v';
    if (!is_varargs && (character < '1' || character > '7')) {
      return false;
    }

    /* FIXME: Variable arguments should start after the highest seen index. */
    uint8_t arg_index = is_varargs ? 0 : (uint8_t)(character - '1');
    if (!is_varargs && arg_index >= meta->n_args) {
      detail_set(error, "Control sequence had too many arguments.");
      return false;
    }

    arg_info[third_index].is_varargs = is_varargs;
    arg_info[third_index].arg_index = arg_index;
    arg_info[third_index].pre_len = (uint8_t)pre_len;
    pre_len = 0;
    third_index++;
  }

  if (third_index == TERM_SEQ_ARGS_MAX) {
    /* Too many argument expansions */
    detail_set(error, "Control sequence had too many arguments.");
    return false;
  }

  /* Reserve an extra byte for copy_byte() and format_dec_u8() excess. */
  if (inner_index + (third_index * arg_len_max) + 1 > TERM_SEQ_LENGTH_MAX) {
    /* Formatted string may be too long */
    detail_set(error, "Control sequence too long.");
    return false;
  }

  arg_info[third_index].pre_len = (uint8_t)pre_len;
  arg_info[third_index].arg_index = ARG_INDEX_SENTINEL;

  return true;
}

#define EMIT_SEQ_DEF(name, inttype, intformatter)                              \
  static char *emit_seq_##name(const TermInfo *term_info,                      \
                               char *out,                                      \
                               TermSeq seq,                                    \
                               inttype args[],                                 \
                               int n_args) {                                   \
    const char *seq_str;                                                       \
    const SeqArgInfo *seq_args;                                                \
    int ofs = 0;                                                               \
    int arg_idx;                                                               \
                                                                               \
    seq_str = &term_info->seq_str[seq][0];                                     \
    seq_args = &term_info->seq_args[seq][0];                                   \
                                                                               \
    if (seq_args[0].arg_index == ARG_INDEX_SENTINEL)                           \
      return out;                                                              \
                                                                               \
    for (arg_idx = 0; arg_idx < n_args; arg_idx++) {                           \
      copy_bytes(out, &seq_str[ofs], seq_args[arg_idx].pre_len);               \
      out += seq_args[arg_idx].pre_len;                                        \
      ofs += seq_args[arg_idx].pre_len;                                        \
      out = intformatter(out, args[seq_args[arg_idx].arg_index]);              \
    }                                                                          \
                                                                               \
    copy_bytes(out, &seq_str[ofs], seq_args[arg_idx].pre_len);                 \
    out += seq_args[arg_idx].pre_len;                                          \
                                                                               \
    return out;                                                                \
  }

#define EMIT_VARARGS_SEQ_DEF(name, inttype, intformatter)                      \
  static char *emit_seq_##name(const TermInfo *term_info,                      \
                               char *out,                                      \
                               TermSeq seq,                                    \
                               inttype args[],                                 \
                               int n_args) {                                   \
    const char *seq_str;                                                       \
    const SeqArgInfo *seq_args;                                                \
    bool found_varargs = false;                                                \
    int ofs = 0;                                                               \
    int arg_idx;                                                               \
    int vararg_offset;                                                         \
                                                                               \
    seq_str = &term_info->seq_str[seq][0];                                     \
    seq_args = &term_info->seq_args[seq][0];                                   \
                                                                               \
    if (seq_args[0].arg_index == ARG_INDEX_SENTINEL)                           \
      return out;                                                              \
                                                                               \
    for (arg_idx = 0, vararg_offset = 0; arg_idx + vararg_offset < n_args;) {  \
      if (found_varargs) {                                                     \
        *(out++) = ';';                                                        \
      } else {                                                                 \
        if (seq_args[arg_idx].is_varargs)                                      \
          found_varargs = true;                                                \
        copy_bytes(out, &seq_str[ofs], seq_args[arg_idx].pre_len);             \
        out += seq_args[arg_idx].pre_len;                                      \
        ofs += seq_args[arg_idx].pre_len;                                      \
      }                                                                        \
                                                                               \
      out = intformatter(out,                                                  \
                         args[seq_args[arg_idx].arg_index + vararg_offset]);   \
                                                                               \
      if (found_varargs)                                                       \
        vararg_offset++;                                                       \
      else                                                                     \
        arg_idx++;                                                             \
    }                                                                          \
                                                                               \
    if (found_varargs)                                                         \
      arg_idx++;                                                               \
                                                                               \
    copy_bytes(out, &seq_str[ofs], seq_args[arg_idx].pre_len);                 \
    out += seq_args[arg_idx].pre_len;                                          \
                                                                               \
    return out;                                                                \
  }

EMIT_SEQ_DEF(unsigned, unsigned int, format_dec_uint_0_to_9999)
EMIT_SEQ_DEF(uint8_t, uint8_t, format_dec_u8)
EMIT_SEQ_DEF(uint16_t_hex, uint16_t, format_dec_u16_hex)
EMIT_VARARGS_SEQ_DEF(unsigned_varargs, unsigned int, format_dec_uint_0_to_9999)

static char *
emit_seq_0_args_uint(const TermInfo *term_info, char *out, TermSeq seq) {
  copy_bytes(
      out, &term_info->seq_str[seq][0], term_info->seq_args[seq][0].pre_len);
  return out + term_info->seq_args[seq][0].pre_len;
}

static char *emit_seq_1_args_uint(const TermInfo *term_info,
                                  char *out,
                                  TermSeq seq,
                                  unsigned int arg0) {
  return emit_seq_unsigned(term_info, out, seq, &arg0, 1);
}

static char *emit_seq_1_args_uint8(const TermInfo *term_info,
                                   char *out,
                                   TermSeq seq,
                                   uint8_t arg0) {
  return emit_seq_uint8_t(term_info, out, seq, &arg0, 1);
}

static char *emit_seq_varargs_uint(const TermInfo *term_info,
                                   char *out,
                                   TermSeq seq,
                                   unsigned int *args,
                                   int n_args) {
  return emit_seq_unsigned_varargs(term_info, out, seq, args, n_args);
}

/* Stream parsing */

/* Public */

/**
 * term_info_new:
 *
 * Creates a new, blank #TermInfo.
 *
 * Returns: The new #TermInfo
 *
 * Since: 1.6
 **/
TermInfo *term_info_new(void) {
  TermInfo *term_info = NULL;
  int element_index = 0;

  term_info = allocate_array((size_t)(1), sizeof(TermInfo), true);
  term_info->refs = 1;

  for (element_index = 0; element_index < TERM_SEQ_MAX; element_index++) {
    term_info->seq_args[element_index][0].arg_index = ARG_INDEX_SENTINEL;
  }

  return term_info;
}

/**
 * term_info_copy:
 * @term_info: A #TermInfo to copy.
 *
 * Creates a new #TermInfo that's a copy of @term_info.
 *
 * Returns: The new #TermInfo
 *
 * Since: 1.6
 **/
TermInfo *term_info_copy(const TermInfo *term_info) {
  TermInfo *new_term_info = NULL;
  int element_index = 0;

  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, NULL);

  new_term_info = allocate_array((size_t)(1), sizeof(TermInfo), false);
  renderer_ref_copy(new_term_info, term_info, sizeof(*new_term_info));
  new_term_info->refs = 1;

  for (element_index = 0; element_index < TERM_SEQ_MAX; element_index++) {
    if (new_term_info->unparsed_str[element_index]) {
      new_term_info->unparsed_str[element_index] =
          duplicate_string(new_term_info->unparsed_str[element_index]);
    }
  }

  new_term_info->name = duplicate_string(new_term_info->name);

  return new_term_info;
}

/**
 * term_info_ref:
 * @term_info: #TermInfo to add a reference to.
 *
 * Adds a reference to @term_info.
 *
 * Since: 1.6
 **/
void term_info_ref(TermInfo *term_info) {
  RENDERER_RETURN_IF_INVALID(term_info != NULL);

  renderer_ref_add(&term_info->refs);
}

/**
 * term_info_unref:
 * @term_info: #TermInfo to remove a reference from.
 *
 * Removes a reference from @term_info.
 *
 * Since: 1.6
 **/
void term_info_unref(TermInfo *term_info) {
  RENDERER_RETURN_IF_INVALID(term_info != NULL);

  if (renderer_ref_drop(&term_info->refs)) {
    int element_index = 0;

    for (element_index = 0; element_index < TERM_SEQ_MAX; element_index++) {
      free(term_info->unparsed_str[element_index]);
    }

    free(term_info->name);
    free(term_info);
  }
}

/**
 * term_info_get_name:
 * @term_info: A #TermInfo
 *
 * Gets the name associated with the @term_info. This may be NULL.
 * The returned string belongs to @term_info, and is only valid until the
 * next operation on this data structure. Make a copy using
 * duplicate_string() if you need to keep it around.
 *
 * Returns: The name for this #TermInfo, or %NULL
 *
 * Since: 1.16
 **/
const char *term_info_get_name(TermInfo *term_info) {
  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, NULL);

  return term_info->name;
}

/**
 * term_info_set_name:
 * @term_info: A #TermInfo
 * @name: The new name for this #TermInfo, or %NULL
 *
 * Assigns a new name to @term_info. The name should be a short lowercase
 * ASCII string that uniquely identifies the terminal or program described
 * by @term_info.
 *
 * Since: 1.16
 **/
void term_info_set_name(TermInfo *term_info, const char *name) {
  char *name_copy = NULL;

  RENDERER_RETURN_IF_INVALID(term_info != NULL);

  name_copy = name ? duplicate_string(name) : NULL;
  free(term_info->name);
  term_info->name = name_copy;
}

/**
 * term_info_is_canvas_mode_supported:
 * @term_info: A #TermInfo
 * @canvas_mode: A #CanvasMode
 *
 * Checks if @term_info has terminal sequences that support @canvas_mode.
 *
 * Returns: %true if @canvas_mode is supported, %false otherwise.
 *
 * Since: 1.16
 **/
bool term_info_is_canvas_mode_supported(TermInfo *term_info,
                                        CanvasMode canvas_mode) {
  bool result = false;

  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, false);

  switch (canvas_mode) {
    case CANVAS_MODE_TRUECOLOR:
      result = term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FGBG_DIRECT) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FG_DIRECT) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_BG_DIRECT);
      break;
    case CANVAS_MODE_INDEXED_256:
    case CANVAS_MODE_INDEXED_240:
      result = term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FGBG_256) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FG_256) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_BG_256);
      break;
    case CANVAS_MODE_INDEXED_16:
      result = term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FGBG_16) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FG_16) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_BG_16);
      break;
    case CANVAS_MODE_INDEXED_16_8:
      result = term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FGBG_8) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FG_8) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_BG_8) &&
               term_info_have_seq(term_info, TERM_SEQ_ENABLE_BOLD) &&
               term_info_have_seq(term_info, TERM_SEQ_RESET_ATTRIBUTES);
      break;
    case CANVAS_MODE_INDEXED_8:
      result = term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FGBG_8) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_FG_8) &&
               term_info_have_seq(term_info, TERM_SEQ_SET_COLOR_BG_8);
      break;
    case CANVAS_MODE_FGBG_BGFG:
      result = term_info_have_seq(term_info, TERM_SEQ_INVERT_COLORS) &&
               term_info_have_seq(term_info, TERM_SEQ_RESET_ATTRIBUTES);
      break;
    case CANVAS_MODE_FGBG:
      result = true;
      break;
    case CANVAS_MODE_MAX:
    default:
      abort();
  }

  return result ? true : false;
}

/**
 * term_info_is_pixel_mode_supported:
 * @term_info: A #TermInfo
 * @pixel_mode: A #PixelMode
 *
 * Checks if @term_info has terminal sequences that support @pixel_mode.
 *
 * Returns: %true if @pixel_mode is supported, %false otherwise.
 *
 * Since: 1.16
 **/
bool term_info_is_pixel_mode_supported(TermInfo *term_info,
                                       PixelMode pixel_mode) {
  bool result = false;

  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, false);

  switch (pixel_mode) {
    case PIXEL_MODE_KITTY:
      result =
          term_info_get_passthrough_type(term_info) == PASSTHROUGH_NONE
              ? term_info_have_seq(term_info,
                                   TERM_SEQ_BEGIN_KITTY_IMMEDIATE_IMAGE_V1)
              : term_info_have_seq(
                    term_info, TERM_SEQ_BEGIN_KITTY_IMMEDIATE_VIRT_IMAGE_V1);
      break;
    case PIXEL_MODE_SIXELS:
      result = term_info_have_seq(term_info, TERM_SEQ_BEGIN_SIXELS);
      break;
    case PIXEL_MODE_ITERM2:
      result = term_info_have_seq(term_info, TERM_SEQ_BEGIN_ITERM2_IMAGE);
      break;
    case PIXEL_MODE_SYMBOLS:
      result = true;
      break;
    case PIXEL_MODE_MAX:
    default:
      abort();
  }

  return result ? true : false;
}

/**
 * term_info_get_passthrough_type:
 * @term_info: A #TermInfo
 *
 * Gets the passthrough mode supported by @term_info.
 *
 * Returns: A #Passthrough
 *
 * Since: 1.16
 **/
Passthrough term_info_get_passthrough_type(TermInfo *term_info) {
  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, PASSTHROUGH_NONE);

  if (term_info_have_seq(term_info, TERM_SEQ_BEGIN_TMUX_PASSTHROUGH)) {
    return PASSTHROUGH_TMUX;
  }
  if (term_info_have_seq(term_info, TERM_SEQ_BEGIN_SCREEN_PASSTHROUGH)) {
    return PASSTHROUGH_SCREEN;
  }

  return PASSTHROUGH_NONE;
}

/**
 * term_info_get_is_pixel_passthrough_needed:
 * @term_info: A #TermInfo
 * @pixel_mode: A #PixelMode
 *
 * Gets if passthrough should be used to convey images in @pixel_mode.
 * If needed, the passthrough type can be gotten from
 * term_info_get_passthrough_type().
 *
 * Returns: %true if passthrough is needed, %false otherwise.
 *
 * Since: 1.16
 **/
bool term_info_get_is_pixel_passthrough_needed(TermInfo *term_info,
                                               PixelMode pixel_mode) {
  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, false);
  RENDERER_RETURN_VALUE_IF_INVALID(pixel_mode < PIXEL_MODE_MAX, false);

  return term_info->pixel_passthrough_needed[pixel_mode] ? true : false;
}

/**
 * term_info_set_is_pixel_passthrough_needed:
 * @term_info: A #TermInfo
 * @pixel_mode: A #PixelMode
 * @pixel_passthrough_needed: A boolean indicating whether passthrough is needed
 *
 * Specifies if passthrough should be used to convey images in @pixel_mode.
 *
 * Since: 1.16
 **/
void term_info_set_is_pixel_passthrough_needed(TermInfo *term_info,
                                               PixelMode pixel_mode,
                                               bool pixel_passthrough_needed) {
  RENDERER_RETURN_IF_INVALID(term_info != NULL);
  RENDERER_RETURN_IF_INVALID(pixel_mode < PIXEL_MODE_MAX);

  term_info->pixel_passthrough_needed[pixel_mode] =
      pixel_passthrough_needed ? 1 : 0;
}

/**
 * term_info_set_quirks:
 * @term_info: A #TermInfo
 * @quirks: A set of #TermQuirks flags
 *
 * Assigns a set of quirks to @term_info.
 *
 * Since: 1.16
 **/
void term_info_set_quirks(TermInfo *term_info, TermQuirks quirks) {
  RENDERER_RETURN_IF_INVALID(term_info != NULL);

  term_info->quirks = quirks;
}

/**
 * term_info_set_safe_symbol_tags:
 * @term_info: A #TermInfo
 * @tags: A set of #SymbolTags
 *
 * Sets the #SymbolTags that are likely safe to use with @term_info. The
 * @tags are a bitwise OR of flags from the enum.
 *
 * Since: 1.16
 **/
void term_info_set_safe_symbol_tags(TermInfo *term_info, SymbolTags tags) {
  RENDERER_RETURN_IF_INVALID(term_info != NULL);

  term_info->safe_symbol_tags = tags;
}

/**
 * term_info_have_seq:
 * @term_info: A #TermInfo.
 * @seq: A #TermSeq to query for.
 *
 * Checks if @term_info can emit @seq.
 *
 * Returns: %true if @seq can be emitted, %false otherwise
 *
 * Since: 1.6
 **/
bool term_info_have_seq(const TermInfo *term_info, TermSeq seq) {
  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, false);
  RENDERER_RETURN_VALUE_IF_INVALID(seq >= 0 && seq < TERM_SEQ_MAX, false);

  return term_info->unparsed_str[seq] ? true : false;
}

/**
 * term_info_get_seq:
 * @term_info: A #TermInfo.
 * @seq: A #TermSeq to query for.
 *
 * Gets the string equivalent of @seq stored in @term_info.
 *
 * Returns: An unformatted string sequence, or %NULL if not set.
 *
 * Since: 1.6
 **/
const char *term_info_get_seq(TermInfo *term_info, TermSeq seq) {
  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, NULL);
  RENDERER_RETURN_VALUE_IF_INVALID(seq >= 0 && seq < TERM_SEQ_MAX, NULL);

  return term_info->unparsed_str[seq];
}

/**
 * term_info_set_seq:
 * @term_info: A #TermInfo.
 * @seq: A #TermSeq to query for.
 * @str: A control sequence string, or %NULL to clear.
 * @error: A return location for error details, or %NULL.
 *
 * Sets the control sequence string equivalent of @seq stored in @term_info to
 * @str.
 *
 * The string may contain argument indexes to be substituted with integers on
 * formatting. The indexes are preceded by a percentage character and start at
 * 1, i.e. \%1, \%2, \%3, etc.
 *
 * The string's length after formatting must not exceed
 * %TERM_SEQ_LENGTH_MAX bytes. Each argument can add up to four digits, or
 * three for those specified as 8-bit integers. If the string could potentially
 * exceed this length when formatted, term_info_set_seq() will return
 * %false.
 *
 * If parsing fails or @str is too long, any previously existing sequence
 * will be left untouched.
 *
 * Passing %NULL for @str clears the corresponding control sequence.
 *
 * Returns: %true if parsing succeeded, %false otherwise
 *
 * Since: 1.6
 **/
bool term_info_set_seq(TermInfo *term_info,
                       TermSeq seq,
                       const char *str,
                       ErrorDetail **error) {
  char seq_str[TERM_SEQ_LENGTH_MAX];
  SeqArgInfo seq_args[TERM_SEQ_ARGS_MAX];
  bool result = false;

  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, false);
  RENDERER_RETURN_VALUE_IF_INVALID(seq >= 0 && seq < TERM_SEQ_MAX, false);

  if (!str) {
    term_info->seq_str[seq][0] = '\0';
    term_info->seq_args[seq][0].pre_len = 0;
    term_info->seq_args[seq][0].arg_index = ARG_INDEX_SENTINEL;

    free(term_info->unparsed_str[seq]);
    term_info->unparsed_str[seq] = NULL;
    result = true;
  } else {
    result =
        parse_seq_args(&seq_str[0], &seq_args[0], str, &SEQ_META[seq], error);

    if (result == true) {
      memcpy(&term_info->seq_str[seq][0], &seq_str[0], TERM_SEQ_LENGTH_MAX);
      memcpy(&term_info->seq_args[seq][0],
             &seq_args[0],
             TERM_SEQ_ARGS_MAX * sizeof(SeqArgInfo));

      free(term_info->unparsed_str[seq]);
      term_info->unparsed_str[seq] = duplicate_string(str);
    }
  }

  return result;
}

typedef struct {
  unsigned int uint_values[TERM_SEQ_ARGS_MAX];
  uint16_t u16_values[TERM_SEQ_ARGS_MAX];
  uint8_t u8_values[TERM_SEQ_ARGS_MAX];
  int count;
} SeqArguments;

static bool
read_seq_arguments(const SeqMeta *meta, va_list *args, SeqArguments *values) {
  for (;;) {
    int arg = va_arg(*args, int);
    if (arg < 0) {
      return meta->seq_type != SEQ_TYPE_FIXARGS ||
             values->count == meta->n_args;
    }

    int index = values->count;
    if (index == TERM_SEQ_ARGS_MAX || index == meta->n_args) {
      return false;
    }

    switch (meta->type_size) {
      case 1:
        if (arg > UINT8_MAX) {
          return false;
        }
        values->u8_values[index] = (uint8_t)arg;
        break;
      case 2:
        if (arg > UINT16_MAX) {
          return false;
        }
        values->u16_values[index] = (uint16_t)arg;
        break;
      default:
        values->uint_values[index] = (unsigned int)arg;
        break;
    }

    values->count++;
  }
}

/**
 * term_info_emit_seq_valist:
 * @term_info: A #TermInfo
 * @seq: A #TermSeq to emit
 * @args: A #va_list of int arguments for the sequence
 *
 * Behaves like term_info_emit_seq(), but takes the arguments as a
 * #va_list.
 *
 * Returns: A newly allocated, zero-terminated formatted string, or %NULL on
 * error
 *
 * Since: 1.16
 **/
char *
term_info_emit_seq_valist(TermInfo *term_info, TermSeq seq, va_list *args) {
  SeqArguments values = {0};
  char buf[TERM_SEQ_LENGTH_MAX];
  char *cursor = NULL;

  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, NULL);
  RENDERER_RETURN_VALUE_IF_INVALID(seq >= 0 && seq < TERM_SEQ_MAX, NULL);

  const SeqMeta *meta = &SEQ_META[seq];
  if (!read_seq_arguments(meta, args, &values)) {
    return NULL;
  }

  /* 16-bit args are always hex for now. It has no other uses. */

  if (meta->seq_type == SEQ_TYPE_VARARGS) {
    cursor = emit_seq_varargs_uint(
        term_info, buf, seq, values.uint_values, values.count);
  } else if (meta->n_args == 0) {
    cursor = emit_seq_0_args_uint(term_info, buf, seq);
  } else if (meta->type_size == 1) {
    cursor =
        emit_seq_uint8_t(term_info, buf, seq, values.u8_values, values.count);
  } else if (meta->type_size == 2) {
    cursor = emit_seq_uint16_t_hex(
        term_info, buf, seq, values.u16_values, values.count);
  } else {
    cursor = emit_seq_unsigned(
        term_info, buf, seq, values.uint_values, values.count);
  }

  return cursor == buf ? NULL
                       : duplicate_substring(buf, (size_t)(cursor - buf));
}

/**
 * term_info_get_inherit_seq:
 * @term_info: A #TermInfo
 * @seq: A #TermSeq
 *
 * Gets whether @seq can be inherited from the outer #TermInfo
 * when chaining with term_info_chain().
 *
 * Returns: Whether @seq gets inherited when chaining
 *
 * Since: 1.16
 **/
bool term_info_get_inherit_seq(TermInfo *term_info, TermSeq seq) {
  RENDERER_RETURN_VALUE_IF_INVALID(term_info != NULL, false);
  RENDERER_RETURN_VALUE_IF_INVALID(seq < TERM_SEQ_MAX, false);

  return term_info->inherit_seq[seq];
}

/**
 * term_info_set_inherit_seq:
 * @term_info: A #TermInfo
 * @seq: A #TermSeq
 * @inherit: A boolean indicating whether @seq should be inherited
 *
 * Sets whether @seq can be inherited from the outer #TermInfo
 * when chaining with term_info_chain().
 *
 * Since: 1.16
 **/
void term_info_set_inherit_seq(TermInfo *term_info, TermSeq seq, bool inherit) {
  RENDERER_RETURN_IF_INVALID(term_info != NULL);
  RENDERER_RETURN_IF_INVALID(seq < TERM_SEQ_MAX);

  term_info->inherit_seq[seq] = inherit;
}

/**
 * term_info_chain:
 * @outer: The #TermInfo for the outer terminal
 * @inner: The #TermInfo for the inner terminal
 *
 * Terminal emulators and applications are often nested, with the inner
 * application's capabilities limiting, extending or modifying the outer's.
 *
 * Examples are terminal multiplexers like Screen and tmux, or terminal
 * emulators running inside editors like Emacs and vi.
 *
 * This merges the @outer and @inner sequences into a single #TermInfo
 * according to the following rules.
 *
 * For sequences marked as inherited in @inner:
 *
 * - If either @inner or @outer sequence is %NULL, pick the @outer sequence.
 * - Otherwise, pick @inner sequence.
 *
 * For sequences not marked as inherited, always use the @inner sequence.
 *
 * This allows for using the inner term's sequences while clearing them if the
 * outer term does not support the sequence at all. This is useful for muxers
 * (e.g. fbterm supports 256 colors, but with private seqs; we want to use the
 * inner mux' corresponding seqs).
 *
 * The merged #TermInfo is a new instance, with the initial reference
 * owned by the caller.
 *
 * This function can be used repeatedly to create chains that're arbitrarily
 * long, but is unlikely to be useful beyond three levels (terminal emulator,
 * multiplexer, application).
 *
 * Returns: The merged #TermInfo
 *
 * Since: 1.16
 **/
TermInfo *term_info_chain(TermInfo *outer, TermInfo *inner) {
  TermInfo *chained = NULL;
  const char *outer_name = NULL;
  const char *inner_name = NULL;
  char *new_name = NULL;
  int element_index = 0;

  chained = term_info_copy(outer);

  for (element_index = 0; element_index < TERM_SEQ_MAX; element_index++) {
    if (term_info_get_inherit_seq(inner, (TermSeq)element_index)) {
      if (chained->unparsed_str[element_index] &&
          inner->unparsed_str[element_index]) {
        copy_seq(inner, chained, element_index);
      }
    } else {
      copy_seq(inner, chained, element_index);
    }
  }

  for (element_index = 0; element_index < PIXEL_MODE_MAX; element_index++) {
    chained->pixel_passthrough_needed[element_index] =
        inner->pixel_passthrough_needed[element_index] |
        outer->pixel_passthrough_needed[element_index];
  }

  chained->safe_symbol_tags |=
      inner->safe_symbol_tags & outer->safe_symbol_tags;
  chained->quirks = inner->quirks | outer->quirks;

  outer_name = term_info_get_name(outer);
  inner_name = term_info_get_name(inner);

  new_name =
      renderer_join(":",
                    (const char *const[]){inner_name ? inner_name : "unknown",
                                          outer_name ? outer_name : "unknown",
                                          NULL});
  term_info_set_name(chained, new_name);
  free(new_name);

  return chained;
}

#define DEFINE_EMIT_SEQ_0_none_char(func_name, seq_name)                       \
  char *term_info_emit_##func_name(const TermInfo *term_info, char *dest) {    \
    return emit_seq_0_args_uint(term_info, dest, TERM_SEQ_##seq_name);         \
  }

#define DEFINE_EMIT_SEQ_1_none_unsigned(func_name, seq_name)                   \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, unsigned int arg) {               \
    return emit_seq_1_args_uint(term_info, dest, TERM_SEQ_##seq_name, arg);    \
  }

#define DEFINE_EMIT_SEQ_1_none_uint8_t(func_name, seq_name)                    \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg) {                    \
    return emit_seq_1_args_uint8(term_info, dest, TERM_SEQ_##seq_name, arg);   \
  }

#define DEFINE_EMIT_SEQ_1_8fg_uint8_t(func_name, seq_name)                     \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg) {                    \
    return emit_seq_1_args_uint8(                                              \
        term_info, dest, TERM_SEQ_##seq_name, arg + 30);                       \
  }

#define DEFINE_EMIT_SEQ_1_8bg_uint8_t(func_name, seq_name)                     \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg) {                    \
    return emit_seq_1_args_uint8(                                              \
        term_info, dest, TERM_SEQ_##seq_name, arg + 40);                       \
  }

#define DEFINE_EMIT_SEQ_1_aix16fg_uint8_t(func_name, seq_name)                 \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg) {                    \
    return emit_seq_1_args_uint8(term_info,                                    \
                                 dest,                                         \
                                 TERM_SEQ_##seq_name,                          \
                                 (uint8_t)(arg + (arg < 8 ? 30 : (90 - 8))));  \
  }

#define DEFINE_EMIT_SEQ_1_aix16bg_uint8_t(func_name, seq_name)                 \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg) {                    \
    return emit_seq_1_args_uint8(term_info,                                    \
                                 dest,                                         \
                                 TERM_SEQ_##seq_name,                          \
                                 (uint8_t)(arg + (arg < 8 ? 40 : (100 - 8)))); \
  }

#define DEFINE_EMIT_SEQ_2_none_unsigned(func_name, seq_name)                   \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   unsigned int arg0,                          \
                                   unsigned int arg1) {                        \
    return emit_seq_unsigned(term_info,                                        \
                             dest,                                             \
                             TERM_SEQ_##seq_name,                              \
                             (unsigned int[]){arg0, arg1},                     \
                             2);                                               \
  }

#define DEFINE_EMIT_SEQ_2_pos_unsigned(func_name, seq_name)                    \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   unsigned int arg0,                          \
                                   unsigned int arg1) {                        \
    return emit_seq_unsigned(term_info,                                        \
                             dest,                                             \
                             TERM_SEQ_##seq_name,                              \
                             (unsigned int[]){arg0 + 1, arg1 + 1},             \
                             2);                                               \
  }

#define DEFINE_EMIT_SEQ_2_none_uint8_t(func_name, seq_name)                    \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg0, uint8_t arg1) {     \
    return emit_seq_uint8_t(                                                   \
        term_info, dest, TERM_SEQ_##seq_name, (uint8_t[]){arg0, arg1}, 2);     \
  }

#define DEFINE_EMIT_SEQ_2_8fgbg_uint8_t(func_name, seq_name)                   \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg0, uint8_t arg1) {     \
    return emit_seq_uint8_t(                                                   \
        term_info,                                                             \
        dest,                                                                  \
        TERM_SEQ_##seq_name,                                                   \
        (uint8_t[]){(uint8_t)(arg0 + 30), (uint8_t)(arg1 + 40)},               \
        2);                                                                    \
  }

#define DEFINE_EMIT_SEQ_2_aix16fgbg_uint8_t(func_name, seq_name)               \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, uint8_t arg0, uint8_t arg1) {     \
    return emit_seq_uint8_t(                                                   \
        term_info,                                                             \
        dest,                                                                  \
        TERM_SEQ_##seq_name,                                                   \
        (uint8_t[]){(uint8_t)(arg0 + (arg0 < 8 ? 30 : (90 - 8))),              \
                    (uint8_t)(arg1 + (arg1 < 8 ? 40 : (100 - 8)))},            \
        2);                                                                    \
  }

#define DEFINE_EMIT_SEQ_3_none_unsigned(func_name, seq_name)                   \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   unsigned int arg0,                          \
                                   unsigned int arg1,                          \
                                   unsigned int arg2) {                        \
    return emit_seq_unsigned(term_info,                                        \
                             dest,                                             \
                             TERM_SEQ_##seq_name,                              \
                             (unsigned int[]){arg0, arg1, arg2},               \
                             3);                                               \
  }

#define DEFINE_EMIT_SEQ_5_none_unsigned(func_name, seq_name)                   \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   unsigned int arg0,                          \
                                   unsigned int arg1,                          \
                                   unsigned int arg2,                          \
                                   unsigned int arg3,                          \
                                   unsigned int arg4) {                        \
    return emit_seq_unsigned(term_info,                                        \
                             dest,                                             \
                             TERM_SEQ_##seq_name,                              \
                             (unsigned int[]){arg0, arg1, arg2, arg3, arg4},   \
                             5);                                               \
  }

#define DEFINE_EMIT_SEQ_6_none_unsigned(func_name, seq_name)                   \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   unsigned int arg0,                          \
                                   unsigned int arg1,                          \
                                   unsigned int arg2,                          \
                                   unsigned int arg3,                          \
                                   unsigned int arg4,                          \
                                   unsigned int arg5) {                        \
    return emit_seq_unsigned(                                                  \
        term_info,                                                             \
        dest,                                                                  \
        TERM_SEQ_##seq_name,                                                   \
        (unsigned int[]){arg0, arg1, arg2, arg3, arg4, arg5},                  \
        6);                                                                    \
  }

#define DEFINE_EMIT_SEQ_3_none_uint8_t(func_name, seq_name)                    \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   uint8_t arg0,                               \
                                   uint8_t arg1,                               \
                                   uint8_t arg2) {                             \
    return emit_seq_uint8_t(term_info,                                         \
                            dest,                                              \
                            TERM_SEQ_##seq_name,                               \
                            (uint8_t[]){arg0, arg1, arg2},                     \
                            3);                                                \
  }

#define DEFINE_EMIT_SEQ_6_none_uint8_t(func_name, seq_name)                    \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   uint8_t arg0,                               \
                                   uint8_t arg1,                               \
                                   uint8_t arg2,                               \
                                   uint8_t arg3,                               \
                                   uint8_t arg4,                               \
                                   uint8_t arg5) {                             \
    return emit_seq_uint8_t(term_info,                                         \
                            dest,                                              \
                            TERM_SEQ_##seq_name,                               \
                            (uint8_t[]){arg0, arg1, arg2, arg3, arg4, arg5},   \
                            6);                                                \
  }

#define DEFINE_EMIT_SEQ_3_u16hex_uint16_t(func_name, seq_name)                 \
  char *term_info_emit_##func_name(const TermInfo *term_info,                  \
                                   char *dest,                                 \
                                   uint16_t arg0,                              \
                                   uint16_t arg1,                              \
                                   uint16_t arg2) {                            \
    return emit_seq_uint16_t_hex(term_info,                                    \
                                 dest,                                         \
                                 TERM_SEQ_##seq_name,                          \
                                 (uint16_t[]){arg0, arg1, arg2},               \
                                 3);                                           \
  }

#define DEFINE_EMIT_SEQ_VARARGS_unsigned(func_name, seq_name)                  \
  char *term_info_emit_##func_name(                                            \
      const TermInfo *term_info, char *dest, unsigned int *args, int n_args) { \
    return emit_seq_varargs_uint(                                              \
        term_info, dest, TERM_SEQ_##seq_name, args, n_args);                   \
  }

#define TERM_SEQ_DEF(name, NAME, n_args, arg_proc, arg_type, args)             \
  DEFINE_EMIT_SEQ_##n_args##_##arg_proc##_##arg_type(name, NAME)
#define TERM_SEQ_DEF_VARARGS(name, NAME, arg_type)                             \
  DEFINE_EMIT_SEQ_VARARGS_##arg_type(name, NAME)
#include "term-seq-def.inc"
#undef TERM_SEQ_DEF         /* TERM_SEQ_DEF */
#undef TERM_SEQ_DEF_VARARGS /* TERM_SEQ_DEF_VARARGS */
