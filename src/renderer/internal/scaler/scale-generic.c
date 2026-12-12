/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright © 2019-2025 Hans Petter Jansson. See COPYING for details. */

#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h> /* memset */
#include "internal/scaler/scale.h"
#include "scale-private.h"

enum {
  PACKED_BYTE_4_SHIFT = 4 * CHAR_BIT,
  PACKED_BYTE_2_SHIFT = 2 * CHAR_BIT,
  PACKED_MASK_BITS_0_TO_10 = 0x7ff,
  PACKED_BYTE_6_SHIFT = 6 * CHAR_BIT,
  PACKED_BYTE_3_SHIFT = 3 * CHAR_BIT,
  PACKED_MASK_BITS_0_TO_7_AND_16_TO_23 = 0xff00ff,
  PACKED_MASK_BITS_8_TO_15 = 0xff00,
  PACKED_BYTE_5_SHIFT = 5 * CHAR_BIT,
  PACKED_MASK_BITS_16_TO_23 = 0xff0000,
};
static const uint64_t
    PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55 =
        UINT64_C(0x00ff00ff00ff00ff);
static const uint64_t PACKED_MASK_BITS_0_TO_7_AND_32_TO_39 =
    UINT64_C(0x000000ff000000ff);
static const uint64_t PACKED_MASK_BITS_16_TO_23_AND_48_TO_55 =
    UINT64_C(0x00ff000000ff0000);
static const uint64_t PACKED_MASK_BITS_0_TO_10_AND_32_TO_42 =
    UINT64_C(0x000007ff000007ff);
static const uint64_t PACKED_MASK_BITS_32_TO_42 = UINT64_C(0x000007ff00000000);
static const uint32_t PACKED_MASK_BITS_8_TO_15_AND_24_TO_31 =
    UINT32_C(0xff00ff00);
static const uint32_t PACKED_MASK_BITS_24_TO_31 = UINT32_C(0xff000000);
static const uint64_t PACKED_MASK_BITS_8_TO_63 = UINT64_C(0xffffffffffffff00);
static const uint64_t PACKED_MASK_BITS_32_TO_63 = UINT64_C(0xffffffff00000000);
static const uint64_t PACKED_MASK_BITS_0_TO_23_AND_32_TO_55 =
    UINT64_C(0x00ffffff00ffffff);
static const uint64_t PACKED_MASK_BITS_0_TO_15_AND_32_TO_47 =
    UINT64_C(0x0000ffff0000ffff);
static const uint64_t PACKED_MASK_BITS_16_TO_31_AND_48_TO_63 =
    UINT64_C(0xffff0000ffff0000);
static const uint64_t PACKED_MASK_BITS_0_TO_31_WIDE =
    UINT64_C(0x00000000ffffffff);

static const uint64_t PACKED_MASK_BITS_0_TO_30_AND_32_TO_62 =
    UINT64_C(0x7fffffff7fffffff);
static const uint64_t
    PACKED_MASK_BITS_0_TO_14_AND_16_TO_30_AND_32_TO_46_AND_48_TO_62 =
        UINT64_C(0x7fff7fff7fff7fff);
enum {
  ALPHA_LINEAR_SHIFT = 3,
  ALPHA_LINEAR_ROUNDING = (1 << ALPHA_LINEAR_SHIFT) - 1
};

typedef struct {
  const uint64_t *top;
  const uint64_t *bottom;
} ScaleBilinearSamples;

typedef struct {
  uint32_t length;
  uint16_t weight;
} ScaleWeightedSpan;

/* ---------------------- *
 * Context initialization *
 * ---------------------- */

/* Linear precalc array:
 *
 * Each sample is extracted from a pair of adjacent pixels. The sample precalc
 * consists of the first pixel's index, followed by its sample fraction
 * [0..256]. The second sample is implicitly taken at index+1 and weighted as
 * 256-fraction. _   _   _ In   |_| |_| |_|
 *        \_/ \_/   <- two samples per output pixel
 * Out    |_| |_|
 *
 * When halving,
 *       _   _   _
 * In   |_| |_| |_|
 *        \_/ \_/   <- four samples per output pixel
 *        |_| |_|
 *          \_/     <- halving
 * Out      |_|
 */

typedef struct {
  int first_index;
  int end_index;
  uint64_t first_offset;
  uint64_t step;
  int source_pixels;
  int clip_before;
} ScaleLinearRange;

static uint16_t *precalc_linear_range(uint16_t *output,
                                      ScaleLinearRange range) {
  uint64_t sample_offset = range.first_offset;
  for (int index = range.first_index; index < range.end_index; ++index) {
    uint16_t source_pixel = (uint16_t)(sample_offset / SCALE_BILIN_MULTIPLIER);
    if (source_pixel >= range.source_pixels - 1) {
      if (index >= range.clip_before) {
        *output++ = (uint16_t)(range.source_pixels - 2);
        *output++ = 0;
      }
      continue;
    }
    if (index >= range.clip_before) {
      *output++ = source_pixel;
      *output++ = (uint16_t)(SCALE_SMALL_MUL -
                             ((sample_offset /
                               (SCALE_BILIN_MULTIPLIER / SCALE_SMALL_MUL)) %
                              SCALE_SMALL_MUL));
    }
    sample_offset += range.step;
  }
  return output;
}

static void precalc_bilinear_array(ScaleDim *dim) {
  uint16_t *array = dim->precalc;
  uint64_t src_dim_spx = dim->src_size_spx;
  uint64_t dest_ofs_spx = (uint64_t)dim->placement_ofs_spx;
  uint64_t dest_dim_spx = dim->placement_size_prehalving_spx;
  unsigned int n_halvings = dim->n_halvings;
  uint32_t dest_dim_prehalving_px = dim->placement_size_prehalving_px;
  uint32_t src_dim_px = (uint32_t)SCALE_SPX_TO_PX(src_dim_spx);
  uint64_t first_sample_ofs[3];
  uint64_t sample_step = 0;

  assert(src_dim_px > 1);

  dest_ofs_spx %= SCALE_SUBPIXEL_MUL;

  if (src_dim_spx > dest_dim_spx) {
    /* Minification */
    sample_step = (src_dim_spx * SCALE_BILIN_MULTIPLIER) / dest_dim_spx;
    first_sample_ofs[0] = (sample_step - SCALE_BILIN_MULTIPLIER) / 2;
    first_sample_ofs[1] = ((sample_step - SCALE_BILIN_MULTIPLIER) / 2) +
                          ((sample_step * (SCALE_SUBPIXEL_MUL - dest_ofs_spx) *
                            (1 << n_halvings)) /
                           SCALE_SUBPIXEL_MUL);
  } else {
    /* Magnification */
    sample_step =
        ((src_dim_spx - SCALE_SUBPIXEL_MUL) * SCALE_BILIN_MULTIPLIER) /
        (dest_dim_spx > SCALE_SUBPIXEL_MUL ? (dest_dim_spx - SCALE_SUBPIXEL_MUL)
                                           : 1);
    first_sample_ofs[0] = 0;
    first_sample_ofs[1] = (sample_step * (SCALE_SUBPIXEL_MUL - dest_ofs_spx)) /
                          SCALE_SUBPIXEL_MUL;
  }

  first_sample_ofs[2] =
      ((((src_dim_spx * SCALE_BILIN_MULTIPLIER * 2) / SCALE_SUBPIXEL_MUL) +
        sample_step - SCALE_BILIN_MULTIPLIER) /
       2) -
      (sample_step * (1U << n_halvings));

  int fringe = 1 << n_halvings;
  ScaleLinearRange range = {.end_index = fringe,
                            .first_offset = first_sample_ofs[0],
                            .step = sample_step,
                            .source_pixels = (int)src_dim_px,
                            .clip_before = dim->clip_before_px};
  array = precalc_linear_range(array, range);

  /* The main and right ranges are empty when the output is one pixel. */
  if (dest_dim_prehalving_px > (uint32_t)fringe) {
    range.first_index = fringe;
    range.end_index = (int)dest_dim_prehalving_px - fringe;
    range.first_offset = first_sample_ofs[1];
    array = precalc_linear_range(array, range);

    range.first_index = range.end_index;
    range.end_index = (int)dest_dim_prehalving_px;
    range.first_offset = first_sample_ofs[2];
    (void)precalc_linear_range(array, range);
  }
}

static void precalc_boxes_array(ScaleDim *dim) {
  uint32_t *array = dim->precalc;
  uint32_t src_dim_spx = dim->src_size_spx;
  int32_t dest_dim = (int32_t)dim->placement_size_px;
  uint32_t dest_ofs_spx = (uint32_t)dim->placement_ofs_spx;
  uint32_t dest_dim_spx = dim->placement_size_spx;
  int32_t dest_clip_before_px = dim->clip_before_px;
  uint64_t frac_f = 0;
  uint64_t frac_step_f = 0;
  uint64_t fraction = 0;
  uint64_t stride = 0;
  uint64_t multiplier_numerator = 0;
  uint64_t multiplier_denominator = 0;
  int element_index = 0;
  int dest_i = 0;

  dest_ofs_spx %= SCALE_SUBPIXEL_MUL;

  /* Output sample can't be less than a pixel. Fringe opacity is applied in
   * a separate step. FIXME: May cause wrong subpixel distribution -- revisit.
   */
  if (dest_dim_spx < SCALE_SUBPIXEL_MUL) {
    dest_dim_spx = SCALE_SUBPIXEL_MUL;
  }

  frac_step_f =
      ((uint64_t)src_dim_spx * SCALE_BIG_MUL) / (uint64_t)dest_dim_spx;

  stride = frac_step_f / (uint64_t)SCALE_BIG_MUL;
  fraction = (frac_step_f / SCALE_SMALL_MUL) % SCALE_SMALL_MUL;

  /* We divide by (b + 1) instead of just (b) to avoid overflows in
   * scale_128bpp_half(), which would affect horizontal box scaling. The
   * fudge factor counters limited precision in the inverted division
   * operation. It causes 16-bit values to undershoot by less than 127/65535
   * (<.2%). Since the final output is 8-bit, and rounding neutralizes the
   * error, this doesn't matter. */

  multiplier_numerator = (SCALE_BOXES_MULTIPLIER * UINT8_MAX);
  multiplier_denominator =
      ((stride * UINT8_MAX) + ((fraction * UINT8_MAX) / SCALE_SUBPIXEL_MUL));
  dim->span_step = (uint32_t)(frac_step_f / SCALE_SMALL_MUL);
  dim->span_mul =
      (uint32_t)((multiplier_numerator + (multiplier_denominator / 2)) /
                 (multiplier_denominator + 1));

  /* Left fringe */
  element_index = 0;
  dest_i = 0;

  if (dest_i >= dest_clip_before_px) {
    array[element_index++] = 0;
  }

  /* Main range */
  frac_f = ((frac_step_f * (SCALE_SUBPIXEL_MUL - dest_ofs_spx)) /
            SCALE_SUBPIXEL_MUL);
  for (dest_i = 1; dest_i < dest_dim - 1; dest_i++) {
    if (dest_i >= dest_clip_before_px) {
      array[element_index++] = (uint32_t)(frac_f / SCALE_SMALL_MUL);
    }
    frac_f += frac_step_f;
  }

  /* Right fringe */
  if (dest_dim > 1 && dest_i >= dest_clip_before_px) {
    array[element_index++] =
        (uint32_t)((((uint64_t)src_dim_spx * SCALE_SMALL_MUL - frac_step_f) /
                    SCALE_SMALL_MUL));
  }
}

static void init_dim(ScaleDim *dim) {
  if (dim->filter_type == SCALE_FILTER_BOX) {
    precalc_boxes_array(dim);
  } else if (dim->filter_type != SCALE_FILTER_ONE &&
             dim->filter_type != SCALE_FILTER_COPY) {
    precalc_bilinear_array(dim);
  }
}

static void init_horizontal(ScaleCtx *scale_ctx) {
  init_dim(&scale_ctx->hdim);
}

static void init_vertical(ScaleCtx *scale_ctx) {
  init_dim(&scale_ctx->vdim);
}

/* ---------------------- *
 * sRGB/linear conversion *
 * ---------------------- */

static void from_srgb_pixel_xxxa_128bpp(uint64_t *SCALE_RESTRICT pixel_inout) {
  uint64_t part = 0;

  part = pixel_inout[0];
  pixel_inout[0] = ((uint64_t)SCALE_FROM_SRGB_LUT[part >> PACKED_BYTE_4_SHIFT]
                    << PACKED_BYTE_4_SHIFT) |
                   SCALE_FROM_SRGB_LUT[part & UINT8_MAX];

  part = pixel_inout[1];
  pixel_inout[1] = ((uint64_t)SCALE_FROM_SRGB_LUT[part >> PACKED_BYTE_4_SHIFT]
                    << PACKED_BYTE_4_SHIFT) |
                   ((part & UINT32_MAX) << ALPHA_LINEAR_SHIFT) |
                   ALPHA_LINEAR_ROUNDING;
}

static void to_srgb_pixel_xxxa_128bpp(const uint64_t *pixel_in,
                                      uint64_t *pixel_out) {
  pixel_out[0] =
      (((uint64_t)SCALE_TO_SRGB_LUT[pixel_in[0] >> PACKED_BYTE_4_SHIFT])
       << PACKED_BYTE_4_SHIFT) |
      SCALE_TO_SRGB_LUT[pixel_in[0] & UINT16_MAX];

  pixel_out[1] =
      (((uint64_t)SCALE_TO_SRGB_LUT[pixel_in[1] >> PACKED_BYTE_4_SHIFT])
       << PACKED_BYTE_4_SHIFT) |
      (pixel_in[1] & UINT32_MAX); /* FIXME: No need to preserve alpha? */
}

