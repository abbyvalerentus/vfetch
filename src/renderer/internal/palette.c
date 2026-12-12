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

#include "internal/palette.h"
#include <assert.h>
#include <float.h>
#include <limits.h>
#include <math.h> /* pow, cbrt, log, sqrt, atan2, cos, sin */
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h> /* abs */
#include <string.h> /* memcpy, memset */
#include "common.h"
#include "internal/color-table.h"
#include "internal/color.h"
#include "internal/vector.h"
#include "renderer-support.h"
#include "support.h"

enum {
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
};

#define DEBUG(x)

/* ------------------------ *
 * Quality level parameters *
 * ------------------------ */

typedef struct {
  float min_quality;
  int algorithm; /* Currently unused */

  /* Number of samples to extract from the input. Samples are evenly
   * distributed across the image. This value is advisory -- we may extract
   * slightly more or fewer. If the samples are close together (small step
   * size), or too many samples are below the alpha threshold, we revert
   * to 1:1 population sampling. */
  int n_samples;

  /* Number of high-order bits to grab from each color channel when
   * populating the initial bins. This determines the number of bins:
   *
   * n_bins = 2^(bits_per_ch * 3)
   *
   * In order to limit cache pollution, we use u16 to store bin indexes,
   * limiting us to 65536 bins. The upper limit for bits_per_ch is thus 5,
   * resulting in 32768 bins. We could use an extra bit for green (i.e.
   * RGB565), but it's probably not worth the effort, and it increases the
   * risk of oversaturating the L2 cache, at which point we become slower
   * than your average dog. We'd also have to respect the UINT16_MAX
   * sentinel (effectively limiting us to 65535 bins). */
  int bits_per_ch;
} QualityParams;

static const QualityParams QUALITY_PARAMS[] = {
    {.0f, 0, (1 << 14), 3},  /* -w 1 */
    {.1f, 0, (1 << 15), 3},  /* -w 2 */
    {.2f, 0, (1 << 16), 4},  /* -w 3 */
    {.3f, 0, (1 << 17), 4},  /* -w 4 */
    {.45f, 0, (1 << 18), 4}, /* -w 5 */
    {.6f, 0, (1 << 19), 5},  /* -w 6 */
    {.7f, 0, (1 << 20), 5},  /* -w 7 */
    {.8f, 0, (1 << 21), 5},  /* -w 8 */
    {.95f, 0, (1 << 26), 5}, /* -w 9 */

    {-.1f, -1, -1, -1}};

static const QualityParams *get_quality_params(float quality) {
  const QualityParams *params = &QUALITY_PARAMS[0];
  int element_index = 0;

  for (element_index = 0; QUALITY_PARAMS[element_index].algorithm >= 0 &&
                          quality >= QUALITY_PARAMS[element_index].min_quality;
       element_index++) {
    params = &QUALITY_PARAMS[element_index];
  }

  return params;
}

/* ---------------- *
 * Color candidates *
 * ---------------- */

/* Some situations (like fill symbols) call for both a best and a second-best
 * match. ColorCandidates is used to track and return these. */

static void init_candidates(ColorCandidates *candidates) {
  candidates->index[0] = candidates->index[1] = -1;
  candidates->error[0] = candidates->error[1] = INT_MAX;
}

typedef struct {
  int index;
  int error;
} PaletteMatch;

static void update_candidates(ColorCandidates *candidates, PaletteMatch match) {
  if (match.error < candidates->error[0]) {
    candidates->index[1] = candidates->index[0];
    candidates->index[0] = (int16_t)match.index;
    candidates->error[1] = candidates->error[0];
    candidates->error[0] = match.error;
  } else if (match.error < candidates->error[1]) {
    candidates->index[1] = (int16_t)match.index;
    candidates->error[1] = match.error;
  }
}

/* -------------------- *
 * Fixed system palette *
 * -------------------- */

