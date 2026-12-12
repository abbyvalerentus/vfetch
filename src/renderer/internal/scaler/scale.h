/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright © 2019-2025 Hans Petter Jansson. See COPYING for details. */

#include <stdint.h>

#ifndef SRC_RENDERER_SCALE_H
#  define SRC_RENDERER_SCALE_H

#  ifdef __cplusplus
extern "C" {
#  endif /* __cplusplus */

/* Largest source or destination dimension (in pixels) we accept. */
enum { SCALE_DIM_MAX = 65535 };

enum { SCALE_SUBPIXEL_SHIFT = 8 };
#  define SCALE_SUBPIXEL_MUL (1 << (SCALE_SUBPIXEL_SHIFT))

/* Applies modulo twice, yielding a positive fraction for negative offsets */
#  define SCALE_SUBPIXEL_MOD(n)                                                \
    ((((n) % SCALE_SUBPIXEL_MUL) + SCALE_SUBPIXEL_MUL) % SCALE_SUBPIXEL_MUL)

#  define SCALE_PX_TO_SPX(px) ((px) * (SCALE_SUBPIXEL_MUL))
#  define SCALE_SPX_TO_PX(spx)                                                 \
    (((spx) + (SCALE_SUBPIXEL_MUL) - 1) / (SCALE_SUBPIXEL_MUL))

typedef enum {
  SCALE_NO_FLAGS = 0,
  SCALE_DISABLE_ACCELERATION = (1 << 0),
  SCALE_DISABLE_SRGB_LINEARIZATION = (1 << 1)
} ScaleFlags;

typedef enum {
  /* 32 bits per pixel */

  SCALE_PIXEL_RGBA8_PREMULTIPLIED,
  SCALE_PIXEL_BGRA8_PREMULTIPLIED,
  SCALE_PIXEL_ARGB8_PREMULTIPLIED,
  SCALE_PIXEL_ABGR8_PREMULTIPLIED,

  SCALE_PIXEL_RGBA8_UNASSOCIATED,
  SCALE_PIXEL_BGRA8_UNASSOCIATED,
  SCALE_PIXEL_ARGB8_UNASSOCIATED,
  SCALE_PIXEL_ABGR8_UNASSOCIATED,

  /* 24 bits per pixel */

  SCALE_PIXEL_RGB8,
  SCALE_PIXEL_BGR8,

  SCALE_PIXEL_MAX
} ScalePixelType;

typedef enum {
  SCALE_COMPOSITE_SRC,
  SCALE_COMPOSITE_SRC_CLEAR_DEST,
  SCALE_COMPOSITE_SRC_OVER_DEST
} ScaleCompositeOp;

typedef void(ScalePostRowFunc)(void *row_inout, int width, void *user_data);

typedef struct ScaleCtx ScaleCtx;

/* For all entry points below, src_pixels must be non-NULL, the pixel types
 * must be valid ScalePixelType values, and each source and destination
 * dimension must be in the range [1, 65535]. Calls that violate this fail
 * the same way as an allocation failure (returning 0 or NULL). */

typedef struct {
  const void *src_pixels;
  ScalePixelType src_pixel_type;
  uint32_t src_width;
  uint32_t src_height;
  uint32_t src_rowstride;
  const void *color_pixel;
  ScalePixelType color_pixel_type;
  void *dest_pixels;
  ScalePixelType dest_pixel_type;
  uint32_t dest_width;
  uint32_t dest_height;
  uint32_t dest_rowstride;
  int32_t placement_x;
  int32_t placement_y;
  uint32_t placement_width;
  uint32_t placement_height;
  ScaleCompositeOp composite_op;
  ScaleFlags flags;
  ScalePostRowFunc *post_row_func;
  void *user_data;
} ScaleRequest;

ScaleCtx *scale_new_full(ScaleRequest request);

void scale_destroy(ScaleCtx *scale_ctx);

/* Concurrent batches must write disjoint rows. Finish all worker calls
 * before destroying the scale context. */
int scale_batch_full(const ScaleCtx *scale_ctx,
                     void *outrows_dest,
                     int32_t first_dest_row,
                     int32_t n_dest_rows);

#  ifdef __cplusplus
}
#  endif /* __cplusplus */

#endif /* SRC_RENDERER_SCALE_H */