/* Fetches alpha from linear pixel. Input alpha is in the range [0x000..0x7ff].
 * Returned alpha is in the range [0x00..0xff], rounded towards 0xff. */
static uint8_t
get_alpha_from_linear_xxxa_128bpp(const uint64_t *SCALE_RESTRICT pixel_in) {
  uint16_t alpha =
      (uint16_t)((pixel_in[1] + ALPHA_LINEAR_ROUNDING) >> ALPHA_LINEAR_SHIFT);
  return (uint8_t)(alpha - (alpha >> CHAR_BIT)); /* Turn 0x100 into 0xff */
}

/* ----------------- *
 * Premultiplication *
 * ----------------- */

static void
unpremul_p8_to_u_128bpp(const uint64_t *input, uint64_t *out, uint8_t alpha) {
  out[0] = ((input[0] * SCALE_INV_DIV_P8_LUT[alpha]) >> INVERTED_DIV_SHIFT_P8) &
           PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
  out[1] = ((input[1] * SCALE_INV_DIV_P8_LUT[alpha]) >> INVERTED_DIV_SHIFT_P8) &
           PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
}

static SCALE_INLINE uint64_t premul_u_to_p8_64bpp(const uint64_t input,
                                                  uint16_t alpha) {
  return ((input * (alpha + 1)) >> CHAR_BIT) &
         PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
}

static uint64_t unpremul_p8_to_u_64bpp(const uint64_t input, uint8_t alpha) {
  uint64_t in_128bpp[2];
  uint64_t dest_128bpp[2];

  in_128bpp[0] = (input & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39);
  in_128bpp[1] =
      (input & PACKED_MASK_BITS_16_TO_23_AND_48_TO_55) >> PACKED_BYTE_2_SHIFT;

  unpremul_p8_to_u_128bpp(in_128bpp, dest_128bpp, alpha);

  return dest_128bpp[0] | (dest_128bpp[1] << PACKED_BYTE_2_SHIFT);
}

static void premul_ul_to_p8l_128bpp(uint64_t *SCALE_RESTRICT inout,
                                    uint16_t alpha) {
  inout[0] = ((inout[0] * (alpha + 1)) >> CHAR_BIT) &
             PACKED_MASK_BITS_0_TO_10_AND_32_TO_42;
  inout[1] =
      (((inout[1] * (alpha + 1)) >> CHAR_BIT) & PACKED_MASK_BITS_32_TO_42) |
      (inout[1] & PACKED_MASK_BITS_0_TO_10);
}

static void
unpremul_p8l_to_ul_128bpp(const uint64_t *input, uint64_t *out, uint8_t alpha) {
  out[0] =
      ((input[0] * SCALE_INV_DIV_P8L_LUT[alpha]) >> INVERTED_DIV_SHIFT_P8L) &
      PACKED_MASK_BITS_0_TO_10_AND_32_TO_42;
  out[1] =
      ((input[1] * SCALE_INV_DIV_P8L_LUT[alpha]) >> INVERTED_DIV_SHIFT_P8L) &
      PACKED_MASK_BITS_0_TO_10_AND_32_TO_42;
}

static void premul_u_to_p16_128bpp(uint64_t *inout, uint8_t alpha) {
  inout[0] = inout[0] * ((uint16_t)alpha + 2);
  inout[1] = inout[1] * ((uint16_t)alpha + 2);
}

static void unpremul_p16_to_u_128bpp(const uint64_t *SCALE_RESTRICT input,
                                     uint64_t *SCALE_RESTRICT out,
                                     uint8_t alpha) {
  out[0] =
      ((input[0] * SCALE_INV_DIV_P16_LUT[alpha]) >> INVERTED_DIV_SHIFT_P16) &
      PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
  out[1] =
      ((input[1] * SCALE_INV_DIV_P16_LUT[alpha]) >> INVERTED_DIV_SHIFT_P16) &
      PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
}

static void premul_ul_to_p16l_128bpp(uint64_t *inout, uint8_t alpha) {
  inout[0] = inout[0] * ((uint16_t)alpha + 2);
  inout[1] = inout[1] * ((uint16_t)alpha + 2);
}

static void unpremul_p16l_to_ul_128bpp(const uint64_t *SCALE_RESTRICT input,
                                       uint64_t *SCALE_RESTRICT out,
                                       uint8_t alpha) {
  out[0] =
      ((input[0] * SCALE_INV_DIV_P16L_LUT[alpha]) >> INVERTED_DIV_SHIFT_P16L) &
      PACKED_MASK_BITS_0_TO_10_AND_32_TO_42;
  out[1] =
      ((input[1] * SCALE_INV_DIV_P16L_LUT[alpha]) >> INVERTED_DIV_SHIFT_P16L) &
      PACKED_MASK_BITS_0_TO_10_AND_32_TO_42;
}

/* --------- *
 * Repacking *
 * --------- */

/* It's nice to be able to shift by a negative amount */
#define SHIFT_S(in, s) (((s) >= 0) ? (in) << (s) : (in) >> -(s))

/* This is kind of bulky (~13 x86 insns), but it's about the same as using
 * unions, and we don't have to worry about endianness. */
#define PACK_FROM_1234_64BPP(in, a, b, c, d)                                   \
  ((SHIFT_S((in), (((a) - 1) * 16) + 8 - 32) & 0xff000000) |                   \
   (SHIFT_S((in), (((b) - 1) * 16) + 8 - 40) & 0x00ff0000) |                   \
   (SHIFT_S((in), (((c) - 1) * 16) + 8 - 48) & 0x0000ff00) |                   \
   (SHIFT_S((in), (((d) - 1) * 16) + 8 - 56) & 0x000000ff))

#define PACK_FROM_1234_128BPP(in, a, b, c, d)                                  \
  ((SHIFT_S(((in)[((a) - 1) >> 1]), ((((a) - 1) & 1) * 32) + 24 - 32) &        \
    0xff000000) |                                                              \
   (SHIFT_S(((in)[((b) - 1) >> 1]), ((((b) - 1) & 1) * 32) + 24 - 40) &        \
    0x00ff0000) |                                                              \
   (SHIFT_S(((in)[((c) - 1) >> 1]), ((((c) - 1) & 1) * 32) + 24 - 48) &        \
    0x0000ff00) |                                                              \
   (SHIFT_S(((in)[((d) - 1) >> 1]), ((((d) - 1) & 1) * 32) + 24 - 56) &        \
    0x000000ff))

/* ---------------------- *
 * Repacking: 24/32 -> 64 *
 * ---------------------- */

static uint64_t unpack_pixel_123_p8_to_132a_p8_64bpp(const uint8_t *pixel) {
  return ((uint64_t)pixel[0] << PACKED_BYTE_6_SHIFT) |
         ((uint32_t)pixel[1] << PACKED_BYTE_2_SHIFT) |
         ((uint64_t)pixel[2] << PACKED_BYTE_4_SHIFT) | UINT8_MAX;
}

SCALE_REPACK_ROW_DEF(
    123, 24, 8, PREMUL8, COMPRESSED, 1324, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_123_p8_to_132a_p8_64bpp(src_row);
    src_row += 3;
  }
}
SCALE_REPACK_ROW_DEF_END

static SCALE_INLINE uint64_t
unpack_pixel_1234_p8_to_1324_p8_64bpp(uint32_t pixel) {
  return (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15_AND_24_TO_31)
          << PACKED_BYTE_3_SHIFT) |
         (pixel & PACKED_MASK_BITS_0_TO_7_AND_16_TO_23);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 1324, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_1234_p8_to_1324_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

static SCALE_INLINE uint64_t
unpack_pixel_1234_p8_to_3241_p8_64bpp(uint32_t pixel) {
  return (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15) << PACKED_BYTE_5_SHIFT) |
         (((uint64_t)pixel & PACKED_MASK_BITS_0_TO_7_AND_16_TO_23)
          << PACKED_BYTE_2_SHIFT) |
         (pixel >> PACKED_BYTE_3_SHIFT);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 3241, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_1234_p8_to_3241_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

static SCALE_INLINE uint64_t
unpack_pixel_1234_p8_to_2431_p8_64bpp(uint32_t pixel) {
  uint64_t p64 = pixel;

  return ((p64 & PACKED_MASK_BITS_0_TO_7_AND_16_TO_23) << PACKED_BYTE_4_SHIFT) |
         ((p64 & PACKED_MASK_BITS_8_TO_15) << CHAR_BIT) |
         ((p64 & PACKED_MASK_BITS_24_TO_31) >> PACKED_BYTE_3_SHIFT);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 2431, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_1234_p8_to_2431_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

static uint64_t unpack_pixel_a234_u_to_324a_p8_64bpp(uint32_t pixel) {
  uint64_t p64 =
      (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15) << PACKED_BYTE_5_SHIFT) |
      (((uint64_t)pixel & PACKED_MASK_BITS_0_TO_7_AND_16_TO_23)
       << PACKED_BYTE_2_SHIFT);
  uint8_t alpha = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);

  return (premul_u_to_p8_64bpp(p64, alpha) & PACKED_MASK_BITS_8_TO_63) | alpha;
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 3241, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_a234_u_to_324a_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

static uint64_t unpack_pixel_1234_u_to_2431_p8_64bpp(uint32_t pixel) {
  uint64_t p64 = (((uint64_t)pixel & PACKED_MASK_BITS_0_TO_7_AND_16_TO_23)
                  << PACKED_BYTE_4_SHIFT) |
                 (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15) << CHAR_BIT);
  uint8_t alpha = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);

  return (premul_u_to_p8_64bpp(p64, alpha) & PACKED_MASK_BITS_8_TO_63) | alpha;
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 2431, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_1234_u_to_2431_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

static uint64_t unpack_pixel_123a_u_to_132a_p8_64bpp(uint32_t pixel) {
  uint64_t p64 = (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15_AND_24_TO_31)
                  << PACKED_BYTE_3_SHIFT) |
                 (pixel & PACKED_MASK_BITS_16_TO_23);
  uint8_t alpha = pixel & UINT8_MAX;

  return (premul_u_to_p8_64bpp(p64, alpha) & PACKED_MASK_BITS_8_TO_63) | alpha;
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 1324, 64, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = unpack_pixel_123a_u_to_132a_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

/* ----------------------- *
 * Repacking: 24/32 -> 128 *
 * ----------------------- */

static void unpack_pixel_123_p8_to_123a_p8_128bpp(const uint8_t *input,
                                                  uint64_t *out) {
  out[0] = ((uint64_t)input[0] << PACKED_BYTE_4_SHIFT) | input[1];
  out[1] = ((uint64_t)input[2] << PACKED_BYTE_4_SHIFT) | UINT8_MAX;
}

SCALE_REPACK_ROW_DEF(
    123, 24, 8, PREMUL8, COMPRESSED, 1234, 128, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_123_p8_to_123a_p8_128bpp(src_row, dest_row);
    src_row += 3;
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    123, 24, 8, PREMUL8, COMPRESSED, 1234, 128, 64, PREMUL8, LINEAR) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = 0;
    unpack_pixel_123_p8_to_123a_p8_128bpp(src_row, dest_row);
    alpha = (uint8_t)(dest_row[1]);
    from_srgb_pixel_xxxa_128bpp(dest_row);
    dest_row[1] = (dest_row[1] & PACKED_MASK_BITS_32_TO_63) |
                  (unsigned long)((alpha << ALPHA_LINEAR_SHIFT)) |
                  ALPHA_LINEAR_ROUNDING;
    src_row += 3;
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_123a_p8_to_123a_p8_128bpp(uint32_t pixel,
                                                   uint64_t *out) {
  uint64_t p64 = pixel;
  out[0] = ((p64 & PACKED_MASK_BITS_24_TO_31) << CHAR_BIT) |
           ((p64 & PACKED_MASK_BITS_16_TO_23) >> PACKED_BYTE_2_SHIFT);
  out[1] = ((p64 & PACKED_MASK_BITS_8_TO_15) << PACKED_BYTE_3_SHIFT) |
           (p64 & UINT8_MAX);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 1234, 128, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_123a_p8_to_123a_p8_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 1234, 128, 64, PREMUL8, LINEAR) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = 0;
    unpack_pixel_123a_p8_to_123a_p8_128bpp(*(src_row++), dest_row);
    alpha = (uint8_t)(dest_row[1]);
    from_srgb_pixel_xxxa_128bpp(dest_row);
    dest_row[1] = (dest_row[1] & PACKED_MASK_BITS_32_TO_63) |
                  (unsigned long)((alpha << ALPHA_LINEAR_SHIFT)) |
                  ALPHA_LINEAR_ROUNDING;
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_a234_p8_to_234a_p8_128bpp(uint32_t pixel,
                                                   uint64_t *out) {
  uint64_t p64 = pixel;
  out[0] = ((p64 & PACKED_MASK_BITS_16_TO_23) << PACKED_BYTE_2_SHIFT) |
           ((p64 & PACKED_MASK_BITS_8_TO_15) >> CHAR_BIT);
  out[1] = ((p64 & UINT8_MAX) << PACKED_BYTE_4_SHIFT) |
           ((p64 & PACKED_MASK_BITS_24_TO_31) >> PACKED_BYTE_3_SHIFT);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 2341, 128, 64, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_a234_p8_to_234a_p8_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, PREMUL8, COMPRESSED, 2341, 128, 64, PREMUL8, LINEAR) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = 0;
    unpack_pixel_a234_p8_to_234a_p8_128bpp(*(src_row++), dest_row);
    alpha = (uint8_t)(dest_row[1]);
    from_srgb_pixel_xxxa_128bpp(dest_row);
    dest_row[1] = (dest_row[1] & PACKED_MASK_BITS_32_TO_63) |
                  (unsigned long)((alpha << ALPHA_LINEAR_SHIFT)) |
                  ALPHA_LINEAR_ROUNDING;
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_a234_u_to_234a_p8_128bpp(uint32_t pixel,
                                                  uint64_t *out) {
  uint64_t p64 = (((uint64_t)pixel & PACKED_MASK_BITS_0_TO_7_AND_16_TO_23)
                  << PACKED_BYTE_4_SHIFT) |
                 (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15) << CHAR_BIT);
  uint8_t alpha = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);

  p64 = (premul_u_to_p8_64bpp(p64, alpha) & PACKED_MASK_BITS_8_TO_63) | alpha;
  out[0] = (p64 >> PACKED_BYTE_2_SHIFT) & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
  out[1] = p64 & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
}

