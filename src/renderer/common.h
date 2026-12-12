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

#ifndef SRC_RENDERER_COMMON_H
#define SRC_RENDERER_COMMON_H

#include <stdint.h>

/**
 * PixelType:
 * @PIXEL_RGBA8_PREMULTIPLIED: Premultiplied RGBA, 8 bits per channel.
 * @PIXEL_BGRA8_PREMULTIPLIED: Premultiplied BGRA, 8 bits per channel.
 * @PIXEL_ARGB8_PREMULTIPLIED: Premultiplied ARGB, 8 bits per channel.
 * @PIXEL_ABGR8_PREMULTIPLIED: Premultiplied ABGR, 8 bits per channel.
 * @PIXEL_RGBA8_UNASSOCIATED: Unassociated RGBA, 8 bits per channel.
 * @PIXEL_BGRA8_UNASSOCIATED: Unassociated BGRA, 8 bits per channel.
 * @PIXEL_ARGB8_UNASSOCIATED: Unassociated ARGB, 8 bits per channel.
 * @PIXEL_ABGR8_UNASSOCIATED: Unassociated ABGR, 8 bits per channel.
 * @PIXEL_RGB8: Packed RGB (no alpha), 8 bits per channel.
 * @PIXEL_BGR8: Packed BGR (no alpha), 8 bits per channel.
 * @PIXEL_MAX: Last supported pixel type, plus one.
 *
 * Pixel formats supported by #Canvas and #SymbolMap.
 *
 * Since: 1.4
 **/

typedef enum {
  /* 32 bits per pixel */

  PIXEL_RGBA8_PREMULTIPLIED,
  PIXEL_BGRA8_PREMULTIPLIED,
  PIXEL_ARGB8_PREMULTIPLIED,
  PIXEL_ABGR8_PREMULTIPLIED,

  PIXEL_RGBA8_UNASSOCIATED,
  PIXEL_BGRA8_UNASSOCIATED,
  PIXEL_ARGB8_UNASSOCIATED,
  PIXEL_ABGR8_UNASSOCIATED,

  /* 24 bits per pixel */

  PIXEL_RGB8,
  PIXEL_BGR8,

  PIXEL_MAX
} PixelType;

/**
 * Align:
 * @ALIGN_START: Align flush with beginning of the area (top or left in
 * LTR locales).
 * @ALIGN_END: Align flush with end of the area (bottom or right in LTR
 * locales).
 * @ALIGN_CENTER: Align in the middle of the area.
 * @ALIGN_MAX: Last supported alignment, plus one.
 *
 * Alignment options when placing an element within an area.
 *
 * Since: 1.14
 **/

typedef enum {
  ALIGN_START,
  ALIGN_END,
  ALIGN_CENTER,

  ALIGN_MAX
} Align;

/**
 * Tuck:
 * @TUCK_STRETCH: Resize element to fit the area exactly, changing its
 * aspect ratio.
 * @TUCK_FIT: Resize element to fit the area, preserving its aspect ratio
 * by adding padding.
 * @TUCK_SHRINK_TO_FIT: Like @TUCK_FIT, but prohibit enlargement.
 * @TUCK_MAX: Last supported tucking policy, plus one.
 *
 * Resizing options when placing an element within an area. Usually used in
 * conjunction with #Align to control the padding.
 *
 * Since: 1.14
 **/

typedef enum {
  TUCK_STRETCH,
  TUCK_FIT,
  TUCK_SHRINK_TO_FIT,

  TUCK_MAX
} Tuck;

/* Color extractor */

/**
 * ColorExtractor:
 * @COLOR_EXTRACTOR_AVERAGE: Use the average colors of each symbol's
 * coverage area.
 * @COLOR_EXTRACTOR_MEDIAN: Use the median colors of each symbol's
 * coverage area.
 * @COLOR_EXTRACTOR_MAX: Last supported color extractor plus one.
 **/

typedef enum {
  COLOR_EXTRACTOR_AVERAGE,
  COLOR_EXTRACTOR_MEDIAN,

  COLOR_EXTRACTOR_MAX
} ColorExtractor;

/* Color spaces */

/**
 * ColorSpace:
 * @COLOR_SPACE_RGB: RGB color space. Fast but imprecise.
 * @COLOR_SPACE_DIN99D: DIN99d color space. Slower, but good perceptual
 * color precision.
 * @COLOR_SPACE_MAX: Last supported color space plus one.
 **/

typedef enum {
  COLOR_SPACE_RGB,
  COLOR_SPACE_DIN99D,

  COLOR_SPACE_MAX
} ColorSpace;

/* Dither modes */

