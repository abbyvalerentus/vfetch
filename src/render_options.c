/* SPDX-License-Identifier: Unlicense */

#include "render_options.h"
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>
#include "common.h"
#include "config.h"
#include "support.h"
#include "symbol-map.h"

static DitherMode dither_mode(const char *value) {
  if (strcmp(value, "none") == 0) {
    return DITHER_MODE_NONE;
  }
  if (strcmp(value, "bayer4") == 0 || strcmp(value, "bayer") == 0 ||
      strcmp(value, "ordered") == 0) {
    return DITHER_MODE_ORDERED;
  }
  if (strcmp(value, "floyd-steinberg") == 0 || strcmp(value, "fs") == 0 ||
      strcmp(value, "diffusion") == 0) {
    return DITHER_MODE_DIFFUSION;
  }
  if (strcmp(value, "noise") == 0) {
    return DITHER_MODE_NOISE;
  }
  return DITHER_MODE_MAX;
}

static bool is_grain_size(const char *value) {
  return strlen(value) == 3 && value[1] == 'x' && strchr("1248", value[0]) &&
         strchr("1248", value[2]);
}

static bool read_decimal(const char *value, double limit, float *out) {
  char *end = NULL;
  double parsed = ascii_parse_double(value, &end);
  const char *dot = strchr(value, '.');
  if (end == value || *end != '\0' ||
      strspn(value, "0123456789+.") != strlen(value) ||
      (dot && strlen(dot + 1) > 2) || !isfinite(parsed) || parsed < 0.0 ||
      parsed > limit) {
    return false;
  }
  *out = (float)parsed;
  return true;
}

static int optimization_mode(const char *value) {
  if (strcmp(value, "all") == 0) {
    return OPTIMIZATION_ALL;
  }
  if (strcmp(value, "none") == 0) {
    return OPTIMIZATION_NONE;
  }
  char **parts = string_split(value, ",", -1);
  int flags = 0;
  bool valid = parts[0] != NULL;
  for (size_t index = 0; valid && parts[index]; index++) {
    if (strcmp(parts[index], "reuse-attributes") == 0) {
      flags |= OPTIMIZATION_REUSE_ATTRIBUTES;
    } else if (strcmp(parts[index], "repeat-cells") == 0) {
      flags |= OPTIMIZATION_REPEAT_CELLS;
    } else if (strcmp(parts[index], "skip-cells") == 0) {
      flags |= OPTIMIZATION_SKIP_CELLS;
    } else {
      valid = false;
    }
  }
  strings_free(parts);
  return valid ? flags : -1;
}

static bool valid_fill_selectors(const char *value) {
  SymbolMap *map = symbol_map_new();
  bool valid = symbol_map_apply_selectors(map, value, NULL);
  symbol_map_unref(map);
  return valid;
}

typedef struct RenderOptionValue {
  const char *key;
  const char *value;
} RenderOptionValue;

static const char *render_number_error(RenderOptionValue option) {
  const char *key = option.key;
  const char *value = option.value;
  if (strcmp(key, "--dither-mode") == 0) {
    return dither_mode(value) != DITHER_MODE_MAX
               ? NULL
               : "Choose none, bayer4, floyd-steinberg, or noise.";
  }
  if (strcmp(key, "--dither-grain") == 0) {
    return is_grain_size(value)
               ? NULL
               : "Use WxH with each dimension set to 1, 2, 4, or 8.";
  }
  if (strcmp(key, "--dither-intensity") == 0) {
    float parsed = 0.0F;
    return read_decimal(value, (double)FLT_MAX, &parsed)
               ? NULL
               : "Use a finite non-negative decimal with up to two decimal "
                 "places.";
  }
  if (strcmp(key, "--alpha-threshold") == 0 ||
      strcmp(key, "--threshold") == 0) {
    float parsed = 0.0F;
    return read_decimal(value, 1.0, &parsed)
               ? NULL
               : "Use a decimal from 0 to 1 inclusive with up to two decimal "
                 "places.";
  }
  if (strcmp(key, "--work") == 0) {
    return strlen(value) == 1 && value[0] >= '1' && value[0] <= '9'
               ? NULL
               : "Choose an integer from 1 to 9.";
  }
  return NULL;
}

