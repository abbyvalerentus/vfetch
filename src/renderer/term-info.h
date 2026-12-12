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

#ifndef SRC_RENDERER_TERM_INFO_H
#define SRC_RENDERER_TERM_INFO_H

#include <stdarg.h>
#include <stdbool.h>
#include "common.h"
#include "support.h"
#include "symbol-map.h"

enum { TERM_SEQ_LENGTH_MAX = 96 };

/* Maximum number of arguments + 1 for sentinel */
enum { TERM_SEQ_ARGS_MAX = 24 };

#ifndef __GTK_DOC_IGNORE__
/* This declares the enum for TERM_SEQ_*. See term-seq-def.inc
 * for more information, or look up the canonical documentation at
 * https://hpjansson.org/chafa/ref/ for verbose definitions. */
typedef enum {
#  define TERM_SEQ_DEF(name, NAME, n_args, arg_proc, arg_type, args)           \
    TERM_SEQ_##NAME,
#  define TERM_SEQ_DEF_VARARGS(name, NAME, arg_type) TERM_SEQ_##NAME,
#  include "term-seq-def.inc"
#  undef TERM_SEQ_DEF         /* TERM_SEQ_DEF */
#  undef TERM_SEQ_DEF_VARARGS /* TERM_SEQ_DEF_VARARGS */

  TERM_SEQ_MAX
} TermSeq;
#endif /* __GTK_DOC_IGNORE__ */

/**
 * TermQuirks:
 * @TERM_QUIRK_SIXEL_OVERSHOOT: After printing a sixel image in
 * advance-down mode, terminal leaves the cursor below the final row instead of
 * on top of it.
 *
 * Flags denoting various terminal quirks.
 **/
typedef enum {
  TERM_QUIRK_NONE = 0,
  TERM_QUIRK_SIXEL_OVERSHOOT = (1 << 0)
} TermQuirks;

typedef struct TermInfo TermInfo;

/**
 * TermInfoError:
 * @TERM_INFO_ERROR_SEQ_TOO_LONG: A control sequence could exceed
 *  #TERM_SEQ_LENGTH_MAX bytes if formatted with maximum argument lengths.
 * @TERM_INFO_ERROR_BAD_ESCAPE: An illegal escape sequence was used.
 * @TERM_INFO_ERROR_BAD_ARGUMENTS: A control sequence specified
 *  more than the maximum number of arguments, or an argument index was out
 *  of range.
 *
 * Error codes returned by control sequence parsing.
 **/
typedef enum {
  TERM_INFO_ERROR_SEQ_TOO_LONG,
  TERM_INFO_ERROR_BAD_ESCAPE,
  TERM_INFO_ERROR_BAD_ARGUMENTS
} TermInfoError;

/**
 * ParseResult:
 * @PARSE_SUCCESS: Parsed successfully
 * @PARSE_FAILURE: Data mismatch
 * @PARSE_AGAIN: Partial success, but not enough input
 *
 * An enumeration of the possible return values from the parsing function.
 **/
typedef enum { PARSE_SUCCESS, PARSE_FAILURE, PARSE_AGAIN } ParseResult;

TermInfo *term_info_new(void);

TermInfo *term_info_copy(const TermInfo *term_info);

void term_info_ref(TermInfo *term_info);

void term_info_unref(TermInfo *term_info);

const char *term_info_get_name(TermInfo *term_info);

void term_info_set_name(TermInfo *term_info, const char *name);

bool term_info_is_canvas_mode_supported(TermInfo *term_info,
                                        CanvasMode canvas_mode);

bool term_info_is_pixel_mode_supported(TermInfo *term_info,
                                       PixelMode pixel_mode);

Passthrough term_info_get_passthrough_type(TermInfo *term_info);

bool term_info_get_is_pixel_passthrough_needed(TermInfo *term_info,
                                               PixelMode pixel_mode);

void term_info_set_is_pixel_passthrough_needed(TermInfo *term_info,
                                               PixelMode pixel_mode,
                                               bool pixel_passthrough_needed);

void term_info_set_quirks(TermInfo *term_info, TermQuirks quirks);

void term_info_set_safe_symbol_tags(TermInfo *term_info, SymbolTags tags);

const char *term_info_get_seq(TermInfo *term_info, TermSeq seq);

bool term_info_set_seq(TermInfo *term_info,
                       TermSeq seq,
                       const char *str,
                       ErrorDetail **error);

bool term_info_have_seq(const TermInfo *term_info, TermSeq seq);

char *
term_info_emit_seq_valist(TermInfo *term_info, TermSeq seq, va_list *args);

bool term_info_get_inherit_seq(TermInfo *term_info, TermSeq seq);

void term_info_set_inherit_seq(TermInfo *term_info, TermSeq seq, bool inherit);

TermInfo *term_info_chain(TermInfo *outer, TermInfo *inner);

/* This declares the prototypes for term_info_emit_*(). See
 * term-seq-def.inc for more information, or look up the canonical
 * documentation at https://hpjansson.org/chafa/ref/ for verbose
 * function prototypes. */
#define TERM_SEQ_DEF(name, NAME, n_args, arg_proc, arg_type, args)             \
  char *term_info_emit_##name args;
#define TERM_SEQ_DEF_VARARGS(name, NAME, arg_type)                             \
  char *term_info_emit_##name(                                                 \
      const TermInfo *term_info, char *dest, arg_type args[], int n_args);
#include "term-seq-def.inc"
#undef TERM_SEQ_DEF         /* TERM_SEQ_DEF */
#undef TERM_SEQ_DEF_VARARGS /* TERM_SEQ_DEF_VARARGS */

#endif /* SRC_RENDERER_TERM_INFO_H */
