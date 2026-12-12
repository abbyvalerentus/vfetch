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

#include "frame.h"
#include <stdlib.h>
#include "internal/private.h"
#include "renderer-support.h"

/**
 * SECTION:chafa-frame
 * @title: Frame
 * @short_description: A raster image frame that can be added to a Image
 *
 * A #Frame contains the specific of a single frame of image data. It can
 * be added to a #Image.
 **/

/**
 * frame_ref:
 * @frame: Frame to add a reference to
 *
 * Adds a reference to @frame.
 *
 * Since: 1.14
 **/
void frame_ref(Frame *frame) {
  RENDERER_RETURN_IF_INVALID(frame != NULL);

  renderer_ref_add(&frame->refs);
}

/**
 * frame_unref:
 * @frame: Frame to remove a reference from
 *
 * Removes a reference from @frame. When the reference count drops to zero,
 * the frame is freed and can no longer be used.
 *
 * Since: 1.14
 **/
void frame_unref(Frame *frame) {
  RENDERER_RETURN_IF_INVALID(frame != NULL);

  if (renderer_ref_drop(&frame->refs)) {
    if (frame->data_is_owned) {
      free(frame->data);
    }
    free(frame);
  }
}
