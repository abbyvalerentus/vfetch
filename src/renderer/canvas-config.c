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

#include "canvas-config.h"
#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h> /* memset */
#include "common.h"
#include "internal/private.h"
#include "renderer-support.h"
#include "support.h"
#include "symbol-map.h"

/**
 * SECTION:chafa-canvas-config
 * @title: CanvasConfig
 * @short_description: Describes a configuration for #Canvas
 *
 * A #CanvasConfig describes a set of parameters for #Canvas, such
 * as its geometry, color space and other output characteristics.
 *
 * To create a new #CanvasConfig, use canvas_config_new (). You
 * can then modify it using its setters, e.g.
 * canvas_config_set_canvas_mode () before assigning it to a new
 * #Canvas with canvas_new ().
 *
 * Note that it is not possible to change a canvas' configuration after
 * the canvas is created.
 **/

enum {
  INITIAL_CANVAS_COLUMNS = 80,
  INITIAL_CANVAS_ROWS = 24,
  INITIAL_ALPHA_THRESHOLD = UINT8_MAX / 2,
  ALPHA_THRESHOLD_SCALE = UINT8_MAX + 1,
  INITIAL_FOREGROUND_RGB = (1 << 24) - 1,
};

static const float INITIAL_RENDER_WORK = 0.5F;

/* Private */

void canvas_config_init(CanvasConfig *canvas_config) {
  RENDERER_RETURN_IF_INVALID(canvas_config != NULL);

  memset(canvas_config, 0, sizeof(*canvas_config));
  canvas_config->refs = 1;

  canvas_config->canvas_mode = CANVAS_MODE_TRUECOLOR;
  canvas_config->color_extractor = COLOR_EXTRACTOR_AVERAGE;
  canvas_config->color_space = COLOR_SPACE_RGB;
  canvas_config->pixel_mode = PIXEL_MODE_SYMBOLS;
  canvas_config->width = INITIAL_CANVAS_COLUMNS;
  canvas_config->height = INITIAL_CANVAS_ROWS;
  canvas_config->cell_width = SYMBOL_WIDTH_PIXELS;
  canvas_config->cell_height = SYMBOL_HEIGHT_PIXELS;
  canvas_config->dither_mode = DITHER_MODE_NONE;
  canvas_config->dither_grain_width = 4;
  canvas_config->dither_grain_height = 4;
  canvas_config->dither_intensity = 1.0F;
  canvas_config->fg_color_packed_rgb = INITIAL_FOREGROUND_RGB;
  canvas_config->bg_color_packed_rgb = 0x000000;
  canvas_config->alpha_threshold = INITIAL_ALPHA_THRESHOLD;
  canvas_config->work_factor = INITIAL_RENDER_WORK;
  canvas_config->preprocessing_enabled = true;
  canvas_config->optimizations = OPTIMIZATION_ALL;
  canvas_config->fg_only_enabled = false;

  symbol_map_init(&canvas_config->symbol_map);
  symbol_map_add_by_tags(&canvas_config->symbol_map, SYMBOL_TAG_BLOCK);
  symbol_map_add_by_tags(&canvas_config->symbol_map, SYMBOL_TAG_BORDER);
  symbol_map_add_by_tags(&canvas_config->symbol_map, SYMBOL_TAG_SPACE);
  symbol_map_remove_by_tags(&canvas_config->symbol_map, SYMBOL_TAG_WIDE);

  symbol_map_init(&canvas_config->fill_symbol_map);
}

void canvas_config_deinit(CanvasConfig *canvas_config) {
  RENDERER_RETURN_IF_INVALID(canvas_config != NULL);

  symbol_map_deinit(&canvas_config->symbol_map);
  symbol_map_deinit(&canvas_config->fill_symbol_map);
}

void canvas_config_copy_contents(CanvasConfig *dest, const CanvasConfig *src) {
  RENDERER_RETURN_IF_INVALID(dest != NULL);
  RENDERER_RETURN_IF_INVALID(src != NULL);

  renderer_ref_copy(dest, src, sizeof(*dest));
  symbol_map_copy_contents(&dest->symbol_map, &src->symbol_map);
  symbol_map_copy_contents(&dest->fill_symbol_map, &src->fill_symbol_map);
  dest->refs = 1;
}