SCALE_REPACK_ROW_DEF(1234,
                     32,
                     32,
                     UNASSOCIATED,
                     COMPRESSED,
                     2341,
                     128,
                     64,
                     PREMUL8,
                     COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_a234_u_to_234a_p8_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_a234_u_to_234a_pl_128bpp(uint32_t pixel,
                                                  uint64_t *out) {
  uint64_t p64 = pixel;
  uint8_t alpha = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);

  out[0] = ((p64 & PACKED_MASK_BITS_16_TO_23) << PACKED_BYTE_2_SHIFT) |
           ((p64 & PACKED_MASK_BITS_8_TO_15) >> CHAR_BIT);
  out[1] = ((p64 & UINT8_MAX) << PACKED_BYTE_4_SHIFT) | alpha;

  from_srgb_pixel_xxxa_128bpp(out);
  premul_ul_to_p8l_128bpp(out, alpha);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 2341, 128, 64, PREMUL8, LINEAR) {
  while (dest_row != dest_row_max) {
    unpack_pixel_a234_u_to_234a_pl_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_a234_u_to_234a_p16_128bpp(uint32_t pixel,
                                                   uint64_t *out) {
  uint64_t p64 = pixel;
  uint8_t alpha = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);

  out[0] = ((p64 & PACKED_MASK_BITS_16_TO_23) << PACKED_BYTE_2_SHIFT) |
           ((p64 & PACKED_MASK_BITS_8_TO_15) >> CHAR_BIT);
  out[1] = ((p64 & UINT8_MAX) << PACKED_BYTE_4_SHIFT);

  premul_u_to_p16_128bpp(out, alpha);
  out[1] |= (uint64_t)((((uint16_t)alpha) << CHAR_BIT) | alpha);
}

SCALE_REPACK_ROW_DEF(1234,
                     32,
                     32,
                     UNASSOCIATED,
                     COMPRESSED,
                     2341,
                     128,
                     64,
                     PREMUL16,
                     COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_a234_u_to_234a_p16_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_a234_u_to_234a_p16l_128bpp(uint32_t pixel,
                                                    uint64_t *out) {
  uint64_t p64 = pixel;
  uint8_t alpha = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);

  out[0] = ((p64 & PACKED_MASK_BITS_16_TO_23) << PACKED_BYTE_2_SHIFT) |
           ((p64 & PACKED_MASK_BITS_8_TO_15) >> CHAR_BIT);
  out[1] = ((p64 & UINT8_MAX) << PACKED_BYTE_4_SHIFT);

  from_srgb_pixel_xxxa_128bpp(out);
  out[0] *= alpha;
  out[1] *= alpha;

  out[1] = (out[1] & UINT64_C(0xffffffff00000000)) |
           ((uint64_t)alpha << CHAR_BIT) | alpha;
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 2341, 128, 64, PREMUL16, LINEAR) {
  while (dest_row != dest_row_max) {
    unpack_pixel_a234_u_to_234a_p16l_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_123a_u_to_123a_p8_128bpp(uint32_t pixel,
                                                  uint64_t *out) {
  uint64_t p64 = (((uint64_t)pixel & PACKED_MASK_BITS_8_TO_15_AND_24_TO_31)
                  << PACKED_BYTE_3_SHIFT) |
                 (pixel & PACKED_MASK_BITS_16_TO_23);
  uint8_t alpha = (uint8_t)(pixel);

  p64 = (premul_u_to_p8_64bpp(p64, alpha) & PACKED_MASK_BITS_8_TO_63) | alpha;
  out[0] = (p64 >> PACKED_BYTE_2_SHIFT) & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
  out[1] = p64 & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39;
}

SCALE_REPACK_ROW_DEF(1234,
                     32,
                     32,
                     UNASSOCIATED,
                     COMPRESSED,
                     1234,
                     128,
                     64,
                     PREMUL8,
                     COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_123a_u_to_123a_p8_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_123a_u_to_123a_pl_128bpp(uint32_t pixel,
                                                  uint64_t *out) {
  uint64_t p64 = pixel;
  uint8_t alpha = (uint8_t)(pixel);

  out[0] = ((p64 & PACKED_MASK_BITS_24_TO_31) << CHAR_BIT) |
           ((p64 & PACKED_MASK_BITS_16_TO_23) >> PACKED_BYTE_2_SHIFT);
  out[1] = ((p64 & PACKED_MASK_BITS_8_TO_15) << PACKED_BYTE_3_SHIFT) | alpha;

  from_srgb_pixel_xxxa_128bpp(out);
  premul_ul_to_p8l_128bpp(out, alpha);
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 1234, 128, 64, PREMUL8, LINEAR) {
  while (dest_row != dest_row_max) {
    unpack_pixel_123a_u_to_123a_pl_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_123a_u_to_123a_p16_128bpp(uint32_t pixel,
                                                   uint64_t *out) {
  uint64_t p64 = pixel;
  uint8_t alpha = (uint8_t)(pixel);

  out[0] = ((p64 & PACKED_MASK_BITS_24_TO_31) << CHAR_BIT) |
           ((p64 & PACKED_MASK_BITS_16_TO_23) >> PACKED_BYTE_2_SHIFT);
  out[1] = ((p64 & PACKED_MASK_BITS_8_TO_15) << PACKED_BYTE_3_SHIFT);

  premul_u_to_p16_128bpp(out, alpha);
  out[1] |= (uint64_t)((((uint16_t)alpha) << CHAR_BIT) | alpha);
}

SCALE_REPACK_ROW_DEF(1234,
                     32,
                     32,
                     UNASSOCIATED,
                     COMPRESSED,
                     1234,
                     128,
                     64,
                     PREMUL16,
                     COMPRESSED) {
  while (dest_row != dest_row_max) {
    unpack_pixel_123a_u_to_123a_p16_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

static void unpack_pixel_123a_u_to_123a_p16l_128bpp(uint32_t pixel,
                                                    uint64_t *out) {
  uint64_t p64 = pixel;
  uint8_t alpha = (uint8_t)(pixel);

  out[0] = ((p64 & PACKED_MASK_BITS_24_TO_31) << CHAR_BIT) |
           ((p64 & PACKED_MASK_BITS_16_TO_23) >> PACKED_BYTE_2_SHIFT);
  out[1] = ((p64 & PACKED_MASK_BITS_8_TO_15) << PACKED_BYTE_3_SHIFT);

  from_srgb_pixel_xxxa_128bpp(out);
  premul_ul_to_p16l_128bpp(out, alpha);

  out[1] = (out[1] & UINT64_C(0xffffffff00000000)) |
           ((uint64_t)alpha << CHAR_BIT) | alpha;
}

SCALE_REPACK_ROW_DEF(
    1234, 32, 32, UNASSOCIATED, COMPRESSED, 1234, 128, 64, PREMUL16, LINEAR) {
  while (dest_row != dest_row_max) {
    unpack_pixel_123a_u_to_123a_p16l_128bpp(*(src_row++), dest_row);
    dest_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

/* ---------------------- *
 * Repacking: 64 -> 24/32 *
 * ---------------------- */

static SCALE_INLINE uint32_t
pack_pixel_1234_p8_to_1324_p8_64bpp(uint64_t input) {
  return (uint32_t)(input | (input >> PACKED_BYTE_3_SHIFT));
}

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 132, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(*(src_row++));
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 132, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = (uint8_t)(*src_row);
    uint64_t temporary_pixel =
        (unpremul_p8_to_u_64bpp(*src_row, alpha) & PACKED_MASK_BITS_8_TO_63) |
        alpha;
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(temporary_pixel);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    src_row++;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 231, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(*(src_row++));
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 231, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = (uint8_t)(*src_row);
    uint64_t temporary_pixel =
        (unpremul_p8_to_u_64bpp(*src_row, alpha) & PACKED_MASK_BITS_8_TO_63) |
        alpha;
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(temporary_pixel);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_3_SHIFT);
    src_row++;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 324, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(*(src_row++));
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    *(dest_row++) = (uint8_t)(pixel);
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 324, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = (uint8_t)(*src_row >> PACKED_BYTE_3_SHIFT);
    uint64_t temporary_pixel =
        (unpremul_p8_to_u_64bpp(*src_row, alpha) & PACKED_MASK_BITS_8_TO_63) |
        alpha;
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(temporary_pixel);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    *(dest_row++) = (uint8_t)(pixel);
    src_row++;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 423, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(*(src_row++));
    *(dest_row++) = (uint8_t)(pixel);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 423, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = (uint8_t)(*src_row >> PACKED_BYTE_3_SHIFT);
    uint64_t temporary_pixel =
        (unpremul_p8_to_u_64bpp(*src_row, alpha) & PACKED_MASK_BITS_8_TO_63) |
        alpha;
    uint32_t pixel = pack_pixel_1234_p8_to_1324_p8_64bpp(temporary_pixel);
    *(dest_row++) = (uint8_t)(pixel);
    *(dest_row++) = (uint8_t)(pixel >> CHAR_BIT);
    *(dest_row++) = (uint8_t)(pixel >> PACKED_BYTE_2_SHIFT);
    src_row++;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 1324, 32, 32, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = pack_pixel_1234_p8_to_1324_p8_64bpp(*(src_row++));
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 64, 64, PREMUL8, COMPRESSED, 1324, 32, 32, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint8_t alpha = (uint8_t)(*src_row);
    uint64_t temporary_pixel =
        (unpremul_p8_to_u_64bpp(*src_row, alpha) & PACKED_MASK_BITS_8_TO_63) |
        alpha;
    *(dest_row++) = pack_pixel_1234_p8_to_1324_p8_64bpp(temporary_pixel);
    src_row++;
  }
}
SCALE_REPACK_ROW_DEF_END

#define DEF_REPACK_FROM_1234_64BPP_TO_32BPP(a, b, c, d)                        \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       64,                                                     \
                       64,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED,                                             \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      *(dest_row++) = PACK_FROM_1234_64BPP(*src_row, a, b, c, d);              \
      src_row++;                                                               \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END                                                     \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       64,                                                     \
                       64,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED,                                             \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       UNASSOCIATED,                                           \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      uint8_t alpha = (uint8_t)(*src_row);                                     \
      uint64_t unpacked =                                                      \
          (unpremul_p8_to_u_64bpp(*src_row, alpha) & 0xffffffffffffff00ULL) |  \
          alpha;                                                               \
      *(dest_row++) = PACK_FROM_1234_64BPP(unpacked, a, b, c, d);              \
      src_row++;                                                               \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END

DEF_REPACK_FROM_1234_64BPP_TO_32BPP(1, 4, 2, 3)
DEF_REPACK_FROM_1234_64BPP_TO_32BPP(2, 3, 1, 4)
DEF_REPACK_FROM_1234_64BPP_TO_32BPP(4, 1, 3, 2)
DEF_REPACK_FROM_1234_64BPP_TO_32BPP(4, 2, 3, 1)

/* ----------------------- *
 * Repacking: 128 -> 24/32 *
 * ----------------------- */

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, COMPRESSED, 123, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = (uint8_t)(*src_row >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(*(src_row++));
    *(dest_row++) = (uint8_t)(*(src_row++) >> PACKED_BYTE_4_SHIFT);
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, LINEAR, 123, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = get_alpha_from_linear_xxxa_128bpp(src_row);
    unpremul_p8l_to_ul_128bpp(src_row, temporary_pixel, alpha);
    to_srgb_pixel_xxxa_128bpp(src_row, temporary_pixel);
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, COMPRESSED, 123, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = (uint8_t)(src_row[1]);
    unpremul_p8_to_u_128bpp(src_row, temporary_pixel, alpha);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, LINEAR, 123, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = get_alpha_from_linear_xxxa_128bpp(src_row);
    unpremul_p8l_to_ul_128bpp(src_row, temporary_pixel, alpha);
    to_srgb_pixel_xxxa_128bpp(temporary_pixel, temporary_pixel);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL16, COMPRESSED, 123, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = (uint8_t)(src_row[1] >> CHAR_BIT);
    unpremul_p16_to_u_128bpp(src_row, temporary_pixel, alpha);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL16, LINEAR, 123, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = (uint8_t)(src_row[1] >> CHAR_BIT);
    unpremul_p16_to_u_128bpp(src_row, temporary_pixel, alpha);
    to_srgb_pixel_xxxa_128bpp(temporary_pixel, temporary_pixel);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, COMPRESSED, 321, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    *(dest_row++) = (uint8_t)(src_row[1] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(src_row[0]);
    *(dest_row++) = (uint8_t)(src_row[0] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, LINEAR, 321, 24, 8, PREMUL8, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = get_alpha_from_linear_xxxa_128bpp(src_row);
    unpremul_p8l_to_ul_128bpp(src_row, temporary_pixel, alpha);
    to_srgb_pixel_xxxa_128bpp(temporary_pixel, temporary_pixel);
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, COMPRESSED, 321, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = (uint8_t)(src_row[1]);
    unpremul_p8_to_u_128bpp(src_row, temporary_pixel, alpha);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL8, LINEAR, 321, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = get_alpha_from_linear_xxxa_128bpp(src_row);
    unpremul_p8l_to_ul_128bpp(src_row, temporary_pixel, alpha);
    to_srgb_pixel_xxxa_128bpp(temporary_pixel, temporary_pixel);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL16, COMPRESSED, 321, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = (uint8_t)(src_row[1] >> CHAR_BIT);
    unpremul_p16_to_u_128bpp(src_row, temporary_pixel, alpha);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

SCALE_REPACK_ROW_DEF(
    1234, 128, 64, PREMUL16, LINEAR, 321, 24, 8, UNASSOCIATED, COMPRESSED) {
  while (dest_row != dest_row_max) {
    uint64_t temporary_pixel[2];
    uint8_t alpha = (uint8_t)(src_row[1] >> CHAR_BIT);
    unpremul_p16_to_u_128bpp(src_row, temporary_pixel, alpha);
    to_srgb_pixel_xxxa_128bpp(temporary_pixel, temporary_pixel);
    temporary_pixel[1] =
        (temporary_pixel[1] & UINT64_C(0xffffffff00000000)) | alpha;
    *(dest_row++) = (uint8_t)(temporary_pixel[1] >> PACKED_BYTE_4_SHIFT);
    *(dest_row++) = (uint8_t)(temporary_pixel[0]);
    *(dest_row++) = (uint8_t)(temporary_pixel[0] >> PACKED_BYTE_4_SHIFT);
    src_row += 2;
  }
}
SCALE_REPACK_ROW_DEF_END

#define DEF_REPACK_FROM_1234_128BPP_TO_32BPP(a, b, c, d)                       \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       128,                                                    \
                       64,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED,                                             \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      *(dest_row++) = PACK_FROM_1234_128BPP(src_row, a, b, c, d);              \
      src_row += 2;                                                            \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END                                                     \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       128,                                                    \
                       64,                                                     \
                       PREMUL8,                                                \
                       LINEAR,                                                 \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      uint64_t unpacked[2];                                                    \
      uint8_t alpha = get_alpha_from_linear_xxxa_128bpp(src_row);              \
      to_srgb_pixel_xxxa_128bpp(src_row, unpacked);                            \
      unpacked[1] = (unpacked[1] & UINT64_C(0xffffffff00000000)) | alpha;      \
      *(dest_row++) = PACK_FROM_1234_128BPP(unpacked, a, b, c, d);             \
      src_row += 2;                                                            \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END                                                     \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       128,                                                    \
                       64,                                                     \
                       PREMUL8,                                                \
                       COMPRESSED,                                             \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       UNASSOCIATED,                                           \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      uint64_t unpacked[2];                                                    \
      uint8_t alpha = (uint8_t)(src_row[1]);                                   \
      unpremul_p8_to_u_128bpp(src_row, unpacked, alpha);                       \
      unpacked[1] = (unpacked[1] & UINT64_C(0xffffffff00000000)) | alpha;      \
      *(dest_row++) = PACK_FROM_1234_128BPP(unpacked, a, b, c, d);             \
      src_row += 2;                                                            \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END                                                     \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       128,                                                    \
                       64,                                                     \
                       PREMUL8,                                                \
                       LINEAR,                                                 \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       UNASSOCIATED,                                           \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      uint64_t unpacked[2];                                                    \
      uint8_t alpha = get_alpha_from_linear_xxxa_128bpp(src_row);              \
      unpremul_p8l_to_ul_128bpp(src_row, unpacked, alpha);                     \
      to_srgb_pixel_xxxa_128bpp(unpacked, unpacked);                           \
      unpacked[1] = (unpacked[1] & UINT64_C(0xffffffff00000000)) | alpha;      \
      *(dest_row++) = PACK_FROM_1234_128BPP(unpacked, a, b, c, d);             \
      src_row += 2;                                                            \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END                                                     \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       128,                                                    \
                       64,                                                     \
                       PREMUL16,                                               \
                       COMPRESSED,                                             \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       UNASSOCIATED,                                           \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      uint64_t unpacked[2];                                                    \
      uint8_t alpha = (uint8_t)(src_row[1] >> CHAR_BIT);                       \
      unpremul_p16_to_u_128bpp(src_row, unpacked, alpha);                      \
      unpacked[1] = (unpacked[1] & UINT64_C(0xffffffff00000000)) | alpha;      \
      *(dest_row++) = PACK_FROM_1234_128BPP(unpacked, a, b, c, d);             \
      src_row += 2;                                                            \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END                                                     \
  SCALE_REPACK_ROW_DEF(1234,                                                   \
                       128,                                                    \
                       64,                                                     \
                       PREMUL16,                                               \
                       LINEAR,                                                 \
                       a##b##c##d,                                             \
                       32,                                                     \
                       32,                                                     \
                       UNASSOCIATED,                                           \
                       COMPRESSED) {                                           \
    while (dest_row != dest_row_max) {                                         \
      uint64_t unpacked[2];                                                    \
      uint8_t alpha = (uint8_t)(src_row[1] >> CHAR_BIT);                       \
      unpremul_p16l_to_ul_128bpp(src_row, unpacked, alpha);                    \
      to_srgb_pixel_xxxa_128bpp(unpacked, unpacked);                           \
      unpacked[1] = (unpacked[1] & UINT64_C(0xffffffff00000000)) | alpha;      \
      *(dest_row++) = PACK_FROM_1234_128BPP(unpacked, a, b, c, d);             \
      src_row += 2;                                                            \
    }                                                                          \
  }                                                                            \
  SCALE_REPACK_ROW_DEF_END

DEF_REPACK_FROM_1234_128BPP_TO_32BPP(1, 2, 3, 4)
DEF_REPACK_FROM_1234_128BPP_TO_32BPP(3, 2, 1, 4)
DEF_REPACK_FROM_1234_128BPP_TO_32BPP(4, 1, 2, 3)
DEF_REPACK_FROM_1234_128BPP_TO_32BPP(4, 3, 2, 1)

/* -------------- *
 * Filter helpers *
 * -------------- */

static const char *src_row_ofs_to_pointer(const ScaleCtx *scale_ctx,
                                          uint32_t src_row_ofs) {
  return scale_ctx->src_pixels + (scale_ctx->src_rowstride * src_row_ofs);
}

static SCALE_INLINE uint64_t weight_pixel_64bpp(uint64_t pixel,
                                                uint16_t weight) {
  return ((pixel * weight) >> CHAR_BIT) &
         PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
}

/* p and out may be the same address */
static void
weight_pixel_128bpp(const uint64_t *pixel, uint64_t *out, uint16_t weight) {
  out[0] =
      ((pixel[0] * weight) >> CHAR_BIT) & PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  out[1] =
      ((pixel[1] * weight) >> CHAR_BIT) & PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
}

static void sum_parts_64bpp(const uint64_t *SCALE_RESTRICT *parts_in,
                            uint64_t *SCALE_RESTRICT accum,
                            uint32_t n) {
  const uint64_t *SCALE_RESTRICT parts = *parts_in;
  const uint64_t *pp_end = NULL;

  for (pp_end = parts + n; parts < pp_end; parts++) {
    *accum += *parts;
  }

  *parts_in = parts;
}

static void sum_parts_128bpp(const uint64_t *SCALE_RESTRICT *parts_in,
                             uint64_t *SCALE_RESTRICT accum,
                             uint32_t n) {
  const uint64_t *SCALE_RESTRICT parts = *parts_in;
  const uint64_t *pp_end = NULL;

  for (pp_end = parts + ((size_t)n * 2); parts < pp_end;) {
    accum[0] += *(parts++);
    accum[1] += *(parts++);
  }

  *parts_in = parts;
}

static uint64_t scale_64bpp(uint64_t accum, uint64_t multiplier) {
  uint64_t first_product = 0;
  uint64_t second_product = 0;

  first_product =
      ((accum & PACKED_MASK_BITS_0_TO_15_AND_32_TO_47) * multiplier +
       (SCALE_BOXES_MULTIPLIER / 2) +
       ((SCALE_BOXES_MULTIPLIER / 2) << PACKED_BYTE_4_SHIFT)) /
      SCALE_BOXES_MULTIPLIER;
  second_product = (((accum & PACKED_MASK_BITS_16_TO_31_AND_48_TO_63) >>
                     PACKED_BYTE_2_SHIFT) *
                        multiplier +
                    (SCALE_BOXES_MULTIPLIER / 2) +
                    ((SCALE_BOXES_MULTIPLIER / 2) << PACKED_BYTE_4_SHIFT)) /
                   SCALE_BOXES_MULTIPLIER;

  return (first_product & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39) |
         ((second_product & PACKED_MASK_BITS_0_TO_7_AND_32_TO_39)
          << PACKED_BYTE_2_SHIFT);
}

typedef struct {
  uint64_t accumulator;
  uint64_t multiplier;
} ScaleBoxScale;

static uint64_t scale_128bpp_half(ScaleBoxScale scale) {
  uint64_t first_product = 0;
  uint64_t second_product = 0;

  first_product = scale.accumulator & PACKED_MASK_BITS_0_TO_31_WIDE;
  first_product =
      (first_product * scale.multiplier + SCALE_BOXES_MULTIPLIER / 2) /
      SCALE_BOXES_MULTIPLIER;

  second_product =
      (scale.accumulator & UINT64_C(0xffffffff00000000)) >> PACKED_BYTE_4_SHIFT;
  second_product =
      (second_product * scale.multiplier + SCALE_BOXES_MULTIPLIER / 2) /
      SCALE_BOXES_MULTIPLIER;

  return first_product | (second_product << PACKED_BYTE_4_SHIFT);
}

static void scale_and_store_128bpp(const uint64_t *SCALE_RESTRICT accum,
                                   uint64_t multiplier,
                                   uint64_t *SCALE_RESTRICT *dest_row_parts) {
  *(*dest_row_parts)++ = scale_128bpp_half(
      (ScaleBoxScale){.accumulator = accum[0], .multiplier = multiplier});
  *(*dest_row_parts)++ = scale_128bpp_half(
      (ScaleBoxScale){.accumulator = accum[1], .multiplier = multiplier});
}

static void add_parts(const uint64_t *SCALE_RESTRICT parts_in,
                      uint64_t *SCALE_RESTRICT parts_acc_out,
                      uint32_t n) {
  const uint64_t *parts_in_max = parts_in + n;

  while (parts_in < parts_in_max) {
    *(parts_acc_out++) += *(parts_in++);
  }
}

static void copy_weighted_parts_64bpp(const uint64_t *SCALE_RESTRICT parts_in,
                                      uint64_t *SCALE_RESTRICT parts_acc_out,
                                      ScaleWeightedSpan span) {
  const uint64_t *parts_in_max = parts_in + span.length;

  while (parts_in < parts_in_max) {
    *(parts_acc_out++) = weight_pixel_64bpp(*(parts_in++), span.weight);
  }
}

static void copy_weighted_parts_128bpp(const uint64_t *SCALE_RESTRICT parts_in,
                                       uint64_t *SCALE_RESTRICT parts_acc_out,
                                       ScaleWeightedSpan span) {
  const uint64_t *parts_in_max = parts_in + ((size_t)span.length * 2);

  while (parts_in < parts_in_max) {
    weight_pixel_128bpp(parts_in, parts_acc_out, span.weight);
    parts_in += 2;
    parts_acc_out += 2;
  }
}

static void add_weighted_parts_64bpp(const uint64_t *SCALE_RESTRICT parts_in,
                                     uint64_t *SCALE_RESTRICT parts_acc_out,
                                     ScaleWeightedSpan span) {
  const uint64_t *parts_in_max = parts_in + span.length;

  while (parts_in < parts_in_max) {
    *(parts_acc_out++) += weight_pixel_64bpp(*(parts_in++), span.weight);
  }
}

static void add_weighted_parts_128bpp(const uint64_t *SCALE_RESTRICT parts_in,
                                      uint64_t *SCALE_RESTRICT parts_acc_out,
                                      ScaleWeightedSpan span) {
  const uint64_t *parts_in_max = parts_in + ((size_t)span.length * 2);

  while (parts_in < parts_in_max) {
    uint64_t temporary_pixel[2];

    weight_pixel_128bpp(parts_in, temporary_pixel, span.weight);
    parts_acc_out[0] += temporary_pixel[0];
    parts_acc_out[1] += temporary_pixel[1];
    parts_in += 2;
    parts_acc_out += 2;
  }
}

static void apply_subpixel_opacity_64bpp(uint64_t *SCALE_RESTRICT u64_inout,
                                         uint16_t opacity) {
  *u64_inout = ((*u64_inout * opacity) >> SCALE_SUBPIXEL_SHIFT) &
               PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
}

static void
apply_subpixel_opacity_128bpp_half(uint64_t *SCALE_RESTRICT u64_inout,
                                   uint16_t opacity) {
  *u64_inout = ((*u64_inout * opacity) >> SCALE_SUBPIXEL_SHIFT) &
               PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
}

static void apply_subpixel_opacity_128bpp(uint64_t *u64_inout,
                                          uint16_t opacity) {
  apply_subpixel_opacity_128bpp_half(u64_inout, opacity);
  apply_subpixel_opacity_128bpp_half(u64_inout + 1, opacity);
}

static void
apply_subpixel_opacity_row_copy_64bpp(uint64_t *SCALE_RESTRICT u64_in,
                                      uint64_t *SCALE_RESTRICT u64_out,
                                      ScaleWeightedSpan span) {
  uint64_t *u64_out_max = u64_out + span.length;

  while (u64_out != u64_out_max) {
    *u64_out = *u64_in++;
    apply_subpixel_opacity_64bpp(u64_out, span.weight);
    u64_out++;
  }
}

static void
apply_subpixel_opacity_row_copy_128bpp(const uint64_t *SCALE_RESTRICT u64_in,
                                       uint64_t *SCALE_RESTRICT u64_out,
                                       ScaleWeightedSpan span) {
  uint64_t *u64_out_max = u64_out + ((ptrdiff_t)span.length * 2);

  while (u64_out != u64_out_max) {
    u64_out[0] = u64_in[0];
    u64_out[1] = u64_in[1];
    apply_subpixel_opacity_128bpp_half(u64_out, span.weight);
    apply_subpixel_opacity_128bpp_half(u64_out + 1, span.weight);
    u64_in += 2;
    u64_out += 2;
  }
}

static void apply_horiz_edge_opacity(const ScaleCtx *scale_ctx,
                                     uint64_t *row_parts) {
  if (scale_ctx->storage_type == SCALE_STORAGE_64BPP) {
    apply_subpixel_opacity_64bpp(&row_parts[0], scale_ctx->hdim.first_opacity);
    apply_subpixel_opacity_64bpp(
        &row_parts[scale_ctx->hdim.placement_size_px - 1],
        scale_ctx->hdim.last_opacity);
  } else {
    apply_subpixel_opacity_128bpp(&row_parts[0], scale_ctx->hdim.first_opacity);
    apply_subpixel_opacity_128bpp(
        &row_parts[((size_t)scale_ctx->hdim.placement_size_px - 1) * 2],
        scale_ctx->hdim.last_opacity);
  }
}

/* ------------------ *
 * Horizontal scaling *
 * ------------------ */

#define DEF_INTERP_HORIZONTAL_BILINEAR(n_halvings)                             \
  static void interp_horizontal_bilinear_##n_halvings##h_64bpp(                \
      const ScaleCtx *scale_ctx,                                               \
      const uint64_t *SCALE_RESTRICT src_row_parts,                            \
      uint64_t *SCALE_RESTRICT dest_row_parts) {                               \
    const uint16_t *SCALE_RESTRICT precalc_x = scale_ctx->hdim.precalc;        \
    uint64_t *dest_row_parts_max =                                             \
        dest_row_parts + scale_ctx->hdim.placement_size_px;                    \
                                                                               \
    do {                                                                       \
      uint64_t accum = 0;                                                      \
                                                                               \
      for (unsigned int sample_index = 0; sample_index < (1U << (n_halvings)); \
           sample_index++) {                                                   \
        uint64_t pixel_ofs = *(precalc_x++);                                   \
        uint64_t weight = *(precalc_x++);                                      \
                                                                               \
        uint64_t left = src_row_parts[pixel_ofs];                              \
        uint64_t right = src_row_parts[pixel_ofs + 1];                         \
                                                                               \
        accum +=                                                               \
            ((((left - right) * weight) >> CHAR_BIT) + right) &                \
            PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;    \
      }                                                                        \
      *(dest_row_parts++) =                                                    \
          ((accum) >> (n_halvings)) &                                          \
          PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;      \
    } while (dest_row_parts != dest_row_parts_max);                            \
  }                                                                            \
                                                                               \
  static void interp_horizontal_bilinear_##n_halvings##h_128bpp(               \
      const ScaleCtx *scale_ctx,                                               \
      const uint64_t *SCALE_RESTRICT src_row_parts,                            \
      uint64_t *SCALE_RESTRICT dest_row_parts) {                               \
    const uint16_t *SCALE_RESTRICT precalc_x = scale_ctx->hdim.precalc;        \
    uint64_t *dest_row_parts_max =                                             \
        dest_row_parts + ((size_t)scale_ctx->hdim.placement_size_px * 2U);     \
                                                                               \
    do {                                                                       \
      uint64_t accum[2] = {0};                                                 \
                                                                               \
      for (unsigned int sample_index = 0; sample_index < (1U << (n_halvings)); \
           sample_index++) {                                                   \
        uint32_t pixel_ofs = *(precalc_x++) * 2;                               \
        uint64_t weight = *(precalc_x++);                                      \
                                                                               \
        uint64_t left = src_row_parts[pixel_ofs];                              \
        uint64_t right = src_row_parts[pixel_ofs + 2];                         \
                                                                               \
        accum[0] += ((((left - right) * weight) >> CHAR_BIT) + right) &        \
                    PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;                     \
                                                                               \
        left = src_row_parts[pixel_ofs + 1];                                   \
        right = src_row_parts[pixel_ofs + 3];                                  \
                                                                               \
        accum[1] += ((((left - right) * weight) >> CHAR_BIT) + right) &        \
                    PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;                     \
      }                                                                        \
      *(dest_row_parts++) = ((accum[0]) >> (n_halvings)) &                     \
                            PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;             \
      *(dest_row_parts++) = ((accum[1]) >> (n_halvings)) &                     \
                            PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;             \
    } while (dest_row_parts != dest_row_parts_max);                            \
  }

static void interp_horizontal_bilinear_0h_64bpp(
    const ScaleCtx *scale_ctx,
    const uint64_t *SCALE_RESTRICT src_row_parts,
    uint64_t *SCALE_RESTRICT dest_row_parts) {
  const uint16_t *SCALE_RESTRICT precalc_x = scale_ctx->hdim.precalc;
  uint64_t *SCALE_RESTRICT dest_row_parts_max =
      dest_row_parts + scale_ctx->hdim.placement_size_px;
  uint64_t first_pixel = 0;
  uint64_t second_pixel = 0;
  uint64_t fraction = 0;

  do {
    uint32_t pixel_ofs = *(precalc_x++);
    fraction = *(precalc_x++);

    first_pixel = src_row_parts[pixel_ofs];
    second_pixel = src_row_parts[pixel_ofs + 1];

    *(dest_row_parts++) =
        ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
         second_pixel) &
        PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
  } while (dest_row_parts != dest_row_parts_max);
}

static void interp_horizontal_bilinear_0h_128bpp(
    const ScaleCtx *scale_ctx,
    const uint64_t *SCALE_RESTRICT src_row_parts,
    uint64_t *SCALE_RESTRICT dest_row_parts) {
  const uint16_t *SCALE_RESTRICT precalc_x = scale_ctx->hdim.precalc;
  uint64_t *SCALE_RESTRICT dest_row_parts_max =
      dest_row_parts + ((size_t)scale_ctx->hdim.placement_size_px * 2);
  uint64_t first_pixel = 0;
  uint64_t second_pixel = 0;
  uint64_t fraction = 0;

  do {
    uint32_t pixel_ofs = *(precalc_x++) * 2;
    fraction = *(precalc_x++);

    first_pixel = src_row_parts[pixel_ofs];
    second_pixel = src_row_parts[pixel_ofs + 2];

    *(dest_row_parts++) =
        ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
         second_pixel) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;

    first_pixel = src_row_parts[pixel_ofs + 1];
    second_pixel = src_row_parts[pixel_ofs + 3];

    *(dest_row_parts++) =
        ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
         second_pixel) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  } while (dest_row_parts != dest_row_parts_max);
}

DEF_INTERP_HORIZONTAL_BILINEAR(1)
DEF_INTERP_HORIZONTAL_BILINEAR(2)
DEF_INTERP_HORIZONTAL_BILINEAR(3)
DEF_INTERP_HORIZONTAL_BILINEAR(4)
DEF_INTERP_HORIZONTAL_BILINEAR(5)
DEF_INTERP_HORIZONTAL_BILINEAR(6)

typedef struct {
  uint32_t first;
  uint32_t last;
  uint32_t leading;
  uint32_t trailing;
  uint32_t middle_count;
} ScaleBoxSample;

static ScaleBoxSample unpack_box_precalc(const ScaleDim *dim,
                                         uint32_t precalc) {
  uint32_t end = precalc + dim->span_step;
  uint32_t first = precalc / SCALE_SUBPIXEL_MUL;
  uint32_t last = end / SCALE_SUBPIXEL_MUL;
  return (ScaleBoxSample){.first = first,
                          .last = last,
                          .leading = SCALE_SUBPIXEL_MUL -
                                     (precalc % SCALE_SUBPIXEL_MUL),
                          .trailing = end % SCALE_SUBPIXEL_MUL,
                          .middle_count = last - first - 1U};
}

static void
interp_horizontal_boxes_64bpp(const ScaleCtx *scale_ctx,
                              const uint64_t *src_row_parts,
                              uint64_t *SCALE_RESTRICT dest_row_parts) {
  const uint64_t *SCALE_RESTRICT parts = NULL;
  const uint32_t *precalc_x = scale_ctx->hdim.precalc;
  uint64_t *dest_row_parts_max =
      dest_row_parts + scale_ctx->hdim.placement_size_px;
  uint64_t accum = 0;

  while (dest_row_parts < dest_row_parts_max) {

    ScaleBoxSample sample =
        unpack_box_precalc(&scale_ctx->hdim, *(precalc_x++));

    parts = src_row_parts + sample.first;

    accum = weight_pixel_64bpp(*(parts++), (uint16_t)(sample.leading));
    sum_parts_64bpp(&parts, &accum, sample.middle_count);
    accum += weight_pixel_64bpp(*parts, (uint16_t)(sample.trailing));

    *(dest_row_parts++) = scale_64bpp(accum, scale_ctx->hdim.span_mul);
  }
}

static void
interp_horizontal_boxes_128bpp(const ScaleCtx *scale_ctx,
                               const uint64_t *src_row_parts,
                               uint64_t *SCALE_RESTRICT dest_row_parts) {
  const uint64_t *SCALE_RESTRICT parts = NULL;
  const uint32_t *precalc_x = scale_ctx->hdim.precalc;
  uint64_t *dest_row_parts_max =
      dest_row_parts + ((size_t)scale_ctx->hdim.placement_size_px * 2);
  uint64_t accum[2];

  while (dest_row_parts < dest_row_parts_max) {
    uint64_t temporary_pixel[2];

    ScaleBoxSample sample =
        unpack_box_precalc(&scale_ctx->hdim, *(precalc_x++));

    parts = src_row_parts + ((size_t)sample.first * 2);

    weight_pixel_128bpp(parts, accum, (uint16_t)(sample.leading));
    parts += 2;

    sum_parts_128bpp(&parts, accum, sample.middle_count);

    weight_pixel_128bpp(parts, temporary_pixel, (uint16_t)(sample.trailing));
    accum[0] += temporary_pixel[0];
    accum[1] += temporary_pixel[1];

    scale_and_store_128bpp(accum, scale_ctx->hdim.span_mul, &dest_row_parts);
  }
}

static void
interp_horizontal_one_64bpp(const ScaleCtx *scale_ctx,
                            const uint64_t *SCALE_RESTRICT src_row_parts,
                            uint64_t *SCALE_RESTRICT dest_row_parts) {
  uint64_t *dest_row_parts_max =
      dest_row_parts + scale_ctx->hdim.placement_size_px;
  uint64_t part = 0;

  part = *src_row_parts;
  while (dest_row_parts != dest_row_parts_max) {
    *(dest_row_parts++) = part;
  }
}

static void
interp_horizontal_one_128bpp(const ScaleCtx *scale_ctx,
                             const uint64_t *SCALE_RESTRICT src_row_parts,
                             uint64_t *SCALE_RESTRICT dest_row_parts) {
  uint64_t *dest_row_parts_max =
      dest_row_parts + ((size_t)scale_ctx->hdim.placement_size_px * 2);

  while (dest_row_parts != dest_row_parts_max) {
    *(dest_row_parts++) = src_row_parts[0];
    *(dest_row_parts++) = src_row_parts[1];
  }
}

static void
interp_horizontal_copy_64bpp(const ScaleCtx *scale_ctx,
                             const uint64_t *SCALE_RESTRICT src_row_parts,
                             uint64_t *SCALE_RESTRICT dest_row_parts) {

  memcpy(dest_row_parts,
         src_row_parts,
         scale_ctx->hdim.placement_size_px * sizeof(uint64_t));
}

static void
interp_horizontal_copy_128bpp(const ScaleCtx *scale_ctx,
                              const uint64_t *SCALE_RESTRICT src_row_parts,
                              uint64_t *SCALE_RESTRICT dest_row_parts) {

  memcpy(dest_row_parts,
         src_row_parts,
         (unsigned long)scale_ctx->hdim.placement_size_px * 2 *
             sizeof(uint64_t));
}

static void scale_horizontal(const ScaleCtx *scale_ctx,
                             ScaleLocalCtx *local_ctx,
                             const char *src_row,
                             uint64_t *dest_row_parts) {
  uint64_t *SCALE_RESTRICT src_row_unpacked = NULL;

  src_row_unpacked = local_ctx->parts_row[3];

  if ((((uintptr_t)src_row) & 3) &&
      scale_ctx->src_pixel_type != SCALE_PIXEL_RGB8 &&
      scale_ctx->src_pixel_type != SCALE_PIXEL_BGR8) {
    /* 32-bit unpackers need 32-bit alignment */
    memcpy(local_ctx->src_aligned,
           src_row,
           scale_ctx->hdim.src_size_px * sizeof(uint32_t));
    src_row = (const char *)local_ctx->src_aligned;
  }

  scale_ctx->src_unpack_row_func(
      (ScaleRepackRow){.source = src_row,
                       .destination = src_row_unpacked,
                       .pixels = scale_ctx->hdim.src_size_px});
  scale_ctx->hfilter_func(scale_ctx, src_row_unpacked, dest_row_parts);

  apply_horiz_edge_opacity(scale_ctx, dest_row_parts);
}

/* ---------------- *
 * Vertical scaling *
 * ---------------- */

static void update_local_ctx_bilinear(const ScaleCtx *scale_ctx,
                                      ScaleLocalCtx *local_ctx,
                                      uint32_t dest_row_index) {
  uint16_t *precalc_y = scale_ctx->vdim.precalc;
  uint32_t new_src_ofs = precalc_y[(size_t)dest_row_index * 2];

  if (new_src_ofs == local_ctx->src_ofs) {
    return;
  }

  if (new_src_ofs == local_ctx->src_ofs + 1) {
    uint64_t *previous_row = local_ctx->parts_row[0];
    local_ctx->parts_row[0] = local_ctx->parts_row[1];
    local_ctx->parts_row[1] = previous_row;

    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, new_src_ofs + 1),
                     local_ctx->parts_row[1]);
  } else {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, new_src_ofs),
                     local_ctx->parts_row[0]);
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, new_src_ofs + 1),
                     local_ctx->parts_row[1]);
  }

  local_ctx->src_ofs = new_src_ofs;
}

