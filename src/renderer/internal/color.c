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

#include "internal/color.h"
#include <limits.h>
#include <math.h> /* pow, cbrt, log, sqrt, atan2, cos, sin */
#include <stddef.h>

enum {
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
  PACKED_BYTE_3_SHIFT = 3 * CHAR_BIT,
};

uint32_t pack_color(const Color *color) {
  /* Assumes each channel 0 <= value <= 255 */
  return ((uint32_t)color->ch[0] << PACKED_BYTE_2_SHIFT) |
         ((uint32_t)color->ch[1] << CHAR_BIT) | ((uint32_t)color->ch[2]) |
         ((uint32_t)color->ch[3] << PACKED_BYTE_3_SHIFT); /* Alpha */
}

void unpack_color(uint32_t packed, Color *color_out) {
  color_out->ch[0] = (packed >> PACKED_BYTE_2_SHIFT) & UINT8_MAX;
  color_out->ch[1] = (packed >> CHAR_BIT) & UINT8_MAX;
  color_out->ch[2] = packed & UINT8_MAX;
  color_out->ch[3] = (uint8_t)(packed >> PACKED_BYTE_3_SHIFT); /* Alpha */
}

void color_accum_div_scalar(ColorAccum *accum, int scalar) {
  enum { RECIPROCAL_SCALE = 32768 };
  if (scalar <= 1) {
    return;
  }
  const int32_t inverse = RECIPROCAL_SCALE / scalar;
  for (size_t channel = 0U; channel < sizeof(accum->ch) / sizeof(accum->ch[0]);
       ++channel) {
    const int32_t product =
        ((int32_t)accum->ch[channel] * inverse) + (RECIPROCAL_SCALE / 2);
    int32_t rounded = product / RECIPROCAL_SCALE;
    if (product < 0 && product % RECIPROCAL_SCALE != 0) {
      --rounded;
    }
    accum->ch[channel] = (int16_t)rounded;
  }
}

typedef struct {
  double c[3];
} ColorRGBf;

typedef struct {
  double c[3];
} ColorXYZ;

typedef struct {
  double c[3];
} ColorLab;

static const double SRGB_LINEAR_THRESHOLD = 0.04045;
static const double SRGB_LINEAR_DIVISOR = 12.92;
static const double SRGB_TRANSFER_OFFSET = 0.055;
static const double SRGB_TRANSFER_SCALE = 1.044;
static const double SRGB_TRANSFER_EXPONENT = 2.4;
static const double LAB_LIGHTNESS_OFFSET = 16.0;
static const double LAB_LIGHTNESS_SCALE = 116.0;
static const double LAB_RED_GREEN_SCALE = 500.0;
static const double LAB_BLUE_YELLOW_SCALE = 200.0;
static const double DIN99_X_WEIGHT = 1.12;
static const double DIN99_Z_WEIGHT = 0.12;
static const double DIN99_LIGHTNESS_SCALE = 325.22;
static const double DIN99_LIGHTNESS_FACTOR = 0.0036;
static const double DIN99_ROTATION_COS = 0.6427876096865393;
static const double DIN99_ROTATION_SIN = 0.766044443118978;
static const double DIN99_BLUE_YELLOW_FACTOR = 1.14;
static const double DIN99_CHROMA_SCALE = 22.5;
static const double DIN99_CHROMA_FACTOR = 0.06;
static const double DIN99_HUE_ROTATION = 0.8726646;
static const double FULL_TURN_RADIANS = 6.283185;
static const double DIN99_CHANNEL_SCALE = 2.5;
static const double DIN99_AXIS_MIDPOINT = 128.0;
static const uint32_t AVERAGE_CHANNEL_MASK = UINT32_C(0x7f7f7f7f);

static double invert_rgb_channel_compand(double value) {
  return value <= SRGB_LINEAR_THRESHOLD
             ? (value / SRGB_LINEAR_DIVISOR)
             : pow((value + SRGB_TRANSFER_OFFSET) / SRGB_TRANSFER_SCALE,
                   SRGB_TRANSFER_EXPONENT);
}

static void convert_rgb_to_xyz(const Color *rgbi, ColorXYZ *xyz) {
  ColorRGBf rgbf;
  int element_index = 0;

  for (element_index = 0; element_index < 3; element_index++) {
    rgbf.c[element_index] = (double)rgbi->ch[element_index] / (double)UINT8_MAX;
    rgbf.c[element_index] = invert_rgb_channel_compand(rgbf.c[element_index]);
  }

  static const double transform[3][3] = {
      {0.4124564, 0.3575761, 0.1804375},
      {0.2126729, 0.7151522, 0.0721750},
      {0.0193339, 0.1191920, 0.9503041},
  };
  for (size_t row = 0U; row < sizeof(transform) / sizeof(transform[0]); ++row) {
    xyz->c[row] = (transform[row][0] * rgbf.c[0]) +
                  (transform[row][1] * rgbf.c[1]) +
                  (transform[row][2] * rgbf.c[2]);
  }
}

