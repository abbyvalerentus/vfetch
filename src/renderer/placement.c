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

#include "placement.h"
#include <stdlib.h>
#include "common.h"
#include "image.h"
#include "internal/private.h"
#include "renderer-support.h"

/**
 * SECTION:chafa-placement
 * @title: Placement
 * @short_description: Placement of a #Image on a #Canvas
 *
 * A #Placement describes how an image is placed on a #Canvas. It
 * contains information about the image, its alignment and tucking policy.
 **/

/**
 * placement_ref:
 * @placement: Placement to add a reference to
 *
 * Adds a reference to @placement.
 *
 * Since: 1.14
 **/
void placement_ref(Placement *placement) {
  RENDERER_RETURN_IF_INVALID(placement != NULL);

  renderer_ref_add(&placement->refs);
}

/**
 * placement_unref:
 * @placement: Placement to remove a reference from
 *
 * Removes a reference from @placement. When remaining references drops to
 * zero, the placement is freed and can no longer be used.
 *
 * Since: 1.14
 **/
void placement_unref(Placement *placement) {
  RENDERER_RETURN_IF_INVALID(placement != NULL);

  if (renderer_ref_drop(&placement->refs)) {
    image_unref(placement->image);
    free(placement);
  }
}

/**
 * placement_get_tuck:
 * @placement: A #Placement
 *
 * Gets the tucking policy of @placement. This describes how the image is
 * resized to fit @placement's extents, and defaults to #TUCK_STRETCH.
 *
 * Returns: The tucking policy of @placement
 *
 * Since: 1.14
 **/
Tuck placement_get_tuck(Placement *placement) {
  RENDERER_RETURN_VALUE_IF_INVALID(placement != NULL, TUCK_FIT);

  return placement->tuck;
}

/**
 * placement_get_halign:
 * @placement: A #Placement
 *
 * Gets the horizontal alignment of @placement. This determines how any
 * padding added by the tucking policy is distributed, and defaults to
 * #ALIGN_START.
 *
 * Returns: The horizontal alignment of @placement
 *
 * Since: 1.14
 **/
Align placement_get_halign(Placement *placement) {
  RENDERER_RETURN_VALUE_IF_INVALID(placement != NULL, ALIGN_START);

  return placement->halign;
}

/**
 * placement_get_valign:
 * @placement: A #Placement
 *
 * Gets the vertical alignment of @placement. This determines how any
 * padding added by the tucking policy is distributed, and defaults to
 * #ALIGN_START.
 *
 * Returns: The vertical alignment of @placement
 *
 * Since: 1.14
 **/
Align placement_get_valign(Placement *placement) {
  RENDERER_RETURN_VALUE_IF_INVALID(placement != NULL, ALIGN_START);

  return placement->valign;
}