static void
interp_vertical_bilinear_store_64bpp(uint64_t fraction,
                                     ScaleBilinearSamples samples,
                                     uint64_t *SCALE_RESTRICT dest_parts,
                                     uint32_t width) {
  uint64_t *parts_dest_last = dest_parts + width;

  do {
    uint64_t first_pixel = 0;
    uint64_t second_pixel = 0;

    first_pixel = *(samples.top++);
    second_pixel = *(samples.bottom++);

    *(dest_parts++) =
        ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
         second_pixel) &
        PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
  } while (dest_parts != parts_dest_last);
}

static void interp_vertical_bilinear_store_with_opacity_64bpp(
    uint64_t fraction,
    ScaleBilinearSamples samples,
    uint64_t *SCALE_RESTRICT dest_parts,
    ScaleWeightedSpan span) {
  uint64_t *parts_dest_last = dest_parts + span.length;

  do {
    uint64_t first_pixel = 0;
    uint64_t second_pixel = 0;

    first_pixel = *(samples.top++);
    second_pixel = *(samples.bottom++);

    *dest_parts =
        ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
         second_pixel) &
        PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
    apply_subpixel_opacity_64bpp(dest_parts, span.weight);
    dest_parts++;
  } while (dest_parts != parts_dest_last);
}

static void
interp_vertical_bilinear_add_64bpp(uint64_t fraction,
                                   ScaleBilinearSamples samples,
                                   uint64_t *SCALE_RESTRICT accum_out,
                                   uint32_t width) {
  uint64_t *accum_dest_last = accum_out + width;

  do {
    uint64_t first_pixel = 0;
    uint64_t second_pixel = 0;

    first_pixel = *(samples.top++);
    second_pixel = *(samples.bottom++);

    *(accum_out++) +=
        ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
         second_pixel) &
        PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
  } while (accum_out != accum_dest_last);
}