unsigned int canvas_config_symbol_work(const CanvasConfig *config) {
  const float work_scale = 10.0F;
  const float rounding_offset = 0.5F;
  const unsigned int work =
      (unsigned int)((config->work_factor * work_scale) + rounding_offset);
  /* Zero and one both use nearest-neighbor scaling and one candidate.
   * At the upper bound, additional work cannot extend an exhaustive search. */
  return CLAMP(work, 1U, (unsigned int)EXHAUSTIVE_SEARCH_MIN_WORK);
}

static void append_glyphs(StringBuffer *settings, SymbolMap *map) {
  symbol_map_prepare(map);
  /* The built-in glyphs are fixed for this cache version. Preserve the
   * renderer's order, which can break ties between candidate glyphs. */
  string_append_format(settings, "n%d:", map->n_symbols);
  for (int index = 0; index < map->n_symbols; ++index) {
    string_append_format(settings, "%" PRIx32 ",", map->symbols[index].c);
  }
  string_append_format(settings, "w%d:", map->n_symbols2);
  for (int index = 0; index < map->n_symbols2; ++index) {
    string_append_format(
        settings, "%" PRIx32 ",", map->symbols2[index].sym[0].c);
  }
}

static void append_symbol_settings(CanvasConfig *config,
                                   StringBuffer *settings) {
  const CanvasMode mode = config->canvas_mode;
  const bool foreground_only = mode == CANVAS_MODE_FGBG;
  const bool fixed_colors = foreground_only || (mode == CANVAS_MODE_FGBG_BGFG &&
                                                config->fg_only_enabled);
  const bool preprocess =
      config->preprocessing_enabled &&
      (mode == CANVAS_MODE_INDEXED_8 || mode == CANVAS_MODE_INDEXED_16 ||
       mode == CANVAS_MODE_INDEXED_16_8 || mode == CANVAS_MODE_FGBG ||
       mode == CANVAS_MODE_FGBG_BGFG);
  const Optimizations encode_flags =
      foreground_only
          ? OPTIMIZATION_REPEAT_CELLS
          : (OPTIMIZATION_REUSE_ATTRIBUTES | OPTIMIZATION_REPEAT_CELLS);
  const ColorExtractor extractor =
      fixed_colors ? COLOR_EXTRACTOR_AVERAGE : config->color_extractor;
  string_append_format(settings,
                       "symbols:%d:%d:%d:%u:%" PRIu32 ";",
                       (int)extractor,
                       preprocess,
                       mode != CANVAS_MODE_FGBG && config->fg_only_enabled,
                       canvas_config_symbol_work(config),
                       config->optimizations & encode_flags);
  append_glyphs(settings, &config->symbol_map);
  append_glyphs(settings, &config->fill_symbol_map);
}

static CanvasMode sixel_palette_mode(CanvasMode mode) {
  if (mode == CANVAS_MODE_INDEXED_16_8) {
    return CANVAS_MODE_INDEXED_16;
  }
  if (mode == CANVAS_MODE_FGBG_BGFG) {
    return CANVAS_MODE_FGBG;
  }
  return mode;
}

static void append_palette_settings(const CanvasConfig *config,
                                    StringBuffer *settings) {
  const bool symbols = config->pixel_mode == PIXEL_MODE_SYMBOLS;
  const CanvasMode mode =
      symbols ? config->canvas_mode : sixel_palette_mode(config->canvas_mode);
  const bool truecolor_symbols = symbols && mode == CANVAS_MODE_TRUECOLOR;
  const ColorSpace space =
      truecolor_symbols ? COLOR_SPACE_RGB : config->color_space;
  DitherMode dither = config->dither_mode;
  if (truecolor_symbols ||
      (config->dither_intensity <= 0.0F && dither != DITHER_MODE_DIFFUSION)) {
    dither = DITHER_MODE_NONE;
  }
  const uint32_t foreground =
      symbols || mode == CANVAS_MODE_FGBG ? config->fg_color_packed_rgb : 0U;
  string_append_format(settings,
                       "palette:%d:%d:%d:%" PRIx32 ";",
                       (int)mode,
                       (int)space,
                       (int)dither,
                       foreground);
  if (!symbols && mode == CANVAS_MODE_TRUECOLOR) {
    string_append_format(
        settings, "palette-work:%a;", (double)config->work_factor);
  }
  if (dither != DITHER_MODE_NONE) {
    const bool pixel_diffusion = !symbols && dither == DITHER_MODE_DIFFUSION;
    const float intensity = dither == DITHER_MODE_DIFFUSION
                                ? fminf(config->dither_intensity, 1.0F)
                                : config->dither_intensity;
    string_append_format(settings,
                         "dither:%d:%d:%a;",
                         pixel_diffusion ? 0 : config->dither_grain_width,
                         pixel_diffusion ? 0 : config->dither_grain_height,
                         (double)fmaxf(intensity, 0.0F));
  }
}