static const uint32_t TERM_COLORS_256[PALETTE_INDEX_MAX] = {
    /* First 16 colors; these are usually set by the terminal and can vary quite
     * a bit. We try to strike a balance. */

    0x000000,
    0x800000,
    0x007000,
    0x707000,
    0x000070,
    0x700070,
    0x007070,
    0xc0c0c0,
    0x404040,
    0xff0000,
    0x00ff00,
    0xffff00,
    0x0000ff,
    0xff00ff,
    0x00ffff,
    0xffffff,

    /* 240 universal colors; a 216-entry color cube followed by 24 grays */

    0x000000,
    0x00005f,
    0x000087,
    0x0000af,
    0x0000d7,
    0x0000ff,
    0x005f00,
    0x005f5f,
    0x005f87,
    0x005faf,
    0x005fd7,
    0x005fff,
    0x008700,
    0x00875f,
    0x008787,
    0x0087af,

    0x0087d7,
    0x0087ff,
    0x00af00,
    0x00af5f,
    0x00af87,
    0x00afaf,
    0x00afd7,
    0x00afff,
    0x00d700,
    0x00d75f,
    0x00d787,
    0x00d7af,
    0x00d7d7,
    0x00d7ff,
    0x00ff00,
    0x00ff5f,

    0x00ff87,
    0x00ffaf,
    0x00ffd7,
    0x00ffff,
    0x5f0000,
    0x5f005f,
    0x5f0087,
    0x5f00af,
    0x5f00d7,
    0x5f00ff,
    0x5f5f00,
    0x5f5f5f,
    0x5f5f87,
    0x5f5faf,
    0x5f5fd7,
    0x5f5fff,

    0x5f8700,
    0x5f875f,
    0x5f8787,
    0x5f87af,
    0x5f87d7,
    0x5f87ff,
    0x5faf00,
    0x5faf5f,
    0x5faf87,
    0x5fafaf,
    0x5fafd7,
    0x5fafff,
    0x5fd700,
    0x5fd75f,
    0x5fd787,
    0x5fd7af,

    0x5fd7d7,
    0x5fd7ff,
    0x5fff00,
    0x5fff5f,
    0x5fff87,
    0x5fffaf,
    0x5fffd7,
    0x5fffff,
    0x870000,
    0x87005f,
    0x870087,
    0x8700af,
    0x8700d7,
    0x8700ff,
    0x875f00,
    0x875f5f,

    0x875f87,
    0x875faf,
    0x875fd7,
    0x875fff,
    0x878700,
    0x87875f,
    0x878787,
    0x8787af,
    0x8787d7,
    0x8787ff,
    0x87af00,
    0x87af5f,
    0x87af87,
    0x87afaf,
    0x87afd7,
    0x87afff,

    0x87d700,
    0x87d75f,
    0x87d787,
    0x87d7af,
    0x87d7d7,
    0x87d7ff,
    0x87ff00,
    0x87ff5f,
    0x87ff87,
    0x87ffaf,
    0x87ffd7,
    0x87ffff,
    0xaf0000,
    0xaf005f,
    0xaf0087,
    0xaf00af,

    0xaf00d7,
    0xaf00ff,
    0xaf5f00,
    0xaf5f5f,
    0xaf5f87,
    0xaf5faf,
    0xaf5fd7,
    0xaf5fff,
    0xaf8700,
    0xaf875f,
    0xaf8787,
    0xaf87af,
    0xaf87d7,
    0xaf87ff,
    0xafaf00,
    0xafaf5f,

    0xafaf87,
    0xafafaf,
    0xafafd7,
    0xafafff,
    0xafd700,
    0xafd75f,
    0xafd787,
    0xafd7af,
    0xafd7d7,
    0xafd7ff,
    0xafff00,
    0xafff5f,
    0xafff87,
    0xafffaf,
    0xafffd7,
    0xafffff,

    0xd70000,
    0xd7005f,
    0xd70087,
    0xd700af,
    0xd700d7,
    0xd700ff,
    0xd75f00,
    0xd75f5f,
    0xd75f87,
    0xd75faf,
    0xd75fd7,
    0xd75fff,
    0xd78700,
    0xd7875f,
    0xd78787,
    0xd787af,

    0xd787d7,
    0xd787ff,
    0xd7af00,
    0xd7af5f,
    0xd7af87,
    0xd7afaf,
    0xd7afd7,
    0xd7afff,
    0xd7d700,
    0xd7d75f,
    0xd7d787,
    0xd7d7af,
    0xd7d7d7,
    0xd7d7ff,
    0xd7ff00,
    0xd7ff5f,

    0xd7ff87,
    0xd7ffaf,
    0xd7ffd7,
    0xd7ffff,
    0xff0000,
    0xff005f,
    0xff0087,
    0xff00af,
    0xff00d7,
    0xff00ff,
    0xff5f00,
    0xff5f5f,
    0xff5f87,
    0xff5faf,
    0xff5fd7,
    0xff5fff,

    0xff8700,
    0xff875f,
    0xff8787,
    0xff87af,
    0xff87d7,
    0xff87ff,
    0xffaf00,
    0xffaf5f,
    0xffaf87,
    0xffafaf,
    0xffafd7,
    0xffafff,
    0xffd700,
    0xffd75f,
    0xffd787,
    0xffd7af,

    0xffd7d7,
    0xffd7ff,
    0xffff00,
    0xffff5f,
    0xffff87,
    0xffffaf,
    0xffffd7,
    0xffffff,
    0x080808,
    0x121212,
    0x1c1c1c,
    0x262626,
    0x303030,
    0x3a3a3a,
    0x444444,
    0x4e4e4e,

    0x585858,
    0x626262,
    0x6c6c6c,
    0x767676,
    0x808080,
    0x8a8a8a,
    0x949494,
    0x9e9e9e,
    0xa8a8a8,
    0xb2b2b2,
    0xbcbcbc,
    0xc6c6c6,
    0xd0d0d0,
    0xdadada,
    0xe4e4e4,
    0xeeeeee,

    /* Special colors */

    0x808080, /* Transparent */
    0xffffff, /* Terminal's default foreground */
    0x000000, /* Terminal's default background */
};

enum {
  XTERM_BASIC_COLORS = 8,
  XTERM_SYSTEM_COLORS = 16,
  XTERM_PALETTE_COLORS = UINT8_MAX + 1,
  XTERM_CUBE_LEVELS = 6,
  XTERM_FIRST_GRAY =
      XTERM_SYSTEM_COLORS +
      (XTERM_CUBE_LEVELS * XTERM_CUBE_LEVELS * XTERM_CUBE_LEVELS),
  PNN_MIN_SAMPLE_COUNT = 256,
  PNN_CUBIC_QUANTIZATION_LIMIT = 16,
  PNN_FINE_QUANTIZATION_LIMIT = 64,
  SIXEL_PERCENT_MAX = 100,
};
static const float PNN_MAX_WEIGHT = 0.9F;
static const float DEFAULT_PALETTE_QUALITY = 0.5F;
static const float COLOR_ERROR_DIVISOR = 16.0F;
static const float COLOR_ERROR_FEEDBACK = 0.9F;