#define XYZ_EPSILON (216.0 / 24389.0)
#define XYZ_KAPPA (24389.0 / 27.0)

static double lab_f(double value) {
  return value > XYZ_EPSILON
             ? cbrt(value)
             : (XYZ_KAPPA * value + LAB_LIGHTNESS_OFFSET) / LAB_LIGHTNESS_SCALE;
}

static void convert_xyz_to_lab(const ColorXYZ *xyz, ColorLab *lab) {
  static const ColorXYZ white_point = {
      {0.95047, 1.0, 1.08883}}; /* D65 white point */
  ColorXYZ xyz2;
  int element_index = 0;

  for (element_index = 0; element_index < 3; element_index++) {
    xyz2.c[element_index] =
        lab_f(xyz->c[element_index] / white_point.c[element_index]);
  }

  lab->c[0] = (LAB_LIGHTNESS_SCALE * xyz2.c[1]) - LAB_LIGHTNESS_OFFSET;
  lab->c[1] = LAB_RED_GREEN_SCALE * (xyz2.c[0] - xyz2.c[1]);
  lab->c[2] = LAB_BLUE_YELLOW_SCALE * (xyz2.c[1] - xyz2.c[2]);
}

void color_rgb_to_din99d(const Color *rgb, Color *din99) {
  ColorXYZ xyz;
  ColorLab lab;

  convert_rgb_to_xyz(rgb, &xyz);

  /* Apply tristimulus-space correction term */

  xyz.c[0] = (DIN99_X_WEIGHT * xyz.c[0]) - (DIN99_Z_WEIGHT * xyz.c[2]);

  /* Convert to L*a*b* */

  convert_xyz_to_lab(&xyz, &lab);
  const double adj_l =
      DIN99_LIGHTNESS_SCALE * log(1.0 + (DIN99_LIGHTNESS_FACTOR * lab.c[0]));

  /* Intermediate parameters */

  const double chroma_distance =
      (DIN99_ROTATION_COS * lab.c[1]) + (DIN99_ROTATION_SIN * lab.c[2]);
  const double fraction =
      DIN99_BLUE_YELLOW_FACTOR *
      (DIN99_ROTATION_COS * lab.c[2] - DIN99_ROTATION_SIN * lab.c[1]);
  const double chroma_correction =
      sqrt((chroma_distance * chroma_distance) + (fraction * fraction));

  /* Hue/chroma */

  const double chroma =
      DIN99_CHROMA_SCALE * log(1.0 + (DIN99_CHROMA_FACTOR * chroma_correction));

  double hue = atan2(fraction, chroma_distance) + DIN99_HUE_ROTATION;
  while (hue < 0.0) {
    hue += FULL_TURN_RADIANS; /* 360 degrees */
  }
  while (hue > FULL_TURN_RADIANS) {
    hue -= FULL_TURN_RADIANS; /* 360 degrees */
  }

  /* The final values should be in the range [0..255] */

  din99->ch[0] = (uint8_t)(adj_l * DIN99_CHANNEL_SCALE);
  din99->ch[1] = (uint8_t)((chroma * cos(hue) * DIN99_CHANNEL_SCALE) +
                           DIN99_AXIS_MIDPOINT);
  din99->ch[2] = (uint8_t)((chroma * sin(hue) * DIN99_CHANNEL_SCALE) +
                           DIN99_AXIS_MIDPOINT);
  din99->ch[3] = rgb->ch[3];
}

Color color8_fetch_from_rgba8(const void *conversion_data) {
  const uint32_t *p32 = (const uint32_t *)conversion_data;
  ColorConv conversion;
  conversion.u.u32 = *p32;
  return conversion.u.col;
}

void color8_store_to_rgba8(Color col, void *conversion_data) {
  uint32_t *p32 = (uint32_t *)conversion_data;
  ColorConv conversion;
  conversion.u.col = col;
  *p32 = conversion.u.u32;
}

Color color_average_2(Color color_a, Color color_b) {
  Color avg = {0};

  avg = color8_from_u32(((color8_to_u32(color_a) >> 1) & AVERAGE_CHANNEL_MASK) +
                        ((color8_to_u32(color_b) >> 1) & AVERAGE_CHANNEL_MASK));

  return avg;
}