void canvas_config_append_cache_settings(CanvasConfig *config,
                                         StringBuffer *settings,
                                         bool apply_alpha_cutoff) {
  const PixelMode mode = config->pixel_mode;
  const bool symbols = mode == PIXEL_MODE_SYMBOLS;
  const bool sixels = mode == PIXEL_MODE_SIXELS;
  const int cutoff =
      !symbols && apply_alpha_cutoff && config->alpha_threshold > 1
          ? config->alpha_threshold
          : 0;
  /* Kitty and iTerm2 only use the threshold to decide the background alpha.
   * The optional pre-render pixel cutoff is keyed independently. */
  const int threshold = symbols || sixels ? config->alpha_threshold
                                          : (config->alpha_threshold < 1);
  string_append_format(settings,
                       "canvas:%d:%d:%d:%" PRIx32 ";",
                       (int)mode,
                       threshold,
                       cutoff,
                       config->bg_color_packed_rgb);
  if (sixels || mode == PIXEL_MODE_KITTY) {
    string_append_format(settings, "passthrough:%d;", (int)config->passthrough);
  }
  if (symbols || sixels) {
    append_palette_settings(config, settings);
  }
  if (symbols) {
    append_symbol_settings(config, settings);
  }
}

/* Public */

/**
 * canvas_config_new:
 *
 * Creates a new #CanvasConfig with default settings. This
 * object can later be used in the creation of a #Canvas.
 *
 * Returns: The new #CanvasConfig
 **/
CanvasConfig *canvas_config_new(void) {
  CanvasConfig *canvas_config = NULL;

  canvas_config = allocate_array((size_t)(1), sizeof(CanvasConfig), false);
  canvas_config_init(canvas_config);
  return canvas_config;
}

/**
 * canvas_config_unref:
 * @config: #CanvasConfig to remove a reference from.
 *
 * Removes a reference from @config.
 **/
void canvas_config_unref(CanvasConfig *config) {
  RENDERER_RETURN_IF_INVALID(config != NULL);

  if (renderer_ref_drop(&config->refs)) {
    canvas_config_deinit(config);
    free(config);
  }
}

/**
 * canvas_config_set_geometry:
 * @config: A #CanvasConfig
 * @dimensions: The requested width and height
 *
 * Sets @config's width and height in character cells to @dimensions.
 **/
void canvas_config_set_geometry(CanvasConfig *config, Dimensions dimensions) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(dimensions.width > 0);
  RENDERER_RETURN_IF_INVALID(dimensions.height > 0);

  config->width = dimensions.width;
  config->height = dimensions.height;
}

/**
 * canvas_config_set_cell_geometry:
 * @config: A #CanvasConfig
 * @cell: The requested width and height
 *
 * Sets @config's cell width and height in pixels to @cell.
 *
 * Since: 1.4
 **/
void canvas_config_set_cell_geometry(CanvasConfig *config, Dimensions cell) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(cell.width > 0);
  RENDERER_RETURN_IF_INVALID(cell.height > 0);

  config->cell_width = cell.width;
  config->cell_height = cell.height;
}

/**
 * canvas_config_get_canvas_mode:
 * @config: A #CanvasConfig
 *
 * Returns @config's #CanvasMode. This determines how colors (and
 * color control codes) are used in the output.
 *
 * Returns: The #CanvasMode.
 **/