/**
 * DitherMode:
 * @DITHER_MODE_NONE: No dithering.
 * @DITHER_MODE_ORDERED: Ordered dithering (Bayer or similar).
 * @DITHER_MODE_DIFFUSION: Error diffusion dithering (Floyd-Steinberg or
 * similar).
 * @DITHER_MODE_NOISE: Noise pattern dithering (blue noise or similar).
 * @DITHER_MODE_MAX: Last supported dither mode plus one.
 **/

typedef enum {
  DITHER_MODE_NONE,
  DITHER_MODE_ORDERED,
  DITHER_MODE_DIFFUSION,
  DITHER_MODE_NOISE,

  DITHER_MODE_MAX
} DitherMode;

/* Sequence optimization flags. When enabled, these may produce more compact
 * output at the cost of reduced compatibility and increased CPU use. Output
 * quality is unaffected. */

/**
 * Optimizations:
 * @OPTIMIZATION_REUSE_ATTRIBUTES: Suppress redundant SGR control
 * sequences.
 * @OPTIMIZATION_SKIP_CELLS: Reserved for future use.
 * @OPTIMIZATION_REPEAT_CELLS: Use REP sequence to compress repeated runs
 * of similar cells.
 * @OPTIMIZATION_NONE: All optimizations disabled.
 * @OPTIMIZATION_ALL: All optimizations enabled.
 **/

typedef uint32_t Optimizations;

enum {
  OPTIMIZATION_REUSE_ATTRIBUTES = (1 << 0),
  OPTIMIZATION_SKIP_CELLS = (1 << 1),
  OPTIMIZATION_REPEAT_CELLS = (1 << 2),

  OPTIMIZATION_NONE = 0,
  OPTIMIZATION_ALL = 0x7fffffff
};

/* Canvas modes */

/**
 * CanvasMode:
 * @CANVAS_MODE_TRUECOLOR: Truecolor.
 * @CANVAS_MODE_INDEXED_256: 256 colors.
 * @CANVAS_MODE_INDEXED_240: 256 colors, but avoid using the lower 16
 * whose values vary between terminal environments.
 * @CANVAS_MODE_INDEXED_16: 16 colors using the aixterm ANSI extension.
 * @CANVAS_MODE_INDEXED_16_8: 16 FG colors (8 of which enabled with
 * bold/bright) and 8 BG colors.
 * @CANVAS_MODE_INDEXED_8: 8 colors, compatible with original ANSI X3.64.
 * @CANVAS_MODE_FGBG_BGFG: Default foreground and background colors, plus
 * inversion.
 * @CANVAS_MODE_FGBG: Default foreground and background colors. No ANSI
 * codes will be used.
 * @CANVAS_MODE_MAX: Last supported canvas mode plus one.
 **/

typedef enum {
  CANVAS_MODE_TRUECOLOR,
  CANVAS_MODE_INDEXED_256,
  CANVAS_MODE_INDEXED_240,
  CANVAS_MODE_INDEXED_16,
  CANVAS_MODE_FGBG_BGFG,
  CANVAS_MODE_FGBG,
  CANVAS_MODE_INDEXED_8,
  CANVAS_MODE_INDEXED_16_8,

  CANVAS_MODE_MAX
} CanvasMode;

/* Pixel modes */

/**
 * PixelMode:
 * @PIXEL_MODE_SYMBOLS: Pixel data is approximated using character symbols
 * ("ANSI art").
 * @PIXEL_MODE_SIXELS: Pixel data is encoded as sixels.
 * @PIXEL_MODE_KITTY: Pixel data is encoded using the Kitty terminal
 * protocol.
 * @PIXEL_MODE_ITERM2: Pixel data is encoded using the iTerm2 terminal
 * protocol.
 * @PIXEL_MODE_MAX: Last supported pixel mode plus one.
 **/

typedef enum {
  PIXEL_MODE_SYMBOLS,
  PIXEL_MODE_SIXELS,
  PIXEL_MODE_KITTY,
  PIXEL_MODE_ITERM2,

  PIXEL_MODE_MAX
} PixelMode;

/* Passthrough modes */

/**
 * Passthrough:
 * @PASSTHROUGH_NONE: No passthrough guards will be used.
 * @PASSTHROUGH_SCREEN: Passthrough guards for GNU Screen will be used.
 * @PASSTHROUGH_TMUX: Passthrough guards for tmux will be used.
 * @PASSTHROUGH_MAX: Last supported passthrough mode plus one.
 **/

typedef enum {
  PASSTHROUGH_NONE,
  PASSTHROUGH_SCREEN,
  PASSTHROUGH_TMUX,

  PASSTHROUGH_MAX
} Passthrough;

#endif /* SRC_RENDERER_COMMON_H */