typedef struct {
  PaletteColor colors[PALETTE_INDEX_MAX];
  unsigned char cube_channel_index[XTERM_PALETTE_COLORS];
} FixedPalette;

static FixedPalette *fixed_palette_storage(void) {
  static FixedPalette palette;
  return &palette;
}

static const Color *get_fixed_palette_color(unsigned int index,
                                            ColorSpace color_space) {
  return &fixed_palette_storage()->colors[index].col[color_space];
}

static void initialize_fixed_palette(void) {
  FixedPalette *palette = fixed_palette_storage();
  int element_index = 0;

  for (element_index = 0; element_index < PALETTE_INDEX_MAX; element_index++) {
    unpack_color(TERM_COLORS_256[element_index],
                 &palette->colors[element_index].col[0]);
    color_rgb_to_din99d(&palette->colors[element_index].col[0],
                        &palette->colors[element_index].col[1]);

    palette->colors[element_index].col[0].ch[3] = UINT8_MAX; /* Fully opaque */
    palette->colors[element_index].col[1].ch[3] = UINT8_MAX; /* Fully opaque */
  }

  /* Transparent color */
  palette->colors[PALETTE_INDEX_TRANSPARENT].col[0].ch[3] = 0x00;
  palette->colors[PALETTE_INDEX_TRANSPARENT].col[1].ch[3] = 0x00;

  static const unsigned char channel_levels[XTERM_CUBE_LEVELS] = {
      0,
      0x5f,
      0x87,
      0xaf,
      0xd7,
      UINT8_MAX,
  };
  element_index = 0;
  for (unsigned char level = 0; level + 1 < XTERM_CUBE_LEVELS; ++level) {
    const int midpoint =
        (channel_levels[level] + channel_levels[level + 1]) / 2;
    for (; element_index < midpoint; ++element_index) {
      palette->cube_channel_index[element_index] = level;
    }
  }
  for (; element_index < XTERM_PALETTE_COLORS; ++element_index) {
    palette->cube_channel_index[element_index] = XTERM_CUBE_LEVELS - 1;
  }
}

void init_palette(void) {
  static pthread_once_t once = PTHREAD_ONCE_INIT;
  (void)pthread_once(&once, initialize_fixed_palette);
}

static int update_candidates_with_color_index_diff(ColorCandidates *candidates,
                                                   ColorSpace color_space,
                                                   const Color *color,
                                                   int index) {
  const Color *palette_color = NULL;
  int error = 0;

  palette_color = get_fixed_palette_color((unsigned int)(index), color_space);
  error = COLOR_DIFF_FAST(color, palette_color);
  update_candidates(candidates, (PaletteMatch){.index = index, .error = error});

  return error;
}

static void pick_color_fixed_216_cube(const Color *color,
                                      ColorSpace color_space,
                                      ColorCandidates *candidates) {
  int element_index = 0;

  assert(color_space == COLOR_SPACE_RGB);

  const FixedPalette *palette = fixed_palette_storage();
  const int red = palette->cube_channel_index[color->ch[0]];
  const int green = palette->cube_channel_index[color->ch[1]];
  const int blue = palette->cube_channel_index[color->ch[2]];
  element_index = XTERM_SYSTEM_COLORS +
                  (((red * XTERM_CUBE_LEVELS) + green) * XTERM_CUBE_LEVELS) +
                  blue;

  update_candidates_with_color_index_diff(
      candidates, color_space, color, element_index);
}

static void pick_color_fixed_24_grays(const Color *color,
                                      ColorSpace color_space,
                                      ColorCandidates *candidates) {
  const Color *palette_color = NULL;
  int error = 0;
  int last_error = INT_MAX;
  int step = 0;
  int element_index = 0;

  assert(color_space == COLOR_SPACE_RGB);

  element_index =
      XTERM_FIRST_GRAY + ((XTERM_PALETTE_COLORS - XTERM_FIRST_GRAY) / 2);
  last_error = update_candidates_with_color_index_diff(
      candidates, color_space, color, element_index);

  palette_color =
      get_fixed_palette_color((unsigned int)(element_index + 1), color_space);
  error = COLOR_DIFF_FAST(color, palette_color);
  if (error < last_error) {
    update_candidates(candidates,
                      (PaletteMatch){.index = element_index, .error = error});
    last_error = error;
    step = 1;
    element_index++;
  } else {
    step = -1;
  }

  do {
    element_index += step;
    palette_color =
        get_fixed_palette_color((unsigned int)(element_index), color_space);

    error = COLOR_DIFF_FAST(color, palette_color);
    if (error > last_error) {
      break;
    }

    update_candidates(candidates,
                      (PaletteMatch){.index = element_index, .error = error});
    last_error = error;
  } while (element_index >= XTERM_FIRST_GRAY && element_index <= UINT8_MAX);
}

static void pick_color_fixed_16(const Color *color,
                                ColorSpace color_space,
                                ColorCandidates *candidates) {
  int element_index = 0;

  for (element_index = 0; element_index < XTERM_SYSTEM_COLORS;
       element_index++) {
    update_candidates_with_color_index_diff(
        candidates, color_space, color, element_index);
  }
}

static void pick_color_fixed_8(const Color *color,
                               ColorSpace color_space,
                               ColorCandidates *candidates) {
  int element_index = 0;

  for (element_index = 0; element_index < XTERM_BASIC_COLORS; element_index++) {
    update_candidates_with_color_index_diff(
        candidates, color_space, color, element_index);
  }
}

