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

#include "internal/pca.h"
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h> /* memcpy */
#include "support.h"

enum { PCA_POWER_MAX_ITERATIONS = 1000 };
#define PCA_POWER_MIN_ERROR 0.0001f
static const Vec3f32 PCA_START_VECTOR = VEC3F32_INIT(0.11F, 0.23F, 0.51F);

static float
pca_converge(const Vec3f32 *vecs_in, int n_vecs, Vec3f32 *eigenvector_out) {
  Vec3f32 result = PCA_START_VECTOR;
  float eigenvalue = 0.0F;
  int element_index = 0;
  int inner_index = 0;

  /* Power iteration */

  /* FIXME: r should probably be random, and we should try again
   * if we pick a bad one */

  vec3f32_normalize(&result, &result);

  for (inner_index = 0; inner_index < PCA_POWER_MAX_ITERATIONS; inner_index++) {
    Vec3f32 sample = VEC3F32_INIT_ZERO;
    Vec3f32 temporary;
    float err = NAN;

    for (element_index = 0; element_index < n_vecs; element_index++) {
      float projection = NAN;

      projection = vec3f32_dot(&vecs_in[element_index], &result);
      vec3f32_mul_scalar(&temporary, &vecs_in[element_index], projection);
      vec3f32_add(&sample, &sample, &temporary);
    }

    eigenvalue = vec3f32_dot(&result, &sample);

    vec3f32_mul_scalar(&temporary, &result, eigenvalue);
    vec3f32_sub(&temporary, &temporary, &sample);
    err = vec3f32_get_magnitude(&temporary);

    vec3f32_copy(&result, &sample);
    vec3f32_normalize(&result, &result);

    if (err < PCA_POWER_MIN_ERROR) {
      break;
    }
  }

  vec3f32_copy(eigenvector_out, &result);
  return eigenvalue;
}

static void pca_deflate(Vec3f32 *vecs, int n_vecs, const Vec3f32 *eigenvector) {
  int element_index = 0;

  /* Calculate scores, reconstruct with scores and eigenvector,
   * then subtract from original vectors to generate residuals.
   * We should be able to get the next component from those. */

  for (element_index = 0; element_index < n_vecs; element_index++) {
    Vec3f32 temporary;
    float score = NAN;

    score = vec3f32_dot(&vecs[element_index], eigenvector);
    vec3f32_mul_scalar(&temporary, eigenvector, score);
    vec3f32_sub(&vecs[element_index], &vecs[element_index], &temporary);
  }
}

/**
 * vec3f32_array_compute_pca:
 * @input: Input vectors and their count
 * @n_components: Number of components to compute (1 or 2)
 * @eigenvectors_out: Pointer to array to store n_components eigenvectors in, or
 * NULL
 * @eigenvalues_out: Pointer to array to store n_components eigenvalues in, or
 * NULL
 * @average_out: Pointer to a vector to store array average (for centering), or
 * NULL
 *
 * Compute principal components from an array of 3D vectors. This
 * implementation is naive and probably not that fast, but it should
 * be good enough for our purposes.
 **/
void vec3f32_array_compute_pca(PcaInput input,
                               int n_components,
                               Vec3f32 *eigenvectors_out,
                               float *eigenvalues_out,
                               Vec3f32 *average_out) {
  Vec3f32 *vectors = NULL;
  Vec3f32 average;
  Vec3f32 temporary = VEC3F32_INIT_ZERO;
  float eigenvalue = 0.0F;
  int element_index = 0;
  int n_vecs = input.count;

  vectors =
      allocate_array(((unsigned long)(n_vecs) * sizeof(Vec3f32)), 1U, false);
  memcpy(vectors, input.vectors, (unsigned long)(n_vecs) * sizeof(Vec3f32));

  /* Calculate average */

  vec3f32_average_array(&average, vectors, n_vecs);

  /* Recenter around average */

  vec3f32_sub(&temporary, &temporary, &average);
  vec3f32_add_to_array(vectors, &temporary, n_vecs);

  /* Compute principal components */

  for (element_index = 0;;) {
    eigenvalue = pca_converge(vectors, n_vecs, &temporary);

    if (eigenvectors_out) {
      vec3f32_copy(eigenvectors_out, &temporary);
      eigenvectors_out++;
    }

    if (eigenvalues_out) {
      *eigenvalues_out = eigenvalue;
      eigenvalues_out++;
    }

    if (++element_index >= n_components) {
      break;
    }

    pca_deflate(vectors, n_vecs, &temporary);
  }

  if (average_out) {
    vec3f32_copy(average_out, &average);
  }

  free(vectors);
}
