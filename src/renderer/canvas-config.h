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

#ifndef SRC_RENDERER_CANVAS_CONFIG_H
#define SRC_RENDERER_CANVAS_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include "common.h"
#include "support.h"
#include "symbol-map.h"

/* Canvas config */

typedef struct CanvasConfig CanvasConfig;
typedef struct {
  int width;
  int height;
} Dimensions;

CanvasConfig *canvas_config_new(void);
void canvas_config_unref(CanvasConfig *config);

void canvas_config_set_geometry(CanvasConfig *config, Dimensions dimensions);

void canvas_config_set_cell_geometry(CanvasConfig *config, Dimensions cell);

CanvasMode canvas_config_get_canvas_mode(const CanvasConfig *config);
void canvas_config_set_canvas_mode(CanvasConfig *config, CanvasMode mode);

void canvas_config_set_color_extractor(CanvasConfig *config,
                                       ColorExtractor color_extractor);

void canvas_config_set_color_space(CanvasConfig *config,
                                   ColorSpace color_space);

void canvas_config_set_symbol_map(CanvasConfig *config,
                                  const SymbolMap *symbol_map);

void canvas_config_set_fill_symbol_map(CanvasConfig *config,
                                       const SymbolMap *fill_symbol_map);

float canvas_config_get_transparency_threshold(const CanvasConfig *config);
void canvas_config_set_transparency_threshold(CanvasConfig *config,
                                              float alpha_threshold);

uint32_t canvas_config_get_fg_color(const CanvasConfig *config);
void canvas_config_set_fg_color(CanvasConfig *config,
                                uint32_t fg_color_packed_rgb);

void canvas_config_set_bg_color(CanvasConfig *config,
                                uint32_t bg_color_packed_rgb);

void canvas_config_set_work_factor(CanvasConfig *config, float work_factor);

bool canvas_config_get_preprocessing_enabled(const CanvasConfig *config);
void canvas_config_set_preprocessing_enabled(CanvasConfig *config,
                                             bool preprocessing_enabled);

void canvas_config_set_dither_mode(CanvasConfig *config,
                                   DitherMode dither_mode);

void canvas_config_set_dither_grain_size(CanvasConfig *config,
                                         Dimensions grain);

void canvas_config_set_dither_intensity(CanvasConfig *config, float intensity);

void canvas_config_set_pixel_mode(CanvasConfig *config, PixelMode pixel_mode);

void canvas_config_set_optimizations(CanvasConfig *config,
                                     Optimizations optimizations);

bool canvas_config_get_fg_only_enabled(const CanvasConfig *config);

void canvas_config_set_fg_only_enabled(CanvasConfig *config,
                                       bool fg_only_enabled);

void canvas_config_set_passthrough(CanvasConfig *config,
                                   Passthrough passthrough);

void canvas_config_append_cache_settings(CanvasConfig *config,
                                         StringBuffer *settings,
                                         bool apply_alpha_cutoff);

#endif /* SRC_RENDERER_CANVAS_CONFIG_H */