static void pick_color_fixed_256(const Color *color,
                                 ColorSpace color_space,
                                 ColorCandidates *candidates) {
  int element_index = 0;

  if (color_space == COLOR_SPACE_RGB) {
    pick_color_fixed_216_cube(color, color_space, candidates);
    pick_color_fixed_24_grays(color, color_space, candidates);

    /* Do this last so ties are broken in favor of high-index colors. */
    pick_color_fixed_16(color, color_space, candidates);
  } else {
    for (element_index = 0; element_index < XTERM_PALETTE_COLORS;
         element_index++) {
      update_candidates_with_color_index_diff(
          candidates, color_space, color, element_index);
    }
  }
}

static void pick_color_fixed_240(const Color *color,
                                 ColorSpace color_space,
                                 ColorCandidates *candidates) {
  int element_index = 0;

  if (color_space == COLOR_SPACE_RGB) {
    pick_color_fixed_216_cube(color, color_space, candidates);
    pick_color_fixed_24_grays(color, color_space, candidates);
  } else {
    /* Check color cube, but not lower 16, bg or fg. Slow! */
    for (element_index = XTERM_SYSTEM_COLORS;
         element_index < XTERM_PALETTE_COLORS;
         element_index++) {
      update_candidates_with_color_index_diff(
          candidates, color_space, color, element_index);
    }
  }
}

/* Pick the best approximation of color from a palette consisting of
 * fg_color and bg_color */
static void pick_color_fixed_fgbg(const Color *color,
                                  const Color *fg_color,
                                  const Color *bg_color,
                                  ColorCandidates *candidates) {
  int error = 0;

  error = COLOR_DIFF_FAST(color, fg_color);
  update_candidates(candidates,
                    (PaletteMatch){.index = PALETTE_INDEX_FG, .error = error});

  error = COLOR_DIFF_FAST(color, bg_color);
  update_candidates(candidates,
                    (PaletteMatch){.index = PALETTE_INDEX_BG, .error = error});
}

/* ----------------------------------- *
 * Pairwise nearest neighbor quantizer *
 * ----------------------------------- */

/* Implementation inspired by nQuant by Mark Tyler, Dmitry Groshev and
 * Miller Cy Chan.
 *
 * There's a nice description of the PNN algorithm and several fast
 * variants in DOI:10.1117/1.1412423 and DOI:10.1117/1.1604396. */

#define RATIO .5f

static const Vec3f32 PNN_COEFFS[3] = {
    VEC3F32_INIT(.299f, .587f, .114f),
    VEC3F32_INIT(-0.14713F, -0.28886F, 0.436F),
    VEC3F32_INIT(0.615F, -0.51499F, -0.10001F)};

typedef uint16_t PnnBinIndex;

typedef struct {
  Vec3f32 accum;
  float err;
  float count;
  PnnBinIndex nearest, next, prev, tm, mtm;
} PnnBin;

/* Use the high bits of each channel, packed as consecutive RGB fields. */
static int color_to_index(const Color *color, int bits_per_ch) {
  int discarded_bits = CHAR_BIT - bits_per_ch;
  return ((color->ch[0] >> discarded_bits) << (2 * bits_per_ch)) |
         ((color->ch[1] >> discarded_bits) << bits_per_ch) |
         (color->ch[2] >> discarded_bits);
}

typedef enum {
  PNN_CUBIC_COUNT = -1,
  PNN_PLAIN_COUNT,
  PNN_SQUARE_ROOT_COUNT,
  PNN_ROUNDED_SQUARE_ROOT_COUNT,
} PnnCountMode;

static void quantize_bin_count(PnnBin *bin, PnnCountMode mode) {
  switch (mode) {
    case PNN_CUBIC_COUNT:
      bin->count = truncf(cbrtf(bin->count));
      break;
    case PNN_PLAIN_COUNT:
      break;
    case PNN_SQUARE_ROOT_COUNT:
      bin->count = sqrtf(bin->count);
      break;
    case PNN_ROUNDED_SQUARE_ROOT_COUNT:
      bin->count = truncf(sqrtf(bin->count));
      break;
    default:
      abort();
  }
}

static void
find_nearest(PnnBin *bins, PnnBinIndex index, const Vec3f32 *rgb_weights) {
  PnnBin *bin1 = &bins[index];
  float err = FLT_MAX;
  PnnBinIndex nearest = 0;
  PnnBinIndex element_index = 0;
  PnnBinIndex inner_index = 0;

  for (element_index = bin1->next; element_index;
       element_index = bins[element_index].next) {
    float bin2_count = bins[element_index].count;
    float nerr2 = (bin1->count * bin2_count) / (bin1->count + bin2_count);
    float nerr = .0f;
    Vec3f32 target_vector;

    if (nerr2 >= err) {
      continue;
    }

    vec3f32_sub(&target_vector, &bins[element_index].accum, &bin1->accum);
    vec3f32_hadamard(&target_vector, &target_vector, &target_vector);
    vec3f32_hadamard(&target_vector, &target_vector, rgb_weights);
    vec3f32_mul_scalar(&target_vector, &target_vector, nerr2 * (1 - RATIO));
    nerr += vec3f32_sum_to_scalar(&target_vector);
    if (nerr >= err) {
      continue;
    }

    for (inner_index = 0; inner_index < 3; inner_index++) {
      vec3f32_sub(&target_vector, &bins[element_index].accum, &bin1->accum);
      vec3f32_hadamard(
          &target_vector, &target_vector, &PNN_COEFFS[inner_index]);
      vec3f32_hadamard(&target_vector, &target_vector, &target_vector);
      vec3f32_mul_scalar(&target_vector, &target_vector, nerr2 * RATIO);
      nerr += vec3f32_sum_to_scalar(&target_vector);
      if (nerr >= err) {
        break;
      }
    }

    if (nerr < err) {
      err = nerr;
      nearest = element_index;
    }
  }

  bin1->err = err;
  bin1->nearest = nearest;
}