CanvasMode canvas_config_get_canvas_mode(const CanvasConfig *config) {
  RENDERER_RETURN_VALUE_IF_INVALID(config != NULL, CANVAS_MODE_TRUECOLOR);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&config->refs),
                                   CANVAS_MODE_TRUECOLOR);

  return config->canvas_mode;
}

/**
 * canvas_config_set_canvas_mode:
 * @config: A #CanvasConfig
 * @mode: A #CanvasMode
 *
 * Sets @config's stored #CanvasMode to @mode. This determines how
 * colors (and color control codes) are used in the output.
 **/
void canvas_config_set_canvas_mode(CanvasConfig *config, CanvasMode mode) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(mode < CANVAS_MODE_MAX);

  config->canvas_mode = mode;
}

/**
 * canvas_config_set_color_extractor:
 * @config: A #CanvasConfig
 * @color_extractor: A #ColorExtractor
 *
 * Sets @config's stored #ColorExtractor to @color_extractor. This
 * determines how colors are approximated in character symbol output.
 *
 * Since: 1.4
 **/
void canvas_config_set_color_extractor(CanvasConfig *config,
                                       ColorExtractor color_extractor) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(color_extractor < COLOR_EXTRACTOR_MAX);

  config->color_extractor = color_extractor;
}

/**
 * canvas_config_set_color_space:
 * @config: A #CanvasConfig
 * @color_space: A #ColorSpace
 *
 * Sets @config's stored #ColorSpace to @color_space.
 **/
void canvas_config_set_color_space(CanvasConfig *config,
                                   ColorSpace color_space) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(color_space < COLOR_SPACE_MAX);

  config->color_space = color_space;
}

/**
 * canvas_config_set_symbol_map:
 * @config: A #CanvasConfig
 * @symbol_map: A #SymbolMap
 *
 * Assigns a copy of @symbol_map to @config.
 **/
void canvas_config_set_symbol_map(CanvasConfig *config,
                                  const SymbolMap *symbol_map) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  symbol_map_deinit(&config->symbol_map);
  symbol_map_copy_contents(&config->symbol_map, symbol_map);
}

/**
 * canvas_config_set_fill_symbol_map:
 * @config: A #CanvasConfig
 * @fill_symbol_map: A #SymbolMap
 *
 * Assigns a copy of @fill_symbol_map to @config.
 **/
void canvas_config_set_fill_symbol_map(CanvasConfig *config,
                                       const SymbolMap *fill_symbol_map) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  symbol_map_deinit(&config->fill_symbol_map);
  symbol_map_copy_contents(&config->fill_symbol_map, fill_symbol_map);
}

/**
 * canvas_config_get_transparency_threshold:
 * @config: A #CanvasConfig
 *
 * Returns the threshold above which full transparency will be used.
 *
 * Returns: The transparency threshold [0.0 - 1.0]
 **/
float canvas_config_get_transparency_threshold(const CanvasConfig *config) {
  RENDERER_RETURN_VALUE_IF_INVALID(config != NULL, 0.0);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&config->refs), 0.0);

  return (float)(1.0 -
                 (config->alpha_threshold / (double)ALPHA_THRESHOLD_SCALE));
}

/**
 * canvas_config_set_transparency_threshold:
 * @config: A #CanvasConfig
 * @alpha_threshold: The transparency threshold [0.0 - 1.0].
 *
 * Sets the threshold above which full transparency will be used.
 **/
void canvas_config_set_transparency_threshold(CanvasConfig *config,
                                              float alpha_threshold) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(alpha_threshold >= 0.0F);
  RENDERER_RETURN_IF_INVALID(alpha_threshold <= 1.0F);

  /* Invert the scale; internally it's more like an opacity threshold */
  config->alpha_threshold =
      (int)((float)ALPHA_THRESHOLD_SCALE * (1.0F - alpha_threshold));
}

/**
 * canvas_config_get_fg_color:
 * @config: A #CanvasConfig
 *
 * Gets the assumed foreground color of the output device. This is used to
 * determine how to apply the foreground pen in FGBG modes.
 *
 * Returns: Foreground color as packed RGB triplet
 **/
