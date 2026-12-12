/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2018-2025 Hans Petter Jansson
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

#include "internal/passthrough-encoder.h"
#include <stddef.h>
#include <string.h> /* strlen */
#include "renderer-support.h"

enum { ESCAPE_BUF_SIZE = 1024 };

static const int PACKET_SIZE_MAX[PASSTHROUGH_MAX] = {
    /* Screen's OSC buffer size was increased to 2560 in
     * bfb05c34ba1f961a15ccea04c5. This was quite a while ago, but it appears it
     * still hasn't made its way into some of the important OS distributions. */
    [PASSTHROUGH_SCREEN] = 200,
    [PASSTHROUGH_TMUX] = 1000000};

static void append_begin(PassthroughEncoder *ptenc) {
  char seq[TERM_SEQ_LENGTH_MAX + 1];

  if (ptenc->mode == PASSTHROUGH_SCREEN) {
    *term_info_emit_begin_screen_passthrough(ptenc->term_info, seq) = '\0';
    string_append(ptenc->out, seq);
  } else if (ptenc->mode == PASSTHROUGH_TMUX) {
    *term_info_emit_begin_tmux_passthrough(ptenc->term_info, seq) = '\0';
    string_append(ptenc->out, seq);
  }
}

static void append_end(PassthroughEncoder *ptenc) {
  char seq[TERM_SEQ_LENGTH_MAX + 1];

  if (ptenc->mode == PASSTHROUGH_SCREEN) {
    *term_info_emit_end_screen_passthrough(ptenc->term_info, seq) = '\0';
    string_append(ptenc->out, seq);
  } else if (ptenc->mode == PASSTHROUGH_TMUX) {
    *term_info_emit_end_tmux_passthrough(ptenc->term_info, seq) = '\0';
    string_append(ptenc->out, seq);
  }
}

static void
append_packetized(PassthroughEncoder *ptenc, const char *input, int len) {
  while (len > 0) {
    ptrdiff_t remain = PACKET_SIZE_MAX[ptenc->mode] - ptenc->packet_size;
    int count = 0;

    if (remain == 0) {
      append_end(ptenc);
      ptenc->packet_size = 0;
      remain = PACKET_SIZE_MAX[ptenc->mode];
    }

    if (ptenc->packet_size == 0) {
      append_begin(ptenc);
    }

    count = (int)MIN(len, remain);

    string_append_len(ptenc->out, input, (size_t)(count));

    len -= count;
    ptenc->packet_size += count;
    input += count;
  }
}

static void
append_escaped(PassthroughEncoder *ptenc, const char *input, int len) {
  enum { ESCAPE_BYTE = 0x1b };
  char buf[ESCAPE_BUF_SIZE];
  int element_index = 0;
  int inner_index = 0;

  for (element_index = 0, inner_index = 0; element_index < len;
       element_index++) {
    buf[inner_index++] = input[element_index];
    if (input[element_index] == ESCAPE_BYTE) {
      buf[inner_index++] = ESCAPE_BYTE;
    }

    if (inner_index + 2 > ESCAPE_BUF_SIZE) {
      append_packetized(ptenc, buf, inner_index);
      inner_index = 0;
    }
  }

  append_packetized(ptenc, buf, inner_index);
}

void passthrough_encoder_begin(PassthroughEncoder *ptenc,
                               Passthrough passthrough,
                               TermInfo *term_info,
                               StringBuffer *out_str) {
  ptenc->mode = passthrough;
  ptenc->term_info = term_info;
  term_info_ref(term_info);
  ptenc->out = out_str;
  ptenc->packet_size = 0;
}

void passthrough_encoder_end(PassthroughEncoder *ptenc) {
  if (ptenc->packet_size > 0) {
    passthrough_encoder_flush(ptenc);
  }

  term_info_unref(ptenc->term_info);
}

void passthrough_encoder_append_len(PassthroughEncoder *ptenc,
                                    const char *input,
                                    int len) {
  if (ptenc->mode == PASSTHROUGH_NONE) {
    string_append_len(ptenc->out, input, (size_t)(len));
  } else if (ptenc->mode == PASSTHROUGH_SCREEN) {
    append_packetized(ptenc, input, len);
  } else {
    append_escaped(ptenc, input, len);
  }
}

void passthrough_encoder_append(PassthroughEncoder *ptenc, const char *input) {
  passthrough_encoder_append_len(ptenc, input, (int)(strlen(input)));
}

void passthrough_encoder_flush(PassthroughEncoder *ptenc) {
  if (ptenc->packet_size > 0) {
    append_end(ptenc);
    ptenc->packet_size = 0;
  }
}

void passthrough_encoder_reset(PassthroughEncoder *ptenc) {
  ptenc->packet_size = 0;
}