static void vec3f32_add_color(Vec3f32 *out, const Color *col) {
  out->v[0] += (float)col->ch[0];
  out->v[1] += (float)col->ch[1];
  out->v[2] += (float)col->ch[2];
  /* Ignore alpha */
}

static void color_from_vec3f32_trunc(Color *col, const Vec3f32 *components) {
  col->ch[0] = (uint8_t)(components->v[0]);
  col->ch[1] = (uint8_t)(components->v[1]);
  col->ch[2] = (uint8_t)(components->v[2]);
  /* Ignore alpha */
}

typedef struct {
  const Color *pixels;
  size_t count;
  size_t step;
  int bits_per_channel;
  int alpha_threshold;
} PnnSampling;

static size_t sample_to_bins(PnnBin *bins, PnnSampling sampling) {
  size_t samples = 0;
  for (size_t index = 0; index < sampling.count; index += sampling.step) {
    const Color color = sampling.pixels[index];
    if (color.ch[3] < sampling.alpha_threshold) {
      continue;
    }

    PnnBin *bin = &bins[color_to_index(&color, sampling.bits_per_channel)];
    vec3f32_add_color(&bin->accum, &color);
    bin->count += 1.0F;
    samples++;
  }
  return samples;
}

static int compact_pnn_bins(PnnBin *bins, int max_bins) {
  int active = 0;
  for (int index = 0; index < max_bins; ++index) {
    PnnBin *bin = &bins[index];
    if (bin->count <= 0.0F) {
      continue;
    }
    vec3f32_mul_scalar(&bin->accum, &bin->accum, 1.0F / bin->count);
    bins[active++] = *bin;
  }
  return active;
}

static const float PNN_EQUAL_WEIGHTS_THRESHOLD = 0.03F;

typedef struct {
  int count;
  int target;
} PnnBinCounts;

static Vec3f32 prepare_pnn_bins(PnnBin *bins, PnnBinCounts counts) {
  Vec3f32 weights = PNN_COEFFS[0];
  PnnCountMode mode = counts.target < PNN_CUBIC_QUANTIZATION_LIMIT
                          ? PNN_CUBIC_COUNT
                          : PNN_SQUARE_ROOT_COUNT;
  float weight =
      MIN(PNN_MAX_WEIGHT, (float)counts.target / (float)counts.count);
  if (weight < PNN_EQUAL_WEIGHTS_THRESHOLD && weights.v[1] < 1.0F &&
      weights.v[1] >= PNN_COEFFS[0].v[1]) {
    weights = (Vec3f32)VEC3F32_INIT(1.0F, 1.0F, 1.0F);
    if (counts.target >= PNN_FINE_QUANTIZATION_LIMIT) {
      mode = PNN_PLAIN_COUNT;
    }
  }
  if (mode > PNN_PLAIN_COUNT && counts.target < PNN_FINE_QUANTIZATION_LIMIT) {
    mode = PNN_ROUNDED_SQUARE_ROOT_COUNT;
  }

  for (int index = 0; index < counts.count - 1; ++index) {
    bins[index].next = (PnnBinIndex)(index + 1);
    bins[index + 1].prev = (PnnBinIndex)index;
  }
  for (int index = 0; index < counts.count; ++index) {
    quantize_bin_count(&bins[index], mode);
  }
  return weights;
}

typedef struct {
  PnnBin *bins;
  PnnBinIndex *heap;
  Vec3f32 weights;
} PnnMergeQueue;

static void push_pnn_bin(PnnMergeQueue *queue, PnnBinIndex index) {
  find_nearest(queue->bins, index, &queue->weights);
  float error = queue->bins[index].err;
  size_t position = ++queue->heap[0];
  while (position > 1) {
    size_t parent = position / 2U;
    PnnBinIndex parent_index = queue->heap[parent];
    if (queue->bins[parent_index].err <= error) {
      break;
    }
    queue->heap[position] = parent_index;
    position = parent;
  }
  queue->heap[position] = index;
}

static void replace_pnn_heap_root(PnnMergeQueue *queue, PnnBinIndex index) {
  float error = queue->bins[index].err;
  size_t position = 1;
  size_t count = queue->heap[0];
  for (size_t child = 2; child <= count; child = position * 2U) {
    if (child < count && queue->bins[queue->heap[child]].err >
                             queue->bins[queue->heap[child + 1U]].err) {
      child++;
    }
    PnnBinIndex child_index = queue->heap[child];
    if (error <= queue->bins[child_index].err) {
      break;
    }
    queue->heap[position] = child_index;
    position = child;
  }
  queue->heap[position] = index;
}

static PnnBin *find_pnn_merge(PnnMergeQueue *queue, PnnBinIndex generation) {
  for (;;) {
    PnnBinIndex index = queue->heap[1];
    PnnBin *bin = &queue->bins[index];
    if (bin->tm >= bin->mtm && queue->bins[bin->nearest].mtm <= bin->tm) {
      return bin;
    }
    if (bin->mtm == UINT16_MAX) {
      index = queue->heap[queue->heap[0]--];
    } else {
      find_nearest(queue->bins, index, &queue->weights);
      bin->tm = generation;
    }
    replace_pnn_heap_root(queue, index);
  }
}