uint32_t canvas_config_get_fg_color(const CanvasConfig *config) {
  RENDERER_RETURN_VALUE_IF_INVALID(config != NULL, 0);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&config->refs), 0);

  return config->fg_color_packed_rgb;
}

/**
 * canvas_config_set_fg_color:
 * @config: A #CanvasConfig
 * @fg_color_packed_rgb: Foreground color as packed RGB triplet
 *
 * Sets the assumed foreground color of the output device. This is used to
 * determine how to apply the foreground pen in FGBG modes.
 **/
void canvas_config_set_fg_color(CanvasConfig *config,
                                uint32_t fg_color_packed_rgb) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  config->fg_color_packed_rgb = fg_color_packed_rgb;
}

/**
 * canvas_config_set_bg_color:
 * @config: A #CanvasConfig
 * @bg_color_packed_rgb: Background color as packed RGB triplet
 *
 * Sets the assumed background color of the output device. This is used to
 * determine how to apply the background and transparency pens in FGBG modes,
 * and will also be substituted for partial transparency.
 **/
void canvas_config_set_bg_color(CanvasConfig *config,
                                uint32_t bg_color_packed_rgb) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  config->bg_color_packed_rgb = bg_color_packed_rgb;
}

/**
 * canvas_config_set_work_factor:
 * @config: A #CanvasConfig
 * @work_factor: Work factor [0.0 - 1.0]
 *
 * Sets the work/quality tradeoff factor. A higher value means more time
 * and memory will be spent towards a higher quality output.
 **/
void canvas_config_set_work_factor(CanvasConfig *config, float work_factor) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(work_factor >= 0.0F && work_factor <= 1.0F);

  config->work_factor = work_factor;
}

/**
 * canvas_config_get_preprocessing_enabled:
 * @config: A #CanvasConfig
 *
 * Queries whether automatic image preprocessing is enabled. This allows
 * Chafa to boost contrast and saturation in an attempt to improve
 * legibility. The type of preprocessing applied (if any) depends on the
 * canvas mode.
 *
 * Returns: Whether automatic preprocessing is enabled
 **/
bool canvas_config_get_preprocessing_enabled(const CanvasConfig *config) {
  RENDERER_RETURN_VALUE_IF_INVALID(config != NULL, false);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&config->refs), false);

  return config->preprocessing_enabled;
}

/**
 * canvas_config_set_preprocessing_enabled:
 * @config: A #CanvasConfig
 * @preprocessing_enabled: Whether automatic preprocessing should be enabled
 *
 * Indicates whether automatic image preprocessing should be enabled. This
 * allows Chafa to boost contrast and saturation in an attempt to improve
 * legibility. The type of preprocessing applied (if any) depends on the
 * canvas mode.
 **/
void canvas_config_set_preprocessing_enabled(CanvasConfig *config,
                                             bool preprocessing_enabled) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  config->preprocessing_enabled = preprocessing_enabled;
}

/**
 * canvas_config_set_dither_mode:
 * @config: A #CanvasConfig
 * @dither_mode: A #DitherMode
 *
 * Sets @config's stored #DitherMode to @dither_mode.
 *
 * Since: 1.2
 **/
void canvas_config_set_dither_mode(CanvasConfig *config,
                                   DitherMode dither_mode) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(dither_mode < DITHER_MODE_MAX);

  config->dither_mode = dither_mode;
}

/**
 * canvas_config_set_dither_grain_size:
 * @config: A #CanvasConfig
 * @grain: The requested width and height
 *
 * Sets @config's stored dither grain size to @grain pixels. These
 * values can be 1, 2, 4 or 8. 8 corresponds to the size of an entire
 * character cell. The default is 4 pixels by 4 pixels.
 *
 * Since: 1.2
 **/
void canvas_config_set_dither_grain_size(CanvasConfig *config,
                                         Dimensions grain) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(grain.width == 1 || grain.width == 2 ||
                             grain.width == 4 || grain.width == 8);
  RENDERER_RETURN_IF_INVALID(grain.height == 1 || grain.height == 2 ||
                             grain.height == 4 || grain.height == 8);

  config->dither_grain_width = grain.width;
  config->dither_grain_height = grain.height;
}