static void
interp_vertical_bilinear_store_128bpp(uint64_t fraction,
                                      ScaleBilinearSamples samples,
                                      uint64_t *SCALE_RESTRICT dest_parts,
                                      uint32_t width) {
  uint64_t *parts_dest_last = dest_parts + width;

  do {
    uint64_t first_pixel = 0;
    uint64_t second_pixel = 0;

    first_pixel = *(samples.top++);
    second_pixel = *(samples.bottom++);

    *(dest_parts++) = ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
                       second_pixel) &
                      PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  } while (dest_parts != parts_dest_last);
}

static void interp_vertical_bilinear_store_with_opacity_128bpp(
    uint64_t fraction,
    ScaleBilinearSamples samples,
    uint64_t *SCALE_RESTRICT dest_parts,
    ScaleWeightedSpan span) {
  uint64_t *parts_dest_last = dest_parts + span.length;

  do {
    uint64_t first_pixel = 0;
    uint64_t second_pixel = 0;

    first_pixel = *(samples.top++);
    second_pixel = *(samples.bottom++);

    *dest_parts = ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
                   second_pixel) &
                  PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
    apply_subpixel_opacity_128bpp_half(dest_parts, span.weight);
    dest_parts++;
  } while (dest_parts != parts_dest_last);
}