static void merge_pnn_bin(PnnMergeQueue *queue, PnnBinIndex generation) {
  PnnBin *bin = find_pnn_merge(queue, generation);
  PnnBin *neighbor = &queue->bins[bin->nearest];
  float distance = 1.0F / (bin->count + neighbor->count);
  Vec3f32 weighted_neighbor;

  vec3f32_mul_scalar(&bin->accum, &bin->accum, bin->count);
  vec3f32_mul_scalar(&weighted_neighbor, &neighbor->accum, neighbor->count);
  vec3f32_add(&bin->accum, &bin->accum, &weighted_neighbor);
  vec3f32_round(&bin->accum, &bin->accum);
  vec3f32_mul_scalar(&bin->accum, &bin->accum, distance);

  bin->count += neighbor->count;
  bin->mtm = (PnnBinIndex)(generation + 1U);
  queue->bins[neighbor->prev].next = neighbor->next;
  queue->bins[neighbor->next].prev = neighbor->prev;
  neighbor->mtm = UINT16_MAX;
}

static int pnn_palette(Palette *palette, PnnSampling sampling) {
  /* Reserve entries for the background and transparency. */
  enum { MAX_GENERATED_COLORS = XTERM_PALETTE_COLORS - 2 };

  assert(sampling.bits_per_channel >= 3);
  assert(sampling.bits_per_channel <= 5);
  int max_bins = 1 << (sampling.bits_per_channel * 3);
  PnnBin *bins = allocate_array((size_t)max_bins, sizeof(*bins), true);
  if (bins == NULL) {
    abort();
  }

  if (sample_to_bins(bins, sampling) < PNN_MIN_SAMPLE_COUNT) {
    /* Too many transparent pixels. Try again at maximum density. */
    memset(bins, 0, (size_t)max_bins * sizeof(*bins));
    sampling.step = 1;
    if (sample_to_bins(bins, sampling) == 0) {
      free(bins);
      return 0;
    }
  }

  int n_bins = compact_pnn_bins(bins, max_bins);
  PnnMergeQueue queue = {
      .bins = bins,
      .heap = allocate_array((size_t)max_bins + 1U, sizeof(*queue.heap), true),
      .weights = prepare_pnn_bins(
          bins,
          (PnnBinCounts){.count = n_bins, .target = MAX_GENERATED_COLORS}),
  };
  for (int index = 0; index < n_bins; ++index) {
    push_pnn_bin(&queue, (PnnBinIndex)index);
  }
  for (int index = 0; index < n_bins - MAX_GENERATED_COLORS; ++index) {
    merge_pnn_bin(&queue, (PnnBinIndex)index);
  }

  int colors = 0;
  PnnBinIndex index = 0;
  do {
    Color color = {0};
    color_from_vec3f32_trunc(&color, &bins[index].accum);
    color.ch[3] = UINT8_MAX;
    palette->colors[colors++].col[COLOR_SPACE_RGB] = color;
    index = bins[index].next;
  } while (index != 0);

  free(queue.heap);
  free(bins);
  return colors;
}

static void gen_din99d_color_space(Palette *palette) {
  int element_index = 0;

  for (element_index = 0; element_index < palette->n_colors; element_index++) {
    color_rgb_to_din99d(
        &palette->colors[element_index].col[COLOR_SPACE_RGB],
        &palette->colors[element_index].col[COLOR_SPACE_DIN99D]);
  }
}

static void gen_table(Palette *palette, ColorSpace color_space) {
  int element_index = 0;

  for (element_index = 0; element_index < palette->n_colors; element_index++) {
    const Color *col = NULL;

    if (element_index == palette->transparent_index) {
      continue;
    }

    col = &palette->colors[element_index].col[color_space];

    color_table_set_pen_color(&palette->table[color_space],
                              element_index,
                              (uint32_t)(col->ch[0] | (col->ch[1] << CHAR_BIT) |
                                         (col->ch[2] << PACKED_BYTE_2_SHIFT)));
  }

  color_table_sort(&palette->table[color_space]);
}

