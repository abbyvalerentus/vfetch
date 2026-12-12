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

#include "internal/vector.h"
#include <math.h>

void vec3f32_add(Vec3f32 *out, const Vec3f32 *first, const Vec3f32 *second) {
  out->v[0] = first->v[0] + second->v[0];
  out->v[1] = first->v[1] + second->v[1];
  out->v[2] = first->v[2] + second->v[2];
}

void vec3f32_add_from_array(Vec3f32 *accum, const Vec3f32 *vector, int n) {
  int element_index = 0;

  for (element_index = 0; element_index < n; element_index++) {
    vec3f32_add(accum, accum, &vector[element_index]);
  }
}

void vec3f32_add_to_array(Vec3f32 *vector, const Vec3f32 *input, int n) {
  int element_index = 0;

  for (element_index = 0; element_index < n; element_index++) {
    vec3f32_add(&vector[element_index], &vector[element_index], input);
  }
}

void vec3f32_average_array(Vec3f32 *out, const Vec3f32 *vector, int n) {
  *out = (Vec3f32)VEC3F32_INIT_ZERO;
  vec3f32_add_from_array(out, vector, n);
  vec3f32_mul_scalar(out, out, 1.0F / (float)n);
}

void vec3f32_copy(Vec3f32 *dest, const Vec3f32 *src) {
  *dest = *src;
}

float vec3f32_dot(const Vec3f32 *vector, const Vec3f32 *first_vector) {
  return (vector->v[0] * first_vector->v[0]) +
         (vector->v[1] * first_vector->v[1]) +
         (vector->v[2] * first_vector->v[2]);
}

float vec3f32_get_magnitude(const Vec3f32 *vector) {
  return sqrtf((vector->v[0] * vector->v[0]) + (vector->v[1] * vector->v[1]) +
               (vector->v[2] * vector->v[2]));
}

void vec3f32_hadamard(Vec3f32 *out,
                      const Vec3f32 *vector,
                      const Vec3f32 *first_vector) {
  out->v[0] = vector->v[0] * first_vector->v[0];
  out->v[1] = vector->v[1] * first_vector->v[1];
  out->v[2] = vector->v[2] * first_vector->v[2];
}

void vec3f32_mul_scalar(Vec3f32 *out, const Vec3f32 *input, float scalar) {
  out->v[0] = input->v[0] * scalar;
  out->v[1] = input->v[1] * scalar;
  out->v[2] = input->v[2] * scalar;
}

void vec3f32_normalize(Vec3f32 *out, const Vec3f32 *input) {
  float mag = NAN;
  float scalar = NAN;

  mag = vec3f32_get_magnitude(input);
  if (mag <= 0.0F) {
    /* Normalize zero-length to (0,0,0) */
    out->v[0] = out->v[1] = out->v[2] = .0f;
    return;
  }

  scalar = 1.0F / mag;
  out->v[0] = input->v[0] * scalar;
  out->v[1] = input->v[1] * scalar;
  out->v[2] = input->v[2] * scalar;
}

void vec3f32_round(Vec3f32 *out, const Vec3f32 *input) {
  out->v[0] = rintf(input->v[0]);
  out->v[1] = rintf(input->v[1]);
  out->v[2] = rintf(input->v[2]);
}

void vec3f32_sub(Vec3f32 *out, const Vec3f32 *first, const Vec3f32 *second) {
  out->v[0] = first->v[0] - second->v[0];
  out->v[1] = first->v[1] - second->v[1];
  out->v[2] = first->v[2] - second->v[2];
}

float vec3f32_sum_to_scalar(const Vec3f32 *vector) {
  return vector->v[0] + vector->v[1] + vector->v[2];
}

int64_t vec3i32_dot_64(const Vec3i32 *vector, const Vec3i32 *first_vector) {
  return ((int64_t)vector->v[0] * first_vector->v[0]) +
         ((int64_t)vector->v[1] * first_vector->v[1]) +
         ((int64_t)vector->v[2] * first_vector->v[2]);
}

void vec3i32_from_vec3f32(Vec3i32 *out, const Vec3f32 *input) {
  /* lrintf() rounding can be extremely slow, so use this function
   * sparingly. We use tricks to make GCC emit cvtss2si instructions
   * ("-fno-math-errno -fno-trapping-math", or simply "-ffast-math"),
   * but Clang apparently cannot be likewise persuaded.
   *
   * Clang _does_ like rounding with SSE 4.1, but that's not something
   * we can enable by default. */

  out->v[0] = (int32_t)lrintf(input->v[0]);
  out->v[1] = (int32_t)lrintf(input->v[1]);
  out->v[2] = (int32_t)lrintf(input->v[2]);
}

void vec3i32_sub(Vec3i32 *out, const Vec3i32 *first, const Vec3i32 *second) {
  out->v[0] = first->v[0] - second->v[0];
  out->v[1] = first->v[1] - second->v[1];
  out->v[2] = first->v[2] - second->v[2];
}