static void
interp_vertical_bilinear_add_128bpp(uint64_t fraction,
                                    ScaleBilinearSamples samples,
                                    uint64_t *SCALE_RESTRICT accum_out,
                                    uint32_t width) {
  uint64_t *accum_dest_last = accum_out + width;

  do {
    uint64_t first_pixel = 0;
    uint64_t second_pixel = 0;

    first_pixel = *(samples.top++);
    second_pixel = *(samples.bottom++);

    *(accum_out++) += ((((first_pixel - second_pixel) * fraction) >> CHAR_BIT) +
                       second_pixel) &
                      PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  } while (accum_out != accum_dest_last);
}

#define DEF_INTERP_VERTICAL_BILINEAR_FINAL(n_halvings)                         \
  static void interp_vertical_bilinear_final_##n_halvings##h_64bpp(            \
      uint64_t weight,                                                         \
      ScaleBilinearSamples samples,                                            \
      uint64_t *SCALE_RESTRICT accum_inout,                                    \
      uint32_t width) {                                                        \
    uint64_t *accum_inout_last = accum_inout + width;                          \
                                                                               \
    do {                                                                       \
      uint64_t pixel = *(samples.top++);                                       \
      uint64_t bottom = *(samples.bottom++);                                   \
                                                                               \
      pixel = ((((pixel - bottom) * weight) >> CHAR_BIT) + bottom) &           \
              PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;  \
      pixel = ((pixel + *accum_inout) >> (n_halvings)) &                       \
              PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;  \
                                                                               \
      *(accum_inout++) = pixel;                                                \
    } while (accum_inout != accum_inout_last);                                 \
  }                                                                            \
                                                                               \
  static void                                                                  \
  interp_vertical_bilinear_final_##n_halvings##h_with_opacity_64bpp(           \
      uint64_t weight,                                                         \
      ScaleBilinearSamples samples,                                            \
      uint64_t *SCALE_RESTRICT accum_inout,                                    \
      ScaleWeightedSpan span) {                                                \
    uint64_t *accum_inout_last = accum_inout + span.length;                    \
                                                                               \
    do {                                                                       \
      uint64_t pixel = *(samples.top++);                                       \
      uint64_t bottom = *(samples.bottom++);                                   \
                                                                               \
      pixel = ((((pixel - bottom) * weight) >> CHAR_BIT) + bottom) &           \
              PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;  \
      pixel = ((pixel + *accum_inout) >> (n_halvings)) &                       \
              PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;  \
                                                                               \
      apply_subpixel_opacity_64bpp(&pixel, span.weight);                       \
      *(accum_inout++) = pixel;                                                \
    } while (accum_inout != accum_inout_last);                                 \
  }                                                                            \
                                                                               \
  static void interp_vertical_bilinear_final_##n_halvings##h_128bpp(           \
      uint64_t weight,                                                         \
      ScaleBilinearSamples samples,                                            \
      uint64_t *SCALE_RESTRICT accum_inout,                                    \
      uint32_t width) {                                                        \
    uint64_t *accum_inout_last = accum_inout + width;                          \
                                                                               \
    do {                                                                       \
      uint64_t pixel = *(samples.top++);                                       \
      uint64_t bottom = *(samples.bottom++);                                   \
                                                                               \
      pixel = ((((pixel - bottom) * weight) >> CHAR_BIT) + bottom) &           \
              PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;                           \
      pixel = ((pixel + *accum_inout) >> (n_halvings)) &                       \
              PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;                           \
                                                                               \
      *(accum_inout++) = pixel;                                                \
    } while (accum_inout != accum_inout_last);                                 \
  }                                                                            \
                                                                               \
  static void                                                                  \
  interp_vertical_bilinear_final_##n_halvings##h_with_opacity_128bpp(          \
      uint64_t weight,                                                         \
      ScaleBilinearSamples samples,                                            \
      uint64_t *SCALE_RESTRICT accum_inout,                                    \
      ScaleWeightedSpan span) {                                                \
    uint64_t *accum_inout_last = accum_inout + span.length;                    \
                                                                               \
    do {                                                                       \
      uint64_t pixel = *(samples.top++);                                       \
      uint64_t bottom = *(samples.bottom++);                                   \
                                                                               \
      pixel = ((((pixel - bottom) * weight) >> CHAR_BIT) + bottom) &           \
              PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;                           \
      pixel = ((pixel + *accum_inout) >> (n_halvings)) &                       \
              PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;                           \
                                                                               \
      apply_subpixel_opacity_128bpp_half(&pixel, span.weight);                 \
      *(accum_inout++) = pixel;                                                \
    } while (accum_inout != accum_inout_last);                                 \
  }

#define DEF_SCALE_DEST_ROW_BILINEAR(n_halvings)                                \
  static int scale_dest_row_bilinear_##n_halvings##h_64bpp(                    \
      const ScaleCtx *scale_ctx,                                               \
      ScaleLocalCtx *local_ctx,                                                \
      uint32_t dest_row_index) {                                               \
    uint16_t *precalc_y = scale_ctx->vdim.precalc;                             \
    uint32_t bilin_index = dest_row_index << (n_halvings);                     \
                                                                               \
    update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);              \
    interp_vertical_bilinear_store_64bpp(                                      \
        precalc_y[(bilin_index * 2U) + 1U],                                    \
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],                 \
                               .bottom = local_ctx->parts_row[1]},             \
        local_ctx->parts_row[2],                                               \
        scale_ctx->hdim.placement_size_px);                                    \
    bilin_index++;                                                             \
                                                                               \
    for (unsigned int sample_index = 0;                                        \
         sample_index < (1U << (n_halvings)) - 2;                              \
         sample_index++) {                                                     \
      update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);            \
      interp_vertical_bilinear_add_64bpp(                                      \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          scale_ctx->hdim.placement_size_px);                                  \
      bilin_index++;                                                           \
    }                                                                          \
                                                                               \
    update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);              \
                                                                               \
    if (dest_row_index == 0 &&                                                 \
        scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL)                    \
      interp_vertical_bilinear_final_##n_halvings##h_with_opacity_64bpp(       \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,     \
                              .weight = scale_ctx->vdim.first_opacity});       \
    else if (dest_row_index == (scale_ctx->vdim.placement_size_px - 1) &&      \
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL)                \
      interp_vertical_bilinear_final_##n_halvings##h_with_opacity_64bpp(       \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,     \
                              .weight = scale_ctx->vdim.last_opacity});        \
    else                                                                       \
      interp_vertical_bilinear_final_##n_halvings##h_64bpp(                    \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          scale_ctx->hdim.placement_size_px);                                  \
                                                                               \
    return 2;                                                                  \
  }                                                                            \
                                                                               \
  static int scale_dest_row_bilinear_##n_halvings##h_128bpp(                   \
      const ScaleCtx *scale_ctx,                                               \
      ScaleLocalCtx *local_ctx,                                                \
      uint32_t dest_row_index) {                                               \
    uint16_t *precalc_y = scale_ctx->vdim.precalc;                             \
    uint32_t bilin_index = dest_row_index << (n_halvings);                     \
                                                                               \
    update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);              \
    interp_vertical_bilinear_store_128bpp(                                     \
        precalc_y[(bilin_index * 2U) + 1U],                                    \
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],                 \
                               .bottom = local_ctx->parts_row[1]},             \
        local_ctx->parts_row[2],                                               \
        scale_ctx->hdim.placement_size_px * 2);                                \
    bilin_index++;                                                             \
                                                                               \
    for (unsigned int sample_index = 0;                                        \
         sample_index < (1U << (n_halvings)) - 2;                              \
         sample_index++) {                                                     \
      update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);            \
      interp_vertical_bilinear_add_128bpp(                                     \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          scale_ctx->hdim.placement_size_px * 2);                              \
      bilin_index++;                                                           \
    }                                                                          \
                                                                               \
    update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);              \
                                                                               \
    if (dest_row_index == 0 &&                                                 \
        scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL)                    \
      interp_vertical_bilinear_final_##n_halvings##h_with_opacity_128bpp(      \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px * 2, \
                              .weight = scale_ctx->vdim.first_opacity});       \
    else if (dest_row_index == (scale_ctx->vdim.placement_size_px - 1) &&      \
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL)                \
      interp_vertical_bilinear_final_##n_halvings##h_with_opacity_128bpp(      \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px * 2, \
                              .weight = scale_ctx->vdim.last_opacity});        \
    else                                                                       \
      interp_vertical_bilinear_final_##n_halvings##h_128bpp(                   \
          precalc_y[(bilin_index * 2U) + 1U],                                  \
          (ScaleBilinearSamples){.top = local_ctx->parts_row[0],               \
                                 .bottom = local_ctx->parts_row[1]},           \
          local_ctx->parts_row[2],                                             \
          scale_ctx->hdim.placement_size_px * 2);                              \
                                                                               \
    return 2;                                                                  \
  }