static void clean_up(Palette *palette_out) {
  int element_index = 0;
  int inner_index = 0;
  int best_diff = INT_MAX;
  int best_pair = 1;

  /* Reserve 0th pen for transparency and move colors up.
   * Eliminate duplicates and colors that would be the same in
   * sixel representation (0..100). */

  DEBUG(renderer_log("Colors before: %d\n", palette_out->n_colors));

  for (element_index = 1, inner_index = 1;
       element_index < palette_out->n_colors;
       element_index++) {
    Color *first = NULL;
    Color *second = NULL;
    int diff = 0;
    int sort_key = 0;

    first = &palette_out->colors[inner_index - 1].col[COLOR_SPACE_RGB];
    second = &palette_out->colors[element_index].col[COLOR_SPACE_RGB];

    /* Dividing by 256 is strictly not correct, but it's close enough for
     * comparison purposes, and a lot faster too. */
    sort_key = ((first->ch[0] * SIXEL_PERCENT_MAX) / XTERM_PALETTE_COLORS) -
               ((second->ch[0] * SIXEL_PERCENT_MAX) / XTERM_PALETTE_COLORS);
    diff = sort_key * sort_key;
    sort_key = ((first->ch[1] * SIXEL_PERCENT_MAX) / XTERM_PALETTE_COLORS) -
               ((second->ch[1] * SIXEL_PERCENT_MAX) / XTERM_PALETTE_COLORS);
    diff += sort_key * sort_key;
    sort_key = ((first->ch[2] * SIXEL_PERCENT_MAX) / XTERM_PALETTE_COLORS) -
               ((second->ch[2] * SIXEL_PERCENT_MAX) / XTERM_PALETTE_COLORS);
    diff += sort_key * sort_key;

    if (diff == 0) {
      DEBUG(renderer_log("%d and %d are the same\n", j - 1, i));
      continue;
    }
    if (diff < best_diff) {
      best_pair = inner_index - 1;
      best_diff = diff;
    }

    palette_out->colors[inner_index++] = palette_out->colors[element_index];
  }

  palette_out->n_colors = inner_index;

  DEBUG(renderer_log("Colors after: %d\n", palette_out->n_colors));

  assert(palette_out->n_colors >= 0 &&
         palette_out->n_colors <= XTERM_PALETTE_COLORS);

  if (palette_out->transparent_index < palette_out->n_colors) {
    if (palette_out->n_colors < XTERM_PALETTE_COLORS) {
      DEBUG(renderer_log("Color 0 moved to end (%d)\n", palette_out->n_colors));
      palette_out->colors[palette_out->n_colors] =
          palette_out->colors[palette_out->transparent_index];
      palette_out->n_colors++;
    } else {
      /* Delete one color to make room for transparency */
      palette_out->colors[best_pair] =
          palette_out->colors[palette_out->transparent_index];
      DEBUG(renderer_log("Color 0 replaced %d\n", best_pair));
    }
  }
}

/* --- *
 * API *
 * --- */

void palette_init(Palette *palette_out, PaletteType type) {
  int element_index = 0;

  init_palette();
  palette_out->type = type;
  palette_out->transparent_index = PALETTE_INDEX_TRANSPARENT;

  for (element_index = 0; element_index < PALETTE_INDEX_MAX; element_index++) {
    palette_out->colors[element_index].col[COLOR_SPACE_RGB] =
        *get_fixed_palette_color((unsigned int)(element_index),
                                 COLOR_SPACE_RGB);
    palette_out->colors[element_index].col[COLOR_SPACE_DIN99D] =
        *get_fixed_palette_color((unsigned int)(element_index),
                                 COLOR_SPACE_DIN99D);
  }

  switch (type) {
    case PALETTE_TYPE_FIXED_FGBG:
      palette_out->first_color = PALETTE_INDEX_FG;
      palette_out->n_colors = 2;
      break;

    case PALETTE_TYPE_FIXED_8:
      palette_out->n_colors = XTERM_BASIC_COLORS;
      break;

    case PALETTE_TYPE_FIXED_16:
      palette_out->n_colors = XTERM_SYSTEM_COLORS;
      break;

    case PALETTE_TYPE_FIXED_240:
      palette_out->first_color = XTERM_SYSTEM_COLORS;
      palette_out->n_colors = XTERM_PALETTE_COLORS - XTERM_SYSTEM_COLORS;
      break;

    case PALETTE_TYPE_FIXED_256:
      palette_out->first_color = 0;
      palette_out->n_colors = XTERM_PALETTE_COLORS;
      break;

    case PALETTE_TYPE_DYNAMIC_256:
      for (element_index = 0; element_index < COLOR_SPACE_MAX;
           element_index++) {
        color_table_init(&palette_out->table[element_index]);
      }
      break;
    default:
      abort();
  }
}

void palette_deinit(Palette *palette) {
  int element_index = 0;

  if (palette->type == PALETTE_TYPE_DYNAMIC_256) {
    for (element_index = 0; element_index < COLOR_SPACE_MAX; element_index++) {
      color_table_deinit(&palette->table[element_index]);
    }
  }
}

int palette_get_first_color(const Palette *palette) {
  return palette->first_color;
}

int palette_get_n_colors(const Palette *palette) {
  return palette->n_colors;
}

void palette_copy(const Palette *src, Palette *dest) {
  memcpy(dest, src, sizeof(*dest));
}

/* pixels must point to RGBA8888 data to sample */
/* FIXME: Rowstride etc? */
void palette_generate(Palette *palette_out, PaletteSamples samples) {
  const QualityParams *params = NULL;
  Color background;
  size_t step = 0;

  if (palette_out->type != PALETTE_TYPE_DYNAMIC_256) {
    return;
  }

  /* --- Determine quality parameters --- */

  float quality = samples.quality;
  if (quality < 0.0F) {
    quality = DEFAULT_PALETTE_QUALITY;
  }
  quality = CLAMP(quality, 0.0F, 1.0F);

  params = get_quality_params(quality);
  step = samples.count / (size_t)(params->n_samples);

  /* If step is small, revert to dense sampling. We're going to fetch
   * every cache line anyway, might as well make the most of it. */
  if (step <= 4) {
    step = 1;
  }

  /* --- Generate --- */

  palette_out->n_colors = pnn_palette(
      palette_out,
      (PnnSampling){.pixels = samples.pixels,
                    .count = samples.count,
                    .step = step,
                    .bits_per_channel = params->bits_per_ch,
                    .alpha_threshold = MAX(palette_out->alpha_threshold, 1)});

  /* Append BG color to the dynamic 0-255 range */
  background = palette_out->colors[PALETTE_INDEX_BG].col[COLOR_SPACE_RGB];
  background.ch[3] = UINT8_MAX;
  palette_out->colors[palette_out->n_colors].col[COLOR_SPACE_RGB] = background;
  palette_out->n_colors++;

  clean_up(palette_out);
  gen_table(palette_out, COLOR_SPACE_RGB);

  if (samples.color_space == COLOR_SPACE_DIN99D) {
    gen_din99d_color_space(palette_out);
    gen_table(palette_out, COLOR_SPACE_DIN99D);
  }
}

