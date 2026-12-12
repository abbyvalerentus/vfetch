/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright © 2019-2025 Hans Petter Jansson. See COPYING for details. */

/* If you're just going to use Scalescale in your project, you don't have to
 * worry about anything in here. The public API and documentation, such as
 * it is, lives in scale.h.
 *
 * If, on the other hand, you're here to hack on Scalescale itself, this file
 * contains all the internal shared declarations. */

#undef SCALE_ENABLE_ASSERTS /* SCALE_ENABLE_ASSERTS */

#include <stddef.h>
#include <stdint.h>
#include "scale.h"
#include "support.h"

#ifndef SRC_RENDERER_SCALE_PRIVATE_H
#  define SRC_RENDERER_SCALE_PRIVATE_H

#  ifdef __cplusplus
extern "C" {
#  endif /* __cplusplus */

#  ifdef SCALE_ENABLE_ASSERTS
#    include <assert.h>
#    define SCALE_ASSERT(x) assert(x)
#  else
#    define SCALE_ASSERT(x)
#  endif /* SCALE_ENABLE_ASSERTS */

#  ifndef FALSE
#    define FALSE (0)
#  endif /* FALSE */
#  ifndef TRUE
#    define TRUE (!FALSE)
#  endif /* TRUE */
#  ifndef MIN
#    define MIN(a, b) ((a) < (b) ? (a) : (b))
#  endif /* MIN */
#  ifndef MAX
#    define MAX(a, b) ((a) > (b) ? (a) : (b))
#  endif /* MAX */

typedef unsigned int ScaleBool;

#  define SCALE_4X2BIT(a, b, c, d) (((a) << 6) | ((b) << 4) | ((c) << 2) | (d))

#  define SCALE_8X1BIT(a, b, c, d, e, f, g, h)                                 \
    (((a) << 7) | ((b) << 6) | ((c) << 5) | ((d) << 4) | ((e) << 3) |          \
     ((f) << 2) | ((g) << 1) | ((h) << 0))

#  define SCALE_UNUSED(x) ((void)(x))
#  define SCALE_RESTRICT restrict
#  define SCALE_INLINE inline

#  define SCALE_SMALL_MUL 256U
#  define SCALE_BIG_MUL 65536U
#  define SCALE_BOXES_MULTIPLIER ((uint64_t)SCALE_BIG_MUL * SCALE_SMALL_MUL)
#  define SCALE_BILIN_MULTIPLIER ((uint64_t)SCALE_BIG_MUL * SCALE_BIG_MUL)

#  define SCALE_ALIGNMENT 64

#  define SCALE_ASSIGN_ALIGNED(pointer, type) ((type)(pointer))
#  define SCALE_ASSIGN_ALIGNED_TO(pointer, type, alignment) ((type)(pointer))
#  define SCALE_ASSUME_ALIGNED(pointer, type) ((void)(pointer))
#  define SCALE_ASSUME_ALIGNED_TO(pointer, type, alignment) ((void)(pointer))

void *scale_alloc_bytes(size_t bytes, void **owner);

#  define SCALE_ALLOC_ALIGNED(bytes, owner) scale_alloc_bytes(bytes, owner)

typedef enum {
  SCALE_STORAGE_24BPP,
  SCALE_STORAGE_32BPP,
  SCALE_STORAGE_64BPP,
  SCALE_STORAGE_128BPP,

  SCALE_STORAGE_MAX
} ScaleStorageType;

typedef enum {
  SCALE_FILTER_COPY,
  SCALE_FILTER_ONE,
  SCALE_FILTER_BILINEAR_0H,
  SCALE_FILTER_BILINEAR_1H,
  SCALE_FILTER_BILINEAR_2H,
  SCALE_FILTER_BILINEAR_3H,
  SCALE_FILTER_BILINEAR_4H,
  SCALE_FILTER_BILINEAR_5H,
  SCALE_FILTER_BILINEAR_6H,
  SCALE_FILTER_BOX,

  SCALE_FILTER_MAX
} ScaleFilterType;

typedef enum {
  SCALE_REORDER_1234_TO_1234,

  SCALE_REORDER_1234_TO_2341,
  SCALE_REORDER_1234_TO_3214,
  SCALE_REORDER_1234_TO_4123,
  SCALE_REORDER_1234_TO_4321,
  SCALE_REORDER_1234_TO_123,
  SCALE_REORDER_1234_TO_321,
  SCALE_REORDER_123_TO_1234,

  SCALE_REORDER_1234_TO_1324,
  SCALE_REORDER_1234_TO_2314,
  SCALE_REORDER_1234_TO_2431,
  SCALE_REORDER_1234_TO_4132,
  SCALE_REORDER_1234_TO_4231,
  SCALE_REORDER_1234_TO_132,
  SCALE_REORDER_1234_TO_231,
  SCALE_REORDER_123_TO_1324,

  SCALE_REORDER_1234_TO_324,
  SCALE_REORDER_1234_TO_423,

  SCALE_REORDER_1234_TO_1423,
  SCALE_REORDER_1234_TO_3241,

  SCALE_REORDER_MAX
} ScaleReorderType;

typedef enum {
  SCALE_ALPHA_UNASSOCIATED,
  SCALE_ALPHA_PREMUL8,
  SCALE_ALPHA_PREMUL16,

  SCALE_ALPHA_MAX
} ScaleAlphaType;

typedef enum {
  SCALE_GAMMA_SRGB_COMPRESSED,
  SCALE_GAMMA_SRGB_LINEAR,

  SCALE_GAMMA_MAX
} ScaleGammaType;

typedef struct {
  unsigned char src[4];
  unsigned char dest[4];
} ScaleReorderMeta;

typedef struct {
  unsigned char storage;
  unsigned char pixel_stride;
  unsigned char alpha;
  unsigned char order[4];
} ScalePixelTypeMeta;

/* For reusing rows that have already undergone horizontal scaling */
typedef struct {
  uint32_t src_ofs;
  uint64_t *parts_row[4];
  void *row_storage[4];
  uint32_t *src_aligned;
  void *src_aligned_storage;
} ScaleLocalCtx;

typedef void(ScaleInitFunc)(ScaleCtx *scale_ctx);
typedef struct {
  const void *source;
  void *destination;
  size_t pixels;
} ScaleRepackRow;

typedef void(ScaleRepackRowFunc)(ScaleRepackRow row);
typedef void(ScaleHFilterFunc)(const ScaleCtx *scale_ctx,
                               const uint64_t *src_row_limbs,
                               uint64_t *dest_row_limbs);
typedef int(ScaleVFilterFunc)(const ScaleCtx *scale_ctx,
                              ScaleLocalCtx *local_ctx,
                              uint32_t dest_row_index);
typedef void(ScaleCompositeOverColorFunc)(uint64_t *srcdest_row,
                                          const uint64_t *color_pixel,
                                          uint32_t n_pixels);
typedef void(ScaleCompositeOverDestFunc)(const uint64_t *src_row,
                                         uint64_t *dest_row,
                                         uint32_t n_pixels);
typedef void(ScaleClearFunc)(ScaleRepackRow row);

#  define SCALE_REPACK_SIGNATURE_GET_REORDER(sig)                              \
    ((sig) >> (2 * (SCALE_GAMMA_BITS + SCALE_ALPHA_BITS + SCALE_STORAGE_BITS)))

#  define SCALE_REORDER_BITS 6
#  define SCALE_STORAGE_BITS 2
#  define SCALE_ALPHA_BITS 2
#  define SCALE_GAMMA_BITS 1

#  define SCALE_MAKE_REPACK_SIGNATURE_ANY_ORDER(                               \
      src_storage, src_alpha, src_gamma, dest_storage, dest_alpha, dest_gamma) \
    ((uint16_t)(((unsigned int)(src_storage)                                   \
                 << (SCALE_GAMMA_BITS + SCALE_ALPHA_BITS +                     \
                     SCALE_STORAGE_BITS + SCALE_GAMMA_BITS +                   \
                     SCALE_ALPHA_BITS)) |                                      \
                ((unsigned int)(src_alpha)                                     \
                 << (SCALE_GAMMA_BITS + SCALE_ALPHA_BITS +                     \
                     SCALE_STORAGE_BITS + SCALE_GAMMA_BITS)) |                 \
                ((unsigned int)(src_gamma)                                     \
                 << (SCALE_GAMMA_BITS + SCALE_ALPHA_BITS +                     \
                     SCALE_STORAGE_BITS)) |                                    \
                ((unsigned int)(dest_storage)                                  \
                 << (SCALE_GAMMA_BITS + SCALE_ALPHA_BITS)) |                   \
                ((unsigned int)(dest_alpha) << SCALE_GAMMA_BITS) |             \
                (unsigned int)(dest_gamma)))