static int scale_dest_row_bilinear_0h_64bpp(const ScaleCtx *scale_ctx,
                                            ScaleLocalCtx *local_ctx,
                                            uint32_t dest_row_index) {
  uint16_t *precalc_y = scale_ctx->vdim.precalc;

  update_local_ctx_bilinear(scale_ctx, local_ctx, dest_row_index);

  if (dest_row_index == 0 &&
      scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_store_with_opacity_64bpp(
        precalc_y[(dest_row_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (dest_row_index == (scale_ctx->vdim.placement_size_px - 1) &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_store_with_opacity_64bpp(
        precalc_y[(dest_row_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    interp_vertical_bilinear_store_64bpp(
        precalc_y[(dest_row_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        scale_ctx->hdim.placement_size_px);
  }

  return 2;
}

static int scale_dest_row_bilinear_0h_128bpp(const ScaleCtx *scale_ctx,
                                             ScaleLocalCtx *local_ctx,
                                             uint32_t dest_row_index) {
  uint16_t *precalc_y = scale_ctx->vdim.precalc;

  update_local_ctx_bilinear(scale_ctx, local_ctx, dest_row_index);

  if (dest_row_index == 0 &&
      scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_store_with_opacity_128bpp(
        precalc_y[(dest_row_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px * 2,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (dest_row_index == (scale_ctx->vdim.placement_size_px - 1) &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_store_with_opacity_128bpp(
        precalc_y[(dest_row_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px * 2,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    interp_vertical_bilinear_store_128bpp(
        precalc_y[(dest_row_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        scale_ctx->hdim.placement_size_px * 2);
  }

  return 2;
}

DEF_INTERP_VERTICAL_BILINEAR_FINAL(1)

static int scale_dest_row_bilinear_1h_64bpp(const ScaleCtx *scale_ctx,
                                            ScaleLocalCtx *local_ctx,
                                            uint32_t dest_row_index) {
  uint16_t *precalc_y = scale_ctx->vdim.precalc;
  uint32_t bilin_index = dest_row_index << 1;

  update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);
  interp_vertical_bilinear_store_64bpp(
      precalc_y[(bilin_index * 2) + 1],
      (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                             .bottom = local_ctx->parts_row[1]},
      local_ctx->parts_row[2],
      scale_ctx->hdim.placement_size_px);
  bilin_index++;
  update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);

  if (dest_row_index == 0 &&
      scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_final_1h_with_opacity_64bpp(
        precalc_y[(bilin_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (dest_row_index == (scale_ctx->vdim.placement_size_px - 1) &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_final_1h_with_opacity_64bpp(
        precalc_y[(bilin_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    interp_vertical_bilinear_final_1h_64bpp(
        precalc_y[(bilin_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        scale_ctx->hdim.placement_size_px);
  }

  return 2;
}

static int scale_dest_row_bilinear_1h_128bpp(const ScaleCtx *scale_ctx,
                                             ScaleLocalCtx *local_ctx,
                                             uint32_t dest_row_index) {
  uint16_t *precalc_y = scale_ctx->vdim.precalc;
  uint32_t bilin_index = dest_row_index << 1;

  update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);
  interp_vertical_bilinear_store_128bpp(
      precalc_y[(bilin_index * 2) + 1],
      (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                             .bottom = local_ctx->parts_row[1]},
      local_ctx->parts_row[2],
      scale_ctx->hdim.placement_size_px * 2);
  bilin_index++;
  update_local_ctx_bilinear(scale_ctx, local_ctx, bilin_index);

  if (dest_row_index == 0 &&
      scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_final_1h_with_opacity_128bpp(
        precalc_y[(bilin_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px * 2,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (dest_row_index == (scale_ctx->vdim.placement_size_px - 1) &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    interp_vertical_bilinear_final_1h_with_opacity_128bpp(
        precalc_y[(bilin_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px * 2,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    interp_vertical_bilinear_final_1h_128bpp(
        precalc_y[(bilin_index * 2) + 1],
        (ScaleBilinearSamples){.top = local_ctx->parts_row[0],
                               .bottom = local_ctx->parts_row[1]},
        local_ctx->parts_row[2],
        scale_ctx->hdim.placement_size_px * 2);
  }

  return 2;
}

DEF_INTERP_VERTICAL_BILINEAR_FINAL(2)
DEF_SCALE_DEST_ROW_BILINEAR(2)
DEF_INTERP_VERTICAL_BILINEAR_FINAL(3)
DEF_SCALE_DEST_ROW_BILINEAR(3)
DEF_INTERP_VERTICAL_BILINEAR_FINAL(4)
DEF_SCALE_DEST_ROW_BILINEAR(4)
DEF_INTERP_VERTICAL_BILINEAR_FINAL(5)
DEF_SCALE_DEST_ROW_BILINEAR(5)
DEF_INTERP_VERTICAL_BILINEAR_FINAL(6)
DEF_SCALE_DEST_ROW_BILINEAR(6)

static void finalize_vertical_64bpp(const uint64_t *SCALE_RESTRICT accums,
                                    uint64_t multiplier,
                                    uint64_t *SCALE_RESTRICT dest_parts,
                                    uint32_t n) {
  uint64_t *parts_dest_max = dest_parts + n;

  while (dest_parts != parts_dest_max) {
    *(dest_parts++) = scale_64bpp(*(accums++), multiplier);
  }
}

static void
finalize_vertical_with_opacity_64bpp(const uint64_t *SCALE_RESTRICT accums,
                                     uint64_t multiplier,
                                     uint64_t *SCALE_RESTRICT dest_parts,
                                     ScaleWeightedSpan span) {
  uint64_t *parts_dest_max = dest_parts + span.length;

  while (dest_parts != parts_dest_max) {
    *dest_parts = scale_64bpp(*(accums++), multiplier);
    apply_subpixel_opacity_64bpp(dest_parts, span.weight);
    dest_parts++;
  }
}

static int scale_dest_row_box_64bpp(const ScaleCtx *scale_ctx,
                                    ScaleLocalCtx *local_ctx,
                                    uint32_t dest_row_index) {
  uint32_t *precalc_y = scale_ctx->vdim.precalc;
  uint32_t element_index = 0;

  ScaleBoxSample sample =
      unpack_box_precalc(&scale_ctx->vdim, precalc_y[dest_row_index]);

  /* First input row */

  scale_horizontal(scale_ctx,
                   local_ctx,
                   src_row_ofs_to_pointer(scale_ctx, sample.first),
                   local_ctx->parts_row[0]);
  copy_weighted_parts_64bpp(
      local_ctx->parts_row[0],
      local_ctx->parts_row[1],
      (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                          .weight = (uint16_t)(sample.leading)});
  sample.first++;

  /* Add up whole input rows */

  for (element_index = 0; element_index < sample.middle_count;
       element_index++) {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, sample.first),
                     local_ctx->parts_row[0]);
    add_parts(local_ctx->parts_row[0],
              local_ctx->parts_row[1],
              scale_ctx->hdim.placement_size_px);

    sample.first++;
  }

  /* Last input row */

  if (sample.first < scale_ctx->vdim.src_size_px) {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, sample.first),
                     local_ctx->parts_row[0]);
    add_weighted_parts_64bpp(
        local_ctx->parts_row[0],
        local_ctx->parts_row[1],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = (uint16_t)(sample.trailing)});
  }

  /* Finalize */

  if (dest_row_index == 0 &&
      scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    finalize_vertical_with_opacity_64bpp(
        local_ctx->parts_row[1],
        scale_ctx->vdim.span_mul,
        local_ctx->parts_row[0],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (dest_row_index == scale_ctx->vdim.placement_size_px - 1 &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    finalize_vertical_with_opacity_64bpp(
        local_ctx->parts_row[1],
        scale_ctx->vdim.span_mul,
        local_ctx->parts_row[0],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    finalize_vertical_64bpp(local_ctx->parts_row[1],
                            scale_ctx->vdim.span_mul,
                            local_ctx->parts_row[0],
                            scale_ctx->hdim.placement_size_px);
  }

  return 0;
}

static void finalize_vertical_128bpp(const uint64_t *SCALE_RESTRICT accums,
                                     uint64_t multiplier,
                                     uint64_t *SCALE_RESTRICT dest_parts,
                                     uint32_t n) {
  uint64_t *parts_dest_max = dest_parts + ((size_t)n * 2);

  while (dest_parts != parts_dest_max) {
    *(dest_parts++) = scale_128bpp_half(
        (ScaleBoxScale){.accumulator = *(accums++), .multiplier = multiplier});
    *(dest_parts++) = scale_128bpp_half(
        (ScaleBoxScale){.accumulator = *(accums++), .multiplier = multiplier});
  }
}

static void
finalize_vertical_with_opacity_128bpp(const uint64_t *SCALE_RESTRICT accums,
                                      uint64_t multiplier,
                                      uint64_t *SCALE_RESTRICT dest_parts,
                                      ScaleWeightedSpan span) {
  uint64_t *parts_dest_max = dest_parts + ((size_t)span.length * 2);

  while (dest_parts != parts_dest_max) {
    dest_parts[0] = scale_128bpp_half(
        (ScaleBoxScale){.accumulator = *(accums++), .multiplier = multiplier});
    dest_parts[1] = scale_128bpp_half(
        (ScaleBoxScale){.accumulator = *(accums++), .multiplier = multiplier});
    apply_subpixel_opacity_128bpp(dest_parts, span.weight);
    dest_parts += 2;
  }
}

static int scale_dest_row_box_128bpp(const ScaleCtx *scale_ctx,
                                     ScaleLocalCtx *local_ctx,
                                     uint32_t dest_row_index) {
  uint32_t *precalc_y = scale_ctx->vdim.precalc;
  uint32_t element_index = 0;

  ScaleBoxSample sample =
      unpack_box_precalc(&scale_ctx->vdim, precalc_y[dest_row_index]);

  /* First input row */

  scale_horizontal(scale_ctx,
                   local_ctx,
                   src_row_ofs_to_pointer(scale_ctx, sample.first),
                   local_ctx->parts_row[0]);
  copy_weighted_parts_128bpp(
      local_ctx->parts_row[0],
      local_ctx->parts_row[1],
      (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                          .weight = (uint16_t)(sample.leading)});
  sample.first++;

  /* Add up whole input rows */

  for (element_index = 0; element_index < sample.middle_count;
       element_index++) {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, sample.first),
                     local_ctx->parts_row[0]);
    add_parts(local_ctx->parts_row[0],
              local_ctx->parts_row[1],
              scale_ctx->hdim.placement_size_px * 2);

    sample.first++;
  }

  /* Last input row */

  if (sample.first < scale_ctx->vdim.src_size_px) {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, sample.first),
                     local_ctx->parts_row[0]);
    add_weighted_parts_128bpp(
        local_ctx->parts_row[0],
        local_ctx->parts_row[1],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = (uint16_t)(sample.trailing)});
  }

  if (dest_row_index == 0 &&
      scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    finalize_vertical_with_opacity_128bpp(
        local_ctx->parts_row[1],
        scale_ctx->vdim.span_mul,
        local_ctx->parts_row[0],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (dest_row_index == scale_ctx->vdim.placement_size_px - 1 &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    finalize_vertical_with_opacity_128bpp(
        local_ctx->parts_row[1],
        scale_ctx->vdim.span_mul,
        local_ctx->parts_row[0],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    finalize_vertical_128bpp(local_ctx->parts_row[1],
                             scale_ctx->vdim.span_mul,
                             local_ctx->parts_row[0],
                             scale_ctx->hdim.placement_size_px);
  }

  return 0;
}

static int scale_dest_row_one_64bpp(const ScaleCtx *scale_ctx,
                                    ScaleLocalCtx *local_ctx,
                                    uint32_t row_index) {
  /* Scale the row and store it */

  if (local_ctx->src_ofs != 0) {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, 0),
                     local_ctx->parts_row[0]);
    local_ctx->src_ofs = 0;
  }

  if (row_index == 0 && scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    apply_subpixel_opacity_row_copy_64bpp(
        local_ctx->parts_row[0],
        local_ctx->parts_row[1],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (row_index == (scale_ctx->vdim.placement_size_px - 1) &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    apply_subpixel_opacity_row_copy_64bpp(
        local_ctx->parts_row[0],
        local_ctx->parts_row[1],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    memcpy(local_ctx->parts_row[1],
           local_ctx->parts_row[0],
           scale_ctx->hdim.placement_size_px * sizeof(uint64_t));
  }

  return 1;
}

static int scale_dest_row_one_128bpp(const ScaleCtx *scale_ctx,
                                     ScaleLocalCtx *local_ctx,
                                     uint32_t row_index) {
  /* Scale the row and store it */

  if (local_ctx->src_ofs != 0) {
    scale_horizontal(scale_ctx,
                     local_ctx,
                     src_row_ofs_to_pointer(scale_ctx, 0),
                     local_ctx->parts_row[0]);
    local_ctx->src_ofs = 0;
  }

  if (row_index == 0 && scale_ctx->vdim.first_opacity < SCALE_SUBPIXEL_MUL) {
    apply_subpixel_opacity_row_copy_128bpp(
        local_ctx->parts_row[0],
        local_ctx->parts_row[1],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.first_opacity});
  } else if (row_index == (scale_ctx->vdim.placement_size_px - 1) &&
             scale_ctx->vdim.last_opacity < SCALE_SUBPIXEL_MUL) {
    apply_subpixel_opacity_row_copy_128bpp(
        local_ctx->parts_row[0],
        local_ctx->parts_row[1],
        (ScaleWeightedSpan){.length = scale_ctx->hdim.placement_size_px,
                            .weight = scale_ctx->vdim.last_opacity});
  } else {
    memcpy(local_ctx->parts_row[1],
           local_ctx->parts_row[0],
           scale_ctx->hdim.placement_size_px * sizeof(uint64_t) * 2);
  }

  return 1;
}

static int scale_dest_row_copy(const ScaleCtx *scale_ctx,
                               ScaleLocalCtx *local_ctx,
                               uint32_t row_index) {
  scale_horizontal(scale_ctx,
                   local_ctx,
                   src_row_ofs_to_pointer(scale_ctx, row_index),
                   local_ctx->parts_row[0]);

  return 0;
}

/* ----------- *
 * Compositing *
 * ----------- */

static void
composite_over_color_p8_64bpp(uint64_t *SCALE_RESTRICT srcdest_row,
                              const uint64_t *SCALE_RESTRICT color_pixel,
                              uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels; element_index++) {
    uint64_t alpha = srcdest_row[element_index] & UINT8_MAX;

    srcdest_row[element_index] +=
        (((*color_pixel) * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
  }
}

static void
composite_over_color_p8l_64bpp(uint64_t *SCALE_RESTRICT srcdest_row,
                               const uint64_t *SCALE_RESTRICT color_pixel,
                               uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels; element_index++) {
    uint64_t alpha = (srcdest_row[element_index] >> 3) & UINT8_MAX;

    srcdest_row[element_index] +=
        (((*color_pixel) * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_7_AND_16_TO_23_AND_32_TO_39_AND_48_TO_55;
  }
}

static void
composite_over_color_p8_128bpp(uint64_t *SCALE_RESTRICT srcdest_row,
                               const uint64_t *SCALE_RESTRICT color_pixel,
                               uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels * 2; element_index += 2) {
    uint64_t alpha = srcdest_row[element_index + 1] & UINT8_MAX;

    srcdest_row[element_index] +=
        ((color_pixel[0] * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
    srcdest_row[element_index + 1] +=
        ((color_pixel[1] * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  }
}

static void
composite_over_color_p8l_128bpp(uint64_t *SCALE_RESTRICT srcdest_row,
                                const uint64_t *SCALE_RESTRICT color_pixel,
                                uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels * 2; element_index += 2) {
    uint64_t alpha = (srcdest_row[element_index + 1] >> 3) & UINT8_MAX;

    srcdest_row[element_index] +=
        ((color_pixel[0] * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
    srcdest_row[element_index + 1] +=
        ((color_pixel[1] * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  }
}

static void
composite_over_color_p16_128bpp(uint64_t *SCALE_RESTRICT srcdest_row,
                                const uint64_t *SCALE_RESTRICT color_pixel,
                                uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels * 2; element_index += 2) {
    uint64_t alpha = (srcdest_row[element_index + 1] >> CHAR_BIT) & UINT8_MAX;

    srcdest_row[element_index] +=
        ((color_pixel[0] * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
    srcdest_row[element_index + 1] +=
        ((color_pixel[1] * (UINT8_MAX - alpha)) >> CHAR_BIT) &
        PACKED_MASK_BITS_0_TO_23_AND_32_TO_55;
  }
}

static void composite_over_dest_64bpp(const uint64_t *SCALE_RESTRICT src_row,
                                      uint64_t *SCALE_RESTRICT dest_row,
                                      uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels; element_index++) {
    dest_row[element_index] =
        ((src_row[element_index] + dest_row[element_index]) >> 1) &
        PACKED_MASK_BITS_0_TO_14_AND_16_TO_30_AND_32_TO_46_AND_48_TO_62;
  }
}

static void composite_over_dest_128bpp(const uint64_t *SCALE_RESTRICT src_row,
                                       uint64_t *SCALE_RESTRICT dest_row,
                                       uint32_t n_pixels) {
  uint32_t element_index = 0;

  for (element_index = 0; element_index < n_pixels * 2; element_index += 2) {
    dest_row[element_index] =
        ((src_row[element_index] + dest_row[element_index]) >> 1) &
        PACKED_MASK_BITS_0_TO_30_AND_32_TO_62;
    dest_row[element_index + 1] =
        ((src_row[element_index + 1] + dest_row[element_index + 1]) >> 1) &
        PACKED_MASK_BITS_0_TO_30_AND_32_TO_62;
  }
}

/* -------- *
 * Clearing *
 * -------- */

static void clear_24bpp(ScaleRepackRow row) {
  const uint8_t *src_pixel_batch_u8 = row.source;
  const uint32_t *src_pixel_batch_u32 = row.source;
  uint8_t *dest_row_u8 = row.destination;
  uint32_t *dest_row_u32 = row.destination;
  size_t element_index = 0;

  SCALE_ASSUME_ALIGNED_TO(
      src_pixel_batch_u32, const uint32_t *, sizeof(uint32_t));

  for (element_index = 0; row.pixels - element_index >= 4; element_index += 4) {
    *(dest_row_u32++) = src_pixel_batch_u32[0];
    *(dest_row_u32++) = src_pixel_batch_u32[1];
    *(dest_row_u32++) = src_pixel_batch_u32[2];
  }

  for (; element_index < row.pixels; element_index++) {
    dest_row_u8[element_index * 3] = src_pixel_batch_u8[0];
    dest_row_u8[(element_index * 3) + 1] = src_pixel_batch_u8[1];
    dest_row_u8[(element_index * 3) + 2] = src_pixel_batch_u8[2];
  }
}

static void clear_32bpp(ScaleRepackRow row) {
  const uint32_t *src_pixel_batch_u32 = row.source;
  uint32_t *dest_row_u32 = row.destination;
  size_t element_index = 0;

  SCALE_ASSUME_ALIGNED_TO(
      src_pixel_batch_u32, const uint32_t *, sizeof(uint32_t));

  for (element_index = 0; element_index < row.pixels; element_index++) {
    dest_row_u32[element_index] = src_pixel_batch_u32[0];
  }
}

/* --------------- *
 * Function tables *
 * --------------- */

#define R SCALE_REPACK_META

static const ScaleRepackMeta REPACK_META[] = {
    R(123, 24, PREMUL8, COMPRESSED, 1324, 64, PREMUL8, COMPRESSED),

    R(123, 24, PREMUL8, COMPRESSED, 1234, 128, PREMUL8, COMPRESSED),
    R(123, 24, PREMUL8, COMPRESSED, 1234, 128, PREMUL8, LINEAR),

    R(1234, 32, PREMUL8, COMPRESSED, 1324, 64, PREMUL8, COMPRESSED),
    R(1234, 32, PREMUL8, COMPRESSED, 2431, 64, PREMUL8, COMPRESSED),
    R(1234, 32, PREMUL8, COMPRESSED, 3241, 64, PREMUL8, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 1324, 64, PREMUL8, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 2431, 64, PREMUL8, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 3241, 64, PREMUL8, COMPRESSED),

    R(1234, 32, PREMUL8, COMPRESSED, 1234, 128, PREMUL8, COMPRESSED),
    R(1234, 32, PREMUL8, COMPRESSED, 2341, 128, PREMUL8, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 1234, 128, PREMUL8, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 2341, 128, PREMUL8, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 1234, 128, PREMUL16, COMPRESSED),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 2341, 128, PREMUL16, COMPRESSED),
    R(1234, 32, PREMUL8, COMPRESSED, 1234, 128, PREMUL8, LINEAR),
    R(1234, 32, PREMUL8, COMPRESSED, 2341, 128, PREMUL8, LINEAR),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 1234, 128, PREMUL8, LINEAR),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 2341, 128, PREMUL8, LINEAR),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 1234, 128, PREMUL16, LINEAR),
    R(1234, 32, UNASSOCIATED, COMPRESSED, 2341, 128, PREMUL16, LINEAR),

    R(1234, 64, PREMUL8, COMPRESSED, 132, 24, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 231, 24, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 324, 24, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 423, 24, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 132, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 231, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 324, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 423, 24, UNASSOCIATED, COMPRESSED),

    R(1234, 64, PREMUL8, COMPRESSED, 1324, 32, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 1423, 32, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 2314, 32, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 4132, 32, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 4231, 32, PREMUL8, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 1324, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 1423, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 2314, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 4132, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 64, PREMUL8, COMPRESSED, 4231, 32, UNASSOCIATED, COMPRESSED),

    R(1234, 128, PREMUL8, COMPRESSED, 123, 24, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 321, 24, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 123, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 321, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, COMPRESSED, 123, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, COMPRESSED, 321, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 123, 24, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 321, 24, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 123, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 321, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, LINEAR, 123, 24, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, LINEAR, 321, 24, UNASSOCIATED, COMPRESSED),

    R(1234, 128, PREMUL8, COMPRESSED, 1234, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 3214, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 4123, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 4321, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 1234, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 3214, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 4123, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, COMPRESSED, 4321, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, COMPRESSED, 1234, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, COMPRESSED, 3214, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, COMPRESSED, 4123, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, COMPRESSED, 4321, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 1234, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 3214, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 4123, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 4321, 32, PREMUL8, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 1234, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 3214, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 4123, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL8, LINEAR, 4321, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, LINEAR, 1234, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, LINEAR, 3214, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, LINEAR, 4123, 32, UNASSOCIATED, COMPRESSED),
    R(1234, 128, PREMUL16, LINEAR, 4321, 32, UNASSOCIATED, COMPRESSED),

    SCALE_REPACK_META_LAST};

#undef R /* R */

static const ScaleImplementation IMPLEMENTATION = {
    /* Horizontal init */
    init_horizontal,

    /* Vertical init */
    init_vertical,

    { /* Horizontal filters */
     {/* 24bpp */
      NULL},
     {/* 32bpp */
      NULL},
     {/* 64bpp */
      interp_horizontal_copy_64bpp,
      interp_horizontal_one_64bpp,
      interp_horizontal_bilinear_0h_64bpp,
      interp_horizontal_bilinear_1h_64bpp,
      interp_horizontal_bilinear_2h_64bpp,
      interp_horizontal_bilinear_3h_64bpp,
      interp_horizontal_bilinear_4h_64bpp,
      interp_horizontal_bilinear_5h_64bpp,
      interp_horizontal_bilinear_6h_64bpp,
      interp_horizontal_boxes_64bpp},
     {/* 128bpp */
      interp_horizontal_copy_128bpp,
      interp_horizontal_one_128bpp,
      interp_horizontal_bilinear_0h_128bpp,
      interp_horizontal_bilinear_1h_128bpp,
      interp_horizontal_bilinear_2h_128bpp,
      interp_horizontal_bilinear_3h_128bpp,
      interp_horizontal_bilinear_4h_128bpp,
      interp_horizontal_bilinear_5h_128bpp,
      interp_horizontal_bilinear_6h_128bpp,
      interp_horizontal_boxes_128bpp}},
    { /* Vertical filters */
     {/* 24bpp */
      NULL},
     {/* 32bpp */
      NULL},
     {/* 64bpp */
      scale_dest_row_copy,
      scale_dest_row_one_64bpp,
      scale_dest_row_bilinear_0h_64bpp,
      scale_dest_row_bilinear_1h_64bpp,
      scale_dest_row_bilinear_2h_64bpp,
      scale_dest_row_bilinear_3h_64bpp,
      scale_dest_row_bilinear_4h_64bpp,
      scale_dest_row_bilinear_5h_64bpp,
      scale_dest_row_bilinear_6h_64bpp,
      scale_dest_row_box_64bpp},
     {/* 128bpp */
      scale_dest_row_copy,
      scale_dest_row_one_128bpp,
      scale_dest_row_bilinear_0h_128bpp,
      scale_dest_row_bilinear_1h_128bpp,
      scale_dest_row_bilinear_2h_128bpp,
      scale_dest_row_bilinear_3h_128bpp,
      scale_dest_row_bilinear_4h_128bpp,
      scale_dest_row_bilinear_5h_128bpp,
      scale_dest_row_bilinear_6h_128bpp,
      scale_dest_row_box_128bpp}},
    {/* Composite over color */

     {{NULL, NULL, NULL}, {NULL, NULL, NULL}}, /* 24bpp - unused */
     {{NULL, NULL, NULL}, {NULL, NULL, NULL}}, /* 32bpp - unused */

     /* 64bpp */
     {/* compressed */
      {
          NULL, /* unassociated - unused */
          composite_over_color_p8_64bpp,
          NULL /* p16 - n/a */
      },
      /* linear */
      {
          NULL, /* unassociated - unused */
          composite_over_color_p8l_64bpp,
          NULL /* p16 - n/a */
      }},

     /* 128bpp */
     {       /* compressed */
      {NULL, /* unassociated - unused */
       composite_over_color_p8_128bpp,
       composite_over_color_p16_128bpp},
      /* linear */
      {NULL, /* unassociated - unused */
       composite_over_color_p8l_128bpp,
       composite_over_color_p16_128bpp}}},
    {/* Composite over dest */
     NULL,
     NULL,
     composite_over_dest_64bpp,
     composite_over_dest_128bpp},
    {/* Clear dest */
     clear_24bpp,
     clear_32bpp,
     NULL,
     NULL},
    REPACK_META};

const ScaleImplementation *scale_get_generic_implementation(void) {
  return &IMPLEMENTATION;
}