const char *render_option_error(const char *key, const char *value) {
  if (strcmp(key, "--color-extractor") == 0) {
    return strcmp(value, "average") == 0 || strcmp(value, "median") == 0
               ? NULL
               : "Choose average or median.";
  }
  if (strcmp(key, "--preprocess") == 0) {
    return strcmp(value, "true") == 0 || strcmp(value, "false") == 0 ||
                   strcmp(value, "on") == 0 || strcmp(value, "off") == 0
               ? NULL
               : "Choose true, false, on, or off.";
  }
  if (strcmp(key, "--optimize") == 0) {
    return optimization_mode(value) >= 0
               ? NULL
               : "Choose none, all, or a comma-separated subset of "
                 "reuse-attributes, repeat-cells, and skip-cells.";
  }
  if (strcmp(key, "--passthrough") == 0) {
    if (strcmp(value, "none") == 0) {
      return NULL;
    }
    if (strcmp(value, "screen") == 0 || strcmp(value, "tmux") == 0) {
      return NULL;
    }
    return "Choose none, screen, or tmux.";
  }
  if (strcmp(key, "--fill-symbols") == 0) {
    return valid_fill_selectors(value)
               ? NULL
               : "Use Chafa symbol selectors, such as block,braille; see "
                 "--symbols in --help.";
  }
  return render_number_error((RenderOptionValue){.key = key, .value = value});
}

static void apply_dither_options(CanvasConfig *config, HashMap *options) {
  const char *mode = map_lookup(options, "--dither-mode");
  const char *grain = map_lookup(options, "--dither-grain");
  const char *intensity = map_lookup(options, "--dither-intensity");
  if (mode) {
    canvas_config_set_dither_mode(config, dither_mode(mode));
  }
  if (grain) {
    canvas_config_set_dither_grain_size(
        config,
        (Dimensions){.width = grain[0] - '0', .height = grain[2] - '0'});
  }
  if (intensity) {
    float parsed = 0.0F;
    if (read_decimal(intensity, (double)FLT_MAX, &parsed)) {
      canvas_config_set_dither_intensity(config, parsed);
    }
  }
}

static void apply_transparency_threshold(CanvasConfig *config,
                                         HashMap *options) {
  const char *opacity = map_lookup(options, "--alpha-threshold");
  const char *threshold = map_lookup(options, "--threshold");
  float parsed = 0.0F;
  if (opacity && read_decimal(opacity, 1.0, &parsed)) {
    const float alpha_steps = 256.0F;
    const float opacity_scale = 255.0F / alpha_steps;
    canvas_config_set_transparency_threshold(
        config, 1.0F - fmaxf(parsed * opacity_scale, 1.0F / alpha_steps));
  } else if (threshold && read_decimal(threshold, 1.0, &parsed)) {
    canvas_config_set_transparency_threshold(config, parsed);
  }
}

void apply_render_options(CanvasConfig *config, const ProgramOptions *args) {
  HashMap *options = args->render_options;
  apply_dither_options(config, options);
  apply_transparency_threshold(config, options);

  const char *work = map_lookup(options, "--work");
  if (work) {
    const float work_steps = 8.0F;
    canvas_config_set_work_factor(config, (float)(work[0] - '1') / work_steps);
  }
  const char *extractor = map_lookup(options, "--color-extractor");
  if (extractor) {
    canvas_config_set_color_extractor(config,
                                      strcmp(extractor, "median") == 0
                                          ? COLOR_EXTRACTOR_MEDIAN
                                          : COLOR_EXTRACTOR_AVERAGE);
  }
  const char *preprocess = map_lookup(options, "--preprocess");
  if (preprocess) {
    canvas_config_set_preprocessing_enabled(config,
                                            strcmp(preprocess, "true") == 0 ||
                                                strcmp(preprocess, "on") == 0);
  }
  const char *optimization = map_lookup(options, "--optimize");
  if (optimization) {
    int flags = optimization_mode(optimization);
    if (flags >= 0) {
      Optimizations combined = (Optimizations)flags;
      canvas_config_set_optimizations(config, combined);
    }
  }
  const char *passthrough = map_lookup(options, "--passthrough");
  if (passthrough && strcmp(passthrough, "tmux") == 0) {
    canvas_config_set_passthrough(config, PASSTHROUGH_TMUX);
  } else if (passthrough && strcmp(passthrough, "screen") == 0) {
    canvas_config_set_passthrough(config, PASSTHROUGH_SCREEN);
  }
}
