/* -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*- */

/* Copyright (C) 2021-2025 Hans Petter Jansson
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

#include "internal/math-util.h"
#include <math.h>
#include <stdlib.h>
#include "renderer-support.h"

typedef struct {
  Align alignment;
  int spare;
} AxisAlignment;

static int align_axis(AxisAlignment axis) {
  switch (axis.alignment) {
    case ALIGN_START:
      return 0;
    case ALIGN_CENTER:
      return axis.spare / 2;
    case ALIGN_END:
      return axis.spare;
    case ALIGN_MAX:
    default:
      abort();
  }
}

PixelRect tuck_and_align(ImageLayout layout) {
  Dimensions source = layout.source;
  Dimensions destination = layout.destination;
  ImageAlignment alignment = layout.alignment;
  PixelRect rect = {0};

  switch (alignment.tuck) {
    case TUCK_STRETCH:
      rect.width = destination.width;
      rect.height = destination.height;
      break;
    case TUCK_FIT:
    case TUCK_SHRINK_TO_FIT: {
      if (alignment.tuck == TUCK_SHRINK_TO_FIT &&
          source.width <= destination.width &&
          source.height <= destination.height) {
        rect.width = source.width;
        rect.height = source.height;
        break;
      }

      const float width_scale = (float)destination.width / (float)source.width;
      const float height_scale =
          (float)destination.height / (float)source.height;
      const float scale = MIN(width_scale, height_scale);
      const float width = ceilf((float)source.width * scale);
      const float height = ceilf((float)source.height * scale);
      rect.width = (int)width;
      rect.height = (int)height;
      break;
    }
    case TUCK_MAX:
    default:
      abort();
  }

  rect.width = MIN(rect.width, destination.width);
  rect.height = MIN(rect.height, destination.height);
  rect.x = align_axis((AxisAlignment){.alignment = alignment.horizontal,
                                      .spare = destination.width - rect.width});
  rect.y =
      align_axis((AxisAlignment){.alignment = alignment.vertical,
                                 .spare = destination.height - rect.height});
  return rect;
}

int round_up_to_multiple_of(int value, int minimum) {
  value = value + minimum - 1;
  return value - (value % minimum);
}