int palette_lookup_nearest(const Palette *palette,
                           ColorSpace color_space,
                           const Color *color,
                           ColorCandidates *candidates) {
  if (palette->type == PALETTE_TYPE_DYNAMIC_256) {
    int result = 0;

    /* Transparency */
    if (color->ch[3] < palette->alpha_threshold) {
      return palette->transparent_index;
    }

    result = color_table_find_nearest_pen(
        &palette->table[color_space],
        (uint32_t)(color->ch[0] | (color->ch[1] << CHAR_BIT) |
                   (color->ch[2] << PACKED_BYTE_2_SHIFT)));

    if (candidates) {
      /* The only consumer of multiple candidates is the cell canvas, and that
       * supports fixed palettes only. Therefore, in practice we'll never end up
       * here. Let's not leave a loose end, though... */

      candidates->index[0] = (int16_t)(result);
      candidates->index[1] = (int16_t)(result);
      candidates->error[0] = 0;
      candidates->error[1] = 0;
    }

    return result;
  }
  ColorCandidates candidates_temp;

  if (!candidates) {
    candidates = &candidates_temp;
  }

  init_candidates(candidates);

  if (color->ch[3] < palette->alpha_threshold) {
    /* Transparency */
    candidates->index[0] = (int16_t)(palette->transparent_index);
    candidates->index[1] = (int16_t)(palette->transparent_index);
    candidates->error[0] = 0;
    candidates->error[1] = 0;
  } else if (palette->type == PALETTE_TYPE_FIXED_256) {
    pick_color_fixed_256(color, color_space, candidates);
  } else if (palette->type == PALETTE_TYPE_FIXED_240) {
    pick_color_fixed_240(color, color_space, candidates);
  } else if (palette->type == PALETTE_TYPE_FIXED_16) {
    pick_color_fixed_16(color, color_space, candidates);
  } else if (palette->type == PALETTE_TYPE_FIXED_8) {
    pick_color_fixed_8(color, color_space, candidates);
  } else { /* PALETTE_TYPE_FIXED_FGBG */
    pick_color_fixed_fgbg(color,
                          &palette->colors[PALETTE_INDEX_FG].col[color_space],
                          &palette->colors[PALETTE_INDEX_BG].col[color_space],
                          candidates);
  }

  if (palette->transparent_index < XTERM_PALETTE_COLORS) {
    if (candidates->index[0] == palette->transparent_index) {
      candidates->index[0] = candidates->index[1];
      candidates->error[0] = candidates->error[1];
    } else {
      if (candidates->index[0] == PALETTE_INDEX_TRANSPARENT) {
        candidates->index[0] = (int16_t)(palette->transparent_index);
      }
      if (candidates->index[1] == PALETTE_INDEX_TRANSPARENT) {
        candidates->index[1] = (int16_t)(palette->transparent_index);
      }
    }
  }

  return candidates->index[0];
}

int palette_lookup_with_error(const Palette *palette,
                              ColorSpace color_space,
                              Color color,
                              ColorAccum *error_inout) {
  if (!error_inout) {
    return palette_lookup_nearest(palette, color_space, &color, NULL);
  }

  ColorAccum compensated_color = {0};
  for (int channel = 0; channel < 3; ++channel) {
    compensated_color.ch[channel] =
        (int16_t)((float)color.ch[channel] +
                  (((float)error_inout->ch[channel] * COLOR_ERROR_FEEDBACK) /
                   COLOR_ERROR_DIVISOR));
    color.ch[channel] =
        (uint8_t)CLAMP(compensated_color.ch[channel], 0, UINT8_MAX);
  }

  int index = palette_lookup_nearest(palette, color_space, &color, NULL);
  if (index < 0 || index >= PALETTE_INDEX_MAX ||
      index == palette->transparent_index) {
    memset(error_inout, 0, sizeof(*error_inout));
  } else {
    const Color *found = &palette->colors[index].col[color_space];
    for (int channel = 0; channel < 3; ++channel) {
      error_inout->ch[channel] =
          (int16_t)(compensated_color.ch[channel] - found->ch[channel]);
    }
  }
  return index;
}

PaletteType palette_get_type(const Palette *palette) {
  return palette->type;
}

const Color *
palette_get_color(const Palette *palette, ColorSpace color_space, int index) {
  return &palette->colors[index].col[color_space];
}

void palette_set_color(Palette *palette, int index, const Color *color) {
  palette->colors[index].col[COLOR_SPACE_RGB] = *color;
  color_rgb_to_din99d(&palette->colors[index].col[COLOR_SPACE_RGB],
                      &palette->colors[index].col[COLOR_SPACE_DIN99D]);
}

int palette_get_alpha_threshold(const Palette *palette) {
  return palette->alpha_threshold;
}

void palette_set_alpha_threshold(Palette *palette, int alpha_threshold) {
  palette->alpha_threshold = alpha_threshold;
}

int palette_get_transparent_index(const Palette *palette) {
  return palette->transparent_index;
}

void palette_set_transparent_index(Palette *palette, int index) {
  palette->transparent_index = index;
}
