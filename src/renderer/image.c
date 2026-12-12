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

#include "image.h"
#include <stdlib.h>
#include "frame.h"
#include "internal/private.h"
#include "renderer-support.h"

/**
 * SECTION:chafa-image
 * @title: Image
 * @short_description: An image to be placed on a #Canvas
 *
 * A #Image represents a raster image for placement on a #Canvas. It
 * can currently hold a single #Frame.
 *
 * To place an image on a canvas, it must first be assigned to a
 * #Placement.
 **/

/**
 * image_ref:
 * @image: Image to add a reference to
 *
 * Adds a reference to @image.
 *
 * Since: 1.14
 **/
void image_ref(Image *image) {
  RENDERER_RETURN_IF_INVALID(image != NULL);

  renderer_ref_add(&image->refs);
}

/**
 * image_unref:
 * @image: Image to remove a reference from
 *
 * Removes a reference from @image. When the reference count drops to zero,
 * the image is freed and can no longer be used.
 *
 * Since: 1.14
 **/
void image_unref(Image *image) {
  RENDERER_RETURN_IF_INVALID(image != NULL);

  if (renderer_ref_drop(&image->refs)) {
    if (image->frame) {
      frame_unref(image->frame);
    }
    free(image);
  }
}