/**
 * canvas_config_set_dither_intensity:
 * @config: A #CanvasConfig
 * @intensity: Desired relative dithering intensity
 *
 * Sets @config's stored relative intensity of the dithering pattern applied
 * during image conversion. 1.0 is the default, corresponding to a moderate
 * intensity. Possible values range from 0.0 to infinity, but in practice,
 * values above 10.0 are rarely useful.
 *
 * Since: 1.2
 **/
void canvas_config_set_dither_intensity(CanvasConfig *config, float intensity) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(intensity >= 0.0F);

  config->dither_intensity = intensity;
}

/**
 * canvas_config_set_pixel_mode:
 * @config: A #CanvasConfig
 * @pixel_mode: A #PixelMode
 *
 * Sets @config's stored #PixelMode to @pixel_mode. This determines
 * how pixel graphics are rendered in the output.
 *
 * Since: 1.4
 **/
void canvas_config_set_pixel_mode(CanvasConfig *config, PixelMode pixel_mode) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));
  RENDERER_RETURN_IF_INVALID(pixel_mode < PIXEL_MODE_MAX);

  config->pixel_mode = pixel_mode;
}

/**
 * canvas_config_set_optimizations:
 * @config: A #CanvasConfig
 * @optimizations: A combination of #Optimizations flags
 *
 * Sets @config's stored optimization flags. When enabled, these may produce
 * more compact output at the cost of reduced compatibility and increased CPU
 * use. Output quality is unaffected.
 *
 * Since: 1.6
 **/
void canvas_config_set_optimizations(CanvasConfig *config,
                                     Optimizations optimizations) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  config->optimizations = optimizations;
}

/**
 * canvas_config_get_fg_only_enabled:
 * @config: A #CanvasConfig
 *
 * Queries whether to use foreground colors only, leaving the background
 * unmodified in the canvas output. This is relevant only when the
 * #PixelMode is set to #PIXEL_MODE_SYMBOLS.
 *
 * When this is set, the canvas will emit escape codes to set the foreground
 * color only.
 *
 * Returns: %true if using foreground colors only, %false otherwise.
 *
 * Since: 1.8
 **/
bool canvas_config_get_fg_only_enabled(const CanvasConfig *config) {
  RENDERER_RETURN_VALUE_IF_INVALID(config != NULL, OPTIMIZATION_NONE);
  RENDERER_RETURN_VALUE_IF_INVALID(renderer_ref_live(&config->refs),
                                   OPTIMIZATION_NONE);

  return config->fg_only_enabled;
}

/**
 * canvas_config_set_fg_only_enabled:
 * @config: A #CanvasConfig
 * @fg_only_enabled: Whether to use foreground colors only
 *
 * Indicates whether to use foreground colors only, leaving the background
 * unmodified in the canvas output. This is relevant only when the
 * #PixelMode is set to #PIXEL_MODE_SYMBOLS.
 *
 * When this is set, the canvas will emit escape codes to set the foreground
 * color only.
 *
 * Since: 1.8
 **/
void canvas_config_set_fg_only_enabled(CanvasConfig *config,
                                       bool fg_only_enabled) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  config->fg_only_enabled = fg_only_enabled;
}

/**
 * canvas_config_set_passthrough:
 * @config: A #CanvasConfig
 * @passthrough: A #Passthrough value
 *
 * Indicates which passthrough mode to use. This defaults to
 * #PASSTHROUGH_NONE.
 *
 * Passthrough is needed to transmit certain escape codes to the outer terminal
 * when running in an inner terminal environment like tmux. When enabled, this
 * will happen automatically as needed, dictated by information contained in a
 * #TermInfo.
 *
 * Since: 1.14
 **/
void canvas_config_set_passthrough(CanvasConfig *config,
                                   Passthrough passthrough) {
  RENDERER_RETURN_IF_INVALID(config != NULL);
  RENDERER_RETURN_IF_INVALID(renderer_ref_live(&config->refs));

  config->passthrough = passthrough;
}