#  define MASK_ITEM(m, n_bits) ((m) ? (1 << (n_bits)) - 1 : 0)

#  define SCALE_REPACK_SIGNATURE_ANY_ORDER_MASK(                               \
      src_storage, src_alpha, src_gamma, dest_storage, dest_alpha, dest_gamma) \
    SCALE_MAKE_REPACK_SIGNATURE_ANY_ORDER(                                     \
        MASK_ITEM(src_storage, SCALE_STORAGE_BITS),                            \
        MASK_ITEM(src_alpha, SCALE_ALPHA_BITS),                                \
        MASK_ITEM(src_gamma, SCALE_GAMMA_BITS),                                \
        MASK_ITEM(dest_storage, SCALE_STORAGE_BITS),                           \
        MASK_ITEM(dest_alpha, SCALE_ALPHA_BITS),                               \
        MASK_ITEM(dest_gamma, SCALE_GAMMA_BITS))

#  define SCALE_REPACK_META(src_order,                                         \
                            src_storage,                                       \
                            src_alpha,                                         \
                            src_gamma,                                         \
                            dest_order,                                        \
                            dest_storage,                                      \
                            dest_alpha,                                        \
                            dest_gamma)                                        \
    {(((SCALE_REORDER_##src_order##_TO_##dest_order) << 10) |                  \
      ((SCALE_STORAGE_##src_storage##BPP) << 8) |                              \
      ((SCALE_ALPHA_##src_alpha) << 6) |                                       \
      ((SCALE_GAMMA_SRGB_##src_gamma) << 5) |                                  \
      ((SCALE_STORAGE_##dest_storage##BPP) << 3) |                             \
      ((SCALE_ALPHA_##dest_alpha) << 1) |                                      \
      ((SCALE_GAMMA_SRGB_##dest_gamma) << 0)),                                 \
     repack_row_##src_order##_##src_storage##_##src_alpha##_##src_gamma##_to_##dest_order##_##dest_storage##_##dest_alpha##_##dest_gamma}

#  define SCALE_REPACK_META_LAST {0xffff, NULL}

typedef struct {
  uint16_t signature;
  ScaleRepackRowFunc *repack_row_func;
} ScaleRepackMeta;

#  define SCALE_REPACK_ROW_DEF(src_order,                                                                                                \
                               src_storage,                                                                                              \
                               src_limb_bits,                                                                                            \
                               src_alpha,                                                                                                \
                               src_gamma,                                                                                                \
                               dest_order,                                                                                               \
                               dest_storage,                                                                                             \
                               dest_limb_bits,                                                                                           \
                               dest_alpha,                                                                                               \
                               dest_gamma)                                                                                               \
    static void                                                                                                                          \
    repack_row_##src_order##_##src_storage##_##src_alpha##_##src_gamma##_to_##dest_order##_##dest_storage##_##dest_alpha##_##dest_gamma( \
        ScaleRepackRow row) {                                                                                                            \
      const uint##src_limb_bits##_t *SCALE_RESTRICT src_row = row.source;                                                                \
      uint##dest_limb_bits##_t *SCALE_RESTRICT dest_row = row.destination;                                                               \
      uint##dest_limb_bits##_t *dest_row_max =                                                                                           \
          dest_row + (row.pixels * ((dest_storage) / (dest_limb_bits)));                                                                 \
      SCALE_ASSUME_ALIGNED_TO(src_row,                                                                                                   \
                              const uint##src_limb_bits##_t *,                                                                           \
                              sizeof(uint##src_limb_bits##_t));                                                                          \
      SCALE_ASSUME_ALIGNED_TO(dest_row,                                                                                                  \
                              uint##dest_limb_bits##_t *,                                                                                \
                              sizeof(uint##dest_limb_bits##_t));

#  define SCALE_REPACK_ROW_DEF_END }

typedef struct {
  ScaleInitFunc *init_h_func;
  ScaleInitFunc *init_v_func;
  ScaleHFilterFunc *hfilter_funcs[SCALE_STORAGE_MAX][SCALE_FILTER_MAX];
  ScaleVFilterFunc *vfilter_funcs[SCALE_STORAGE_MAX][SCALE_FILTER_MAX];
  ScaleCompositeOverColorFunc
      *composite_over_color_funcs[SCALE_STORAGE_MAX][SCALE_GAMMA_MAX]
                                 [SCALE_ALPHA_MAX];
  ScaleCompositeOverDestFunc *composite_over_dest_funcs[SCALE_STORAGE_MAX];
  ScaleClearFunc *clear_funcs[SCALE_STORAGE_MAX];
  const ScaleRepackMeta *repack_meta;
} ScaleImplementation;

typedef struct {
  void *precalc;
  ScaleFilterType filter_type;

  uint32_t src_size_px, src_size_spx;
  uint32_t dest_size_px, dest_size_spx;

  unsigned int n_halvings;

  int32_t placement_ofs_px, placement_ofs_spx;
  uint32_t placement_size_px, placement_size_spx;
  uint32_t placement_size_prehalving_px, placement_size_prehalving_spx;

  uint32_t span_step; /* For box filter, in spx */
  uint32_t span_mul;  /* For box filter */

  /* Opacity of first and last column or row. Used for subpixel placement
   * and applied after each scaling step. */
  uint16_t first_opacity, last_opacity;

  /* Rows or cols to add consisting of unbroken pixel_color. This is done
   * after scaling but before conversion to output pixel format. */
  uint16_t clear_before_px, clear_after_px;

  uint16_t clip_before_px, clip_after_px;
} ScaleDim;

#  define SCALE_CLEAR_BATCH_SIZE 96

struct ScaleCtx {
  /* <private> */

  /* Actual start of this ScaleCtx' allocation, so we can align within */
  void *self_storage;

  const char *src_pixels;
  char *dest_pixels;

  size_t src_rowstride;
  size_t dest_rowstride;

  ScalePixelType src_pixel_type, dest_pixel_type;
  ScaleStorageType storage_type;
  ScaleGammaType gamma_type;
  ScaleCompositeOp composite_op;

  /* Raw flags passed in by user */
  ScaleFlags flags;

  ScaleRepackRowFunc *src_unpack_row_func;
  ScaleRepackRowFunc *dest_unpack_row_func;
  ScaleRepackRowFunc *pack_row_func;
  ScaleHFilterFunc *hfilter_func;
  ScaleVFilterFunc *vfilter_func;
  ScaleCompositeOverColorFunc *composite_over_color_func;
  ScaleCompositeOverDestFunc *composite_over_dest_func;
  ScaleClearFunc *clear_dest_func;

  /* User specified, can be NULL */
  ScalePostRowFunc *post_row_func;
  void *user_data;

  /* Storage for dimensions' precalc arrays. Single allocation. */
  void *precalc_storage;

  /* Specifics for each dimension */
  ScaleDim hdim, vdim;

  /* TRUE if input rows can be copied directly to output. */
  unsigned int is_noop : 1;

  /* TRUE if we have a color_pixel to composite on. */
  unsigned int have_composite_color : 1;

  /* Unpacked color to composite on */
  uint64_t color_pixel[2];

  /* A batch of color pixels in dest storage format. The batch size
   * is in bytes, and chosen as an even multiple of 3, allowing 32 bytes wide
   * operations (e.g. AVX2) to be used to clear packed RGB pixels. */
  uint32_t color_pixels_clear_batch[SCALE_CLEAR_BATCH_SIZE / sizeof(uint32_t)];
};

/* Number of pixels to convert per batch. For some conversions, we perform
 * an alpha test per batch to avoid the expensive premul path when the image
 * data is opaque.
 *
 * FIXME: Unimplemented. */
#  define PIXEL_BATCH_SIZE 32

#  define SRGB_LINEAR_BITS 11
#  define SRGB_LINEAR_MAX (1 << (SRGB_LINEAR_BITS))

extern const uint16_t SCALE_FROM_SRGB_LUT[256];
extern const uint8_t SCALE_TO_SRGB_LUT[SRGB_LINEAR_MAX];

#  define INVERTED_DIV_SHIFT_P8 (21 - 8)
#  define INVERTED_DIV_SHIFT_P8L (22 - SRGB_LINEAR_BITS)
#  define INVERTED_DIV_SHIFT_P16 (24 - 8)
#  define INVERTED_DIV_SHIFT_P16L (30 - SRGB_LINEAR_BITS)

extern const uint32_t SCALE_INV_DIV_P8_LUT[256];
extern const uint32_t SCALE_INV_DIV_P8L_LUT[256];
extern const uint32_t SCALE_INV_DIV_P16_LUT[256];
extern const uint32_t SCALE_INV_DIV_P16L_LUT[256];

const ScaleImplementation *scale_get_generic_implementation(void) ATTR_CONST;

#  ifdef __cplusplus
}
#  endif /* __cplusplus */

#endif /* SRC_RENDERER_SCALE_PRIVATE_H */
