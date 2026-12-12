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

#ifndef SRC_RENDERER_VECTOR_H
#define SRC_RENDERER_VECTOR_H

#include <stdint.h>

#define VEC3F32_INIT(x, y, z)                                                  \
  {                                                                            \
    {                                                                          \
      (x), (y), (z)                                                            \
    }                                                                          \
  }
#define VEC3F32_INIT_ZERO VEC3F32_INIT(0.0, 0.0, 0.0)

typedef struct {
  float v[3];
} Vec3f32;

typedef struct {
  int32_t v[3];
} Vec3i32;

void vec3i32_sub(Vec3i32 *out, const Vec3i32 *first, const Vec3i32 *second);

void vec3i32_from_vec3f32(Vec3i32 *out, const Vec3f32 *input);

static inline int32_t vec3i32_dot_32(const Vec3i32 *vector,
                                     const Vec3i32 *first_vector) {
  return (vector->v[0] * first_vector->v[0]) +
         (vector->v[1] * first_vector->v[1]) +
         (vector->v[2] * first_vector->v[2]);
}

int64_t vec3i32_dot_64(const Vec3i32 *vector, const Vec3i32 *first_vector);

void vec3f32_copy(Vec3f32 *dest, const Vec3f32 *src);

void vec3f32_add(Vec3f32 *out, const Vec3f32 *first, const Vec3f32 *second);

void vec3f32_sub(Vec3f32 *out, const Vec3f32 *first, const Vec3f32 *second);

void vec3f32_add_from_array(Vec3f32 *accum, const Vec3f32 *vector, int n);

void vec3f32_add_to_array(Vec3f32 *vector, const Vec3f32 *input, int n);

float vec3f32_sum_to_scalar(const Vec3f32 *vector);

void vec3f32_mul_scalar(Vec3f32 *out, const Vec3f32 *input, float scalar);

float vec3f32_dot(const Vec3f32 *vector, const Vec3f32 *first_vector);

void vec3f32_hadamard(Vec3f32 *out,
                      const Vec3f32 *vector,
                      const Vec3f32 *first_vector);

float vec3f32_get_magnitude(const Vec3f32 *vector);

void vec3f32_normalize(Vec3f32 *out, const Vec3f32 *input);

void vec3f32_round(Vec3f32 *out, const Vec3f32 *input);

void vec3f32_average_array(Vec3f32 *out, const Vec3f32 *vector, int n);

#endif /* SRC_RENDERER_VECTOR_H */
