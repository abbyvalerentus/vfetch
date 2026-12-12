/* SPDX-License-Identifier: Unlicense */

#include "args.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "render_options.h"
#include "settings.h"
#include "support.h"
#include "symbol-map.h"
#include "utils.h"

typedef enum {
  COMMAND_LEGACY,
  COMMAND_FETCH,
  COMMAND_PLAY,
  COMMAND_FRAME,
  COMMAND_CACHE,
  COMMAND_CROP,
  COMMAND_CROP_DETECT,
  COMMAND_CROP_PREVIEW,
} Command;

typedef struct CommandHelp {
  const char *name;
  const char *description;
} CommandHelp;

static const CommandHelp COMMAND_HELP[] = {
    [COMMAND_FETCH] = {"fetch", "Show system information and a static logo."},
    [COMMAND_PLAY] = {"play", "Play a clip in the terminal."},
    [COMMAND_FRAME] = {"frame", "Render one frame to standard output."},
    [COMMAND_CACHE] = {"cache", "Prepare the frame cache and exit."},
    [COMMAND_CROP] = {"crop", "Detect or preview a crop."},
    [COMMAND_CROP_DETECT] = {"crop detect", "Print a suggested crop."},
    [COMMAND_CROP_PREVIEW] = {"crop preview", "Render one cropped frame."},
};

typedef enum {
  ARG_HANDLER_BOOLEAN,
  ARG_HANDLER_RENDER_MAP,
  ARG_HANDLER_RENDER_FLAG,
  ARG_HANDLER_BOUNDED_FLOAT,
  ARG_HANDLER_CUSTOM,
} ArgHandlerType;

typedef enum {
  OPTIONS_INPUT,
  OPTIONS_TIME,
  OPTIONS_PLAYBACK,
  OPTIONS_TEXT,
  OPTIONS_PANEL,
  OPTIONS_REPORT,
  OPTIONS_CACHE,
  OPTIONS_RENDER,
  OPTIONS_SYMBOLS,
  OPTIONS_PALETTE,
  OPTIONS_MULTIPLEXER,
  OPTIONS_DIAGNOSTICS,
  OPTIONS_LEGACY,
  OPTION_GROUP_COUNT,
} OptionGroup;

typedef struct BoundedFloatData {
  size_t offset;
  double min;
  double max;
} BoundedFloatData;

typedef AppResult (*CustomArgParserFunc)(int *idx,
                                         int argc,
                                         const char *argv[],
                                         ProgramOptions *args);

typedef struct ArgumentHandler {
  union {
    BoundedFloatData bounded_float;
    CustomArgParserFunc custom_parser;
    const char *render_key;
    size_t boolean_offset;
  } data;
  const char *name;
  const char *value;
  const char *description;
  OptionGroup group;
  ArgHandlerType type;
} ArgumentHandler;

static void print_symbol_selectors(FILE *output) {
  enum { HELP_WIDTH = 80, SELECTOR_INDENT = 6 };
  const char *selectors[] = {
      "all",       "none",      "ascii", "braille", "space",    "solid",
      "stipple",   "inverted",  "block", "border",  "diagonal", "dot",
      "half",      "hhalf",     "vhalf", "quad",    "sextant",  "wedge",
      "alnum",     "alpha",     "digit", "latin",   "wide",     "geometric",
      "technical", "ambiguous", "bad",   "extra",   "imported", "legacy",
      "narrow",    "ugly",
  };
  SymbolMap *map = symbol_map_new();
  size_t column = HELP_WIDTH;
  (void)fputs("    Selectors available in this build:", output);
  for (size_t index = 0; index < (sizeof(selectors) / sizeof((selectors)[0]));
       index++) {
    if (symbol_map_apply_selectors(map, selectors[index], NULL)) {
      size_t length = strlen(selectors[index]);
      if (column + 1U + length > HELP_WIDTH) {
        (void)fprintf(output, "\n%*s", SELECTOR_INDENT - 1, "");
        column = SELECTOR_INDENT - 1U;
      }
      (void)fprintf(output, " %s", selectors[index]);
      column += length + 1U;
    }
  }
  (void)fputc('\n', output);
  symbol_map_unref(map);
}

static AppResult validate_decimal_places(const char *value,
                                         const char *arg_name,
                                         int max_decimals,
                                         FILE *diagnostics) {
  const char *decimal_point = strchr(value, '.');
  if (decimal_point && strlen(decimal_point + 1) > (size_t)max_decimals) {
    (void)fprintf(
        diagnostics, "\nERROR: Invalid value for %s '%s'.\n", arg_name, value);
    (void)fprintf(diagnostics,
                  "       The value must have at most %d decimal places.\n",
                  max_decimals);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return APP_SUCCESS;
}

static AppResult missing_argument_value(FILE *diagnostics,
                                        const char *arg_name) {
  (void)fprintf(
      diagnostics, "\nERROR: Argument %s requires a value.\n", arg_name);
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult parse_decimal(const char *val,
                               const char *arg_name,
                               int max_decimals,
                               double *out_val,
                               FILE *diagnostics) {
  char *endptr = NULL;
  if (validate_decimal_places(val, arg_name, max_decimals, diagnostics) !=
      APP_SUCCESS) {
    return APP_ERROR_INVALID_ARGUMENT;
  }

  errno = 0;
  *out_val = ascii_parse_double(val, &endptr);

  if (errno == ERANGE || endptr == val || *endptr != '\0' ||
      strspn(val, "0123456789+-.") != strlen(val) || !isfinite(*out_val)) {
    (void)fprintf(diagnostics,
                  "\nERROR: Invalid value for %s '%s'. Must be a number.\n",
                  arg_name,
                  val);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  return APP_SUCCESS;
}

static AppResult parse_double_value(int *idx,
                                    int argc,
                                    const char *argv[],
                                    const char *arg_name,
                                    int max_decimals,
                                    double *out_val,
                                    FILE *diagnostics) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(diagnostics, arg_name);
  }
  return parse_decimal(
      argv[++(*idx)], arg_name, max_decimals, out_val, diagnostics);
}

static AppResult set_input_path(const char *path, ProgramOptions *args) {
  if (*path == '\0') {
    (void)fputs("\nERROR: The input video path is empty.\n", args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  free(args->filename);
  args->filename = duplicate_string(path);
  if (!args->filename) {
    (void)fputs("\nERROR: Could not store the input video path.\n",
                args->diagnostics);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  return APP_SUCCESS;
}

static AppResult
parse_file_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--file");
  }

  return set_input_path(argv[++(*idx)], args);
}

static AppResult
parse_size_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  enum { K_RADIX = 10 };
  char *endptr = NULL;

  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--size");
  }

  const char *val = argv[++(*idx)];

  errno = 0;
  long width_val = strtol(val, &endptr, K_RADIX);

  if (errno != 0 || endptr == val || width_val <= 0 || width_val > UINT16_MAX) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Invalid width in --size '%s'.\n", val);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->width = (uint32_t)width_val;

  if (*endptr == 'x') {
    const char *height = endptr + 1;
    errno = 0;
    long height_val = strtol(height, &endptr, K_RADIX);
    if (errno != 0 || endptr == height || *endptr != '\0' || height_val <= 0 ||
        height_val > UINT16_MAX) {
      (void)fprintf(
          args->diagnostics, "\nERROR: Invalid height in --size '%s'.\n", val);
      return APP_ERROR_INVALID_ARGUMENT;
    }
    args->height = (uint32_t)height_val;
  } else if (*endptr == '\0') {
    args->height = 0;
  } else {
    (void)fprintf(
        args->diagnostics,
        "\nERROR: Invalid format for --size '%s'. Use <W> or <WxH>.\n",
        val);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  return APP_SUCCESS;
}

static AppResult parse_cell_aspect_arg(int *idx,
                                       int argc,
                                       const char *argv[],
                                       ProgramOptions *args) {
  AppResult err = parse_double_value(idx,
                                     argc,
                                     argv,
                                     "--cell-aspect",
                                     2,
                                     &args->cell_aspect_ratio,
                                     args->diagnostics);

  if (err) {
    return err;
  }

  if (args->cell_aspect_ratio <= 0.0) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: --cell-aspect must be positive.\n");
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return APP_SUCCESS;
}

static AppResult
parse_fps_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  AppResult err = parse_double_value(
      idx, argc, argv, "--fps", 2, &args->fps, args->diagnostics);
  if (err) {
    return err;
  }
  if (args->fps <= 0.0) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Invalid value for --fps '%.2f'.\n",
                  args->fps);
    (void)fputs("       The FPS must be a positive number.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return APP_SUCCESS;
}

static AppResult parse_padding_arg(int *idx,
                                   int argc,
                                   const char *argv[],
                                   ProgramOptions *args) {
  enum { K_DECIMAL_BASE = 10 };
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--pad");
  }

  const char *val = argv[++(*idx)];
  char *endptr = NULL;

  errno = 0;
  long p_x = strtol(val, &endptr, K_DECIMAL_BASE);

  if (errno != 0 || endptr == val || p_x < 0 || p_x > UINT16_MAX) {
    (void)fprintf(args->diagnostics, "\nERROR: Invalid padding '%s'.\n", val);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  args->pad_x = (uint32_t)p_x;

  if (*endptr != '\0') {
    if (*endptr == ':') {
      const char *y_part = endptr + 1;
      errno = 0;
      long p_y = strtol(y_part, &endptr, K_DECIMAL_BASE);
      if (errno != 0 || endptr == y_part || *endptr != '\0' || p_y < 0 ||
          p_y > UINT16_MAX) {
        (void)fprintf(
            args->diagnostics, "\nERROR: Invalid Y padding '%s'.\n", val);
        return APP_ERROR_INVALID_ARGUMENT;
      }
      args->pad_y = (uint32_t)p_y;
    } else {
      (void)fprintf(
          args->diagnostics,
          "\nERROR: Invalid padding format '%s'. Use <X> or <X>:<Y>.\n",
          val);
      return APP_ERROR_INVALID_ARGUMENT;
    }
  } else {
    args->pad_y = (uint32_t)p_x;
  }

  return APP_SUCCESS;
}

static AppResult parse_refresh_rate_arg(int *idx,
                                        int argc,
                                        const char *argv[],
                                        ProgramOptions *args) {
  enum { K_DECIMAL_BASE = 10 };
  char *endptr = NULL;

  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--refresh-rate");
  }

  const char *val = argv[++(*idx)];
  long l_val = strtol(val, &endptr, K_DECIMAL_BASE);

  if (*endptr != '\0' || endptr == val || l_val <= 0 || l_val > USHRT_MAX) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Invalid value for --refresh-rate '%s'. Must be a "
                  "positive integer between 1 and %d.\n",
                  val,
                  USHRT_MAX);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  args->refresh_rate = (uint16_t)l_val;
  return APP_SUCCESS;
}

static AppResult parse_render_map_arg(int *idx,
                                      int argc,
                                      const char *argv[],
                                      ProgramOptions *args,
                                      const char *key) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, key);
  }
  const char *value = argv[++(*idx)];
  if (!utf8_validate(value, -1, NULL)) {
    (void)fprintf(
        args->diagnostics, "\nERROR: %s requires valid UTF-8.\n", key);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  const char *reason = render_option_error(key, value);
  if (reason) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Invalid value for %s '%s'. %s\n",
                  argv[*idx - 1],
                  value,
                  reason);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (strcmp(key, "--alpha-threshold") == 0 ||
      strcmp(key, "--threshold") == 0) {
    args->alpha_threshold_set = true;
  }
  map_insert(
      args->render_options, duplicate_string(key), duplicate_string(value));
  return APP_SUCCESS;
}

static AppResult parse_bounded_float_arg(const char *value,
                                         const ArgumentHandler *handler,
                                         float *target,
                                         FILE *diagnostics) {
  double temp_val = 0.0;
  AppResult err =
      parse_decimal(value, handler->name, 2, &temp_val, diagnostics);
  if (err) {
    return err;
  }

  double min = handler->data.bounded_float.min;
  double max = handler->data.bounded_float.max;
  if (temp_val < min || temp_val > max) {
    (void)fprintf(diagnostics,
                  "\nERROR: %s must be between %.2f and %.2f.\n",
                  handler->name,
                  min,
                  max);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  *target = (float)temp_val;
  return APP_SUCCESS;
}

static AppResult parse_fetch_tool_arg(int *idx,
                                      int argc,
                                      const char *argv[],
                                      ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--fetch-tool");
  }
  if (strcmp(argv[++(*idx)], "none") != 0) {
    (void)fputs(
        "\nERROR: System information is built in. Use --no-text to hide it.\n",
        args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->no_text = true;
  return APP_SUCCESS;
}

static AppResult
parse_logo_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--logo");
  }
  return set_report_logo(args, argv[++(*idx)]);
}

static AppResult parse_text_modules_arg(int *idx,
                                        int argc,
                                        const char *argv[],
                                        ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--text-modules");
  }
  char *list = duplicate_string(argv[++(*idx)]);
  if (!list) {
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  free(args->module_list);
  args->module_list = list;
  return APP_SUCCESS;
}

static AppResult
parse_format_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--format");
  }

  const char *val = argv[++(*idx)];
  if (strcmp(val, "symbols") != 0 && strcmp(val, "sixels") != 0 &&
      strcmp(val, "kitty") != 0 && strcmp(val, "iterm2") != 0) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Invalid value for --format '%s'. Must be "
                  "'symbols', 'sixels', 'kitty', or 'iterm2'.\n",
                  val);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (args->format_arg) {
    free(args->format_arg);
  }
  args->format_arg = duplicate_string(val);
  return args->format_arg ? APP_SUCCESS : APP_ERROR_MEMORY_ALLOCATION;
}

static AppResult parse_symbols_arg(int *idx,
                                   int argc,
                                   const char *argv[],
                                   ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--symbols");
  }

  const char *val = argv[++(*idx)];
  ErrorDetail *error = NULL;

  SymbolMap *test_map = symbol_map_new();
  bool valid = symbol_map_apply_selectors(test_map, val, &error) != false;
  symbol_map_unref(test_map);

  if (!valid) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Invalid value for --symbols '%s'.\n", val);
    if (error && error->message) {
      (void)fprintf(args->diagnostics, "       %s\n", error->message);
    }
    (void)fputs(
        "       Please refer to `man chafa` for valid symbol classes.\n",
        args->diagnostics);

    if (error) {
      detail_free(error);
    }
    return APP_ERROR_INVALID_ARGUMENT;
  }

  map_insert(args->render_options,
             duplicate_string("--symbols"),
             duplicate_string(val));
  return APP_SUCCESS;
}

static AppResult
parse_colors_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--colors");
  }

  const char *val = argv[++(*idx)];
  bool valid = false;

  if (strcmp(val, "none") == 0 || strcmp(val, "2") == 0 ||
      strcmp(val, "16") == 0 || strcmp(val, "240") == 0 ||
      strcmp(val, "256") == 0 || strcmp(val, "full") == 0 ||
      strcmp(val, "8") == 0 || strcmp(val, "16/8") == 0) {
    valid = true;
  }

  if (!valid) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Invalid value for --colors '%s'.\n", val);
    (void)fputs("       Supported: none, 2, 16, 240, 256, full"
                ", 8"
                ", 16/8"
                ".\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (args->colors_arg) {
    free(args->colors_arg);
  }
  args->colors_arg = duplicate_string(val);
  return args->colors_arg ? APP_SUCCESS : APP_ERROR_MEMORY_ALLOCATION;
}

static bool is_valid_hex_color(const char *hex_str) {
  enum { K_HEX_COLOR_LEN = 6 };
  if (!hex_str) {
    return false;
  }

  const char *ptr = hex_str;
  if (ptr[0] == '#') {
    ptr++;
  }

  if (strlen(ptr) != K_HEX_COLOR_LEN) {
    return false;
  }

  for (int i = 0; i < K_HEX_COLOR_LEN; i++) {
    if (!isxdigit((unsigned char)ptr[i])) {
      return false;
    }
  }
  return true;
}

static AppResult
parse_fg_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--fg");
  }
  const char *val = argv[++(*idx)];

  if (!is_valid_hex_color(val)) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Invalid hex color for --fg '%s'.\n", val);
    (void)fputs("       Use RRGGBB format (e.g., FF0000).\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (args->fg_color_arg) {
    free(args->fg_color_arg);
  }
  args->fg_color_arg = duplicate_string(val);
  return args->fg_color_arg ? APP_SUCCESS : APP_ERROR_MEMORY_ALLOCATION;
}

static AppResult
parse_bg_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--bg");
  }
  const char *val = argv[++(*idx)];

  if (!is_valid_hex_color(val)) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Invalid hex color for --bg '%s'.\n", val);
    (void)fputs("       Use RRGGBB format (e.g., FF0000).\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (args->bg_color_arg) {
    free(args->bg_color_arg);
  }
  args->bg_color_arg = duplicate_string(val);
  return args->bg_color_arg ? APP_SUCCESS : APP_ERROR_MEMORY_ALLOCATION;
}

static AppResult parse_color_space_arg(int *idx,
                                       int argc,
                                       const char *argv[],
                                       ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--color-space");
  }

  const char *val = argv[++(*idx)];

  if (strcmp(val, "rgb") != 0 && strcmp(val, "din99d") != 0) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Invalid value for --color-space '%s'.\n",
                  val);
    (void)fputs("       Supported: rgb, din99d.\n", args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  map_insert(args->render_options,
             duplicate_string("--color-space"),
             duplicate_string(val));
  return APP_SUCCESS;
}

static void
remember_option(ProgramOptions *args, const char *key, const char *value) {
  map_insert(
      args->render_options, duplicate_string(key), duplicate_string(value));
}

static AppResult
parse_audio_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  args->audio = true;
  if (*idx + 1 < argc && !string_has_prefix(argv[*idx + 1], "--")) {
    free(args->audio_filename);
    args->audio_filename = duplicate_string(argv[++(*idx)]);
  }
  return APP_SUCCESS;
}

static AppResult parse_audio_file_arg(int *idx,
                                      int argc,
                                      const char *argv[],
                                      ProgramOptions *args) {
  if (*idx + 1 >= argc || string_has_prefix(argv[*idx + 1], "--")) {
    return missing_argument_value(args->diagnostics, "--audio-file");
  }
  return parse_audio_arg(idx, argc, argv, args);
}

static AppResult parse_fetch_interval_arg(int *idx,
                                          int argc,
                                          const char *argv[],
                                          ProgramOptions *args) {
  if (*idx + 1 < argc && strcmp(argv[*idx + 1], "static") == 0) {
    (*idx)++;
    args->fetch_interval = -1.0;
    return APP_SUCCESS;
  }
  AppResult err = parse_double_value(idx,
                                     argc,
                                     argv,
                                     "--fetch-interval",
                                     2,
                                     &args->fetch_interval,
                                     args->diagnostics);
  if (!err && args->fetch_interval < 0.0) {
    (void)fputs("\nERROR: --fetch-interval must be non-negative or static.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return err;
}

static bool parse_integer(const char *value, long *number) {
  char *end = NULL;
  errno = 0;
  const int decimal_radix = 10;
  *number = strtol(value, &end, decimal_radix);
  return errno == 0 && end != value && *end == '\0';
}

static AppResult parse_cell_size_arg(int *idx,
                                     int argc,
                                     const char *argv[],
                                     ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--cell-size");
  }
  char **parts = string_split(argv[++(*idx)], "x", 3);
  long width = 0;
  long height = 0;
  bool valid = strings_count(parts) == 2 && parse_integer(parts[0], &width) &&
               parse_integer(parts[1], &height) && width > 0 &&
               width <= UINT16_MAX && height > 0 && height <= UINT16_MAX;
  strings_free(parts);
  if (!valid) {
    (void)fputs("\nERROR: --cell-size expects positive pixel dimensions WxH.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->cell_px_w = (int)width;
  args->cell_px_h = (int)height;
  return APP_SUCCESS;
}

static AppResult
parse_crop_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--crop");
  }
  const char *value = argv[++(*idx)];
  long numbers[4] = {0};
  char **parts = string_split(
      value, ":", (int)(sizeof(numbers) / sizeof((numbers)[0])) + 1);
  bool valid = strings_count(parts) == (sizeof(numbers) / sizeof((numbers)[0]));
  for (size_t part = 0;
       valid && part < (sizeof(numbers) / sizeof((numbers)[0]));
       part++) {
    valid = parse_integer(parts[part], &numbers[part]) && numbers[part] >= 0 &&
            numbers[part] <= INT_MAX;
  }
  strings_free(parts);
  if (!valid || numbers[0] == 0 || numbers[1] == 0) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Invalid --crop '%s'. Use W:H:X:Y, for example "
                  "640:360:0:60. Width and height must be positive.\n",
                  value);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->crop = (CropRect){.width = (int)numbers[0],
                          .height = (int)numbers[1],
                          .left = (int)numbers[2],
                          .top = (int)numbers[3]};
  remember_option(args, "--crop", value);
  return APP_SUCCESS;
}

static AppResult parse_preview_arg(int *idx,
                                   int argc,
                                   const char *argv[],
                                   ProgramOptions *args) {
  args->preview_crop = true;
  args->preview_seconds = -1.0;
  if (*idx + 1 >= argc || string_has_prefix(argv[*idx + 1], "--")) {
    return APP_SUCCESS;
  }
  AppResult err = parse_double_value(idx,
                                     argc,
                                     argv,
                                     "--preview-crop",
                                     3,
                                     &args->preview_seconds,
                                     args->diagnostics);
  if (!err && args->preview_seconds < 0.0) {
    (void)fputs("\nERROR: --preview-crop time must be non-negative.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return err;
}

static AppResult parse_time_option(int *idx,
                                   int argc,
                                   const char *argv[],
                                   ProgramOptions *args,
                                   const char *option,
                                   double *seconds) {
  AppResult err = parse_double_value(
      idx, argc, argv, option, 3, seconds, args->diagnostics);
  if (err) {
    return err;
  }
  if (*seconds < 0.0 || *seconds > INT_MAX) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: %s expects a time from 0 to %d seconds.\n",
                  option,
                  INT_MAX);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return APP_SUCCESS;
}

static void
remember_time(ProgramOptions *args, const char *option, double seconds) {
  if (seconds > 0.0) {
    char value[DECIMAL_BUFFER_SIZE];
    ascii_format_double(value, sizeof(value), 3, seconds);
    remember_option(args, option, value);
  } else {
    (void)map_remove(args->render_options, option);
  }
}

static AppResult
parse_start_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  AppResult err =
      parse_time_option(idx, argc, argv, args, "--start", &args->clip_start);
  if (!err) {
    remember_time(args, "--start", args->clip_start);
  }
  return err;
}

static AppResult parse_duration_arg(int *idx,
                                    int argc,
                                    const char *argv[],
                                    ProgramOptions *args) {
  AppResult err = parse_time_option(
      idx, argc, argv, args, "--duration", &args->clip_duration);
  if (err) {
    return err;
  }
  if (args->clip_duration <= 0.0) {
    (void)fputs("\nERROR: --duration must be positive.\n", args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  remember_time(args, "--duration", args->clip_duration);
  return APP_SUCCESS;
}

static AppResult parse_frame_at_arg(int *idx,
                                    int argc,
                                    const char *argv[],
                                    ProgramOptions *args) {
  args->frame_at = true;
  return parse_time_option(
      idx, argc, argv, args, "--frame-at", &args->preview_seconds);
}

static AppResult
parse_at_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  return parse_time_option(
      idx, argc, argv, args, "--at", &args->preview_seconds);
}

static AppResult
parse_fit_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--fit");
  }
  const char *value = argv[++(*idx)];
  if (strcmp(value, "contain") == 0) {
    args->fit = FIT_CONTAIN;
  } else if (strcmp(value, "cover") == 0) {
    args->fit = FIT_COVER;
  } else if (strcmp(value, "stretch") == 0) {
    args->fit = FIT_STRETCH;
    (void)map_remove(args->render_options, "--fit");
    return APP_SUCCESS;
  } else {
    (void)fputs("\nERROR: --fit expects contain, cover, or stretch.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  remember_option(args, "--fit", value);
  return APP_SUCCESS;
}

static AppResult
parse_layout_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--layout");
  }
  const char *value = argv[++(*idx)];
  const char *choices[] = {"left", "right", "above", "below"};
  const VideoLayout layouts[] = {
      LAYOUT_LEFT, LAYOUT_RIGHT, LAYOUT_ABOVE, LAYOUT_BELOW};
  for (size_t i = 0; i < (sizeof(choices) / sizeof((choices)[0])); i++) {
    if (strcmp(value, choices[i]) == 0) {
      args->layout = layouts[i];
      return APP_SUCCESS;
    }
  }
  (void)fputs("\nERROR: --layout expects left, right, above, or below.\n",
              args->diagnostics);
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult parse_loop_mode_arg(int *idx,
                                     int argc,
                                     const char *argv[],
                                     ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--loop-mode");
  }
  const char *value = argv[++(*idx)];
  if (strcmp(value, "ping-pong") == 0) {
    args->ping_pong = true;
  } else if (strcmp(value, "repeat") == 0) {
    args->ping_pong = false;
  } else {
    (void)fputs("\nERROR: --loop-mode expects repeat or ping-pong.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->loop = true;
  return APP_SUCCESS;
}

static AppResult
parse_rotate_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--rotate");
  }
  const char *value = argv[++(*idx)];
  long degrees = 0;
  if (!parse_integer(value, &degrees) || degrees % QUARTER_TURN != 0) {
    (void)fputs("\nERROR: --rotate expects a multiple of 90 degrees.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->rotation = (int)((degrees % FULL_TURN + FULL_TURN) % FULL_TURN);
  remember_option(args, "--rotate", value);
  return APP_SUCCESS;
}

static AppResult parse_threads_arg(int *idx,
                                   int argc,
                                   const char *argv[],
                                   ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--threads");
  }
  long workers = 0;
  if (!parse_integer(argv[++(*idx)], &workers) || workers < -1 ||
      workers > INT_MAX) {
    (void)fputs("\nERROR: --threads expects -1, 0, or a positive integer.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->render_threads = (int)workers;
  args->render_threads_explicit = true;
  return APP_SUCCESS;
}

static AppResult parse_decode_threads_arg(int *idx,
                                          int argc,
                                          const char *argv[],
                                          ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--decode-threads");
  }
  const char *value = argv[++(*idx)];
  if (strcmp(value, "auto") == 0) {
    args->decode_threads = -1;
    return APP_SUCCESS;
  }
  long threads = 0;
  if (!parse_integer(value, &threads) || threads < 1 ||
      threads > MAX_DECODE_THREADS) {
    (void)fprintf(
        args->diagnostics,
        "\nERROR: --decode-threads expects auto or an integer from 1 to %d.\n",
        MAX_DECODE_THREADS);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->decode_threads = (int)threads;
  return APP_SUCCESS;
}

static AppResult parse_cache_workers_arg(int *idx,
                                         int argc,
                                         const char *argv[],
                                         ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--cache-workers");
  }
  const char *value = argv[++(*idx)];
  if (strcmp(value, "auto") == 0) {
    args->cache_workers = 0;
    return APP_SUCCESS;
  }
  long workers = 0;
  if (!parse_integer(value, &workers) || workers < 1 ||
      workers > MAX_CACHE_WORKERS) {
    (void)fprintf(
        args->diagnostics,
        "\nERROR: --cache-workers expects auto or an integer from 1 to %d.\n",
        MAX_CACHE_WORKERS);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->cache_workers = (uint32_t)workers;
  return APP_SUCCESS;
}

static AppResult parse_cache_buffer_arg(int *idx,
                                        int argc,
                                        const char *argv[],
                                        ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--cache-buffer-mib");
  }
  long mib = 0;
  if (!parse_integer(argv[++(*idx)], &mib) || mib < 1 ||
      mib > MAX_CACHE_BUFFER_MIB) {
    (void)fprintf(
        args->diagnostics,
        "\nERROR: --cache-buffer-mib expects an integer from 1 to %d.\n",
        MAX_CACHE_BUFFER_MIB);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->cache_buffer_mib = (uint32_t)mib;
  return APP_SUCCESS;
}

static AppResult
parse_chroma_arg(int *idx, int argc, const char *argv[], ProgramOptions *args) {
  if (*idx + 1 >= argc) {
    return missing_argument_value(args->diagnostics, "--chroma");
  }
  const char *value = argv[++(*idx)];
  char **parts = string_split(value, ":", 2);
  const double default_similarity = 0.15;
  double similarity = default_similarity;
  bool valid = is_valid_hex_color(parts[0]);
  if (valid && parts[1]) {
    valid = parse_decimal(parts[1],
                          "--chroma similarity",
                          2,
                          &similarity,
                          args->diagnostics) == APP_SUCCESS;
  }
  if (!valid || similarity < 0.0 || similarity > 1.0) {
    strings_free(parts);
    (void)fputs("\nERROR: --chroma expects RRGGBB[:similarity] with similarity "
                "from 0 to 1.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  args->chroma = true;
  args->chroma_color = parse_hex_color(parts[0]);
  args->chroma_similarity = (float)similarity;
  strings_free(parts);
  remember_option(args, "--chroma", value);
  return APP_SUCCESS;
}

static const ArgumentHandler *initialize_argument_handlers(void) {
  static const ArgumentHandler argument_handlers[] = {
      {.name = "--file",
       .group = OPTIONS_INPUT,
       .value = "<path>",
       .description = "Specify the input video by option.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_file_arg},
      {.name = "--start",
       .group = OPTIONS_INPUT,
       .value = "<seconds>",
       .description = "Start the clip at this time (default 0).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_start_arg},
      {.name = "--duration",
       .group = OPTIONS_INPUT,
       .value = "<seconds>",
       .description = "Limit the clip length.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_duration_arg},
      {.name = "--decode-threads",
       .group = OPTIONS_INPUT,
       .value = "<1-64|auto>",
       .description = "Set the video decoder thread count.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_decode_threads_arg},
      {.name = "--at",
       .group = OPTIONS_TIME,
       .value = "<seconds>",
       .description = "Choose a time relative to the start of the clip.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_at_arg},
      {.name = "--audio",
       .group = OPTIONS_PLAYBACK,
       .description = "Play the audio from the input video.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_audio_arg},
      {.name = "--audio-file",
       .group = OPTIONS_PLAYBACK,
       .value = "<path>",
       .description = "Play audio from a separate file.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_audio_file_arg},
      {.name = "--no-audio-sync",
       .group = OPTIONS_PLAYBACK,
       .description = "Use the monotonic clock instead of the audio clock.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, no_audio_sync)},
      {.name = "--loop",
       .group = OPTIONS_PLAYBACK,
       .description = "Repeat playback indefinitely.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, loop)},
      {.name = "--loop-mode",
       .group = OPTIONS_PLAYBACK,
       .value = "<repeat|ping-pong>",
       .description = "Loop forwards or alternate directions.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_loop_mode_arg},
      {.name = "--reverse",
       .group = OPTIONS_PLAYBACK,
       .description = "Start playback backwards.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, reverse)},
      {.name = "--playback-speed",
       .group = OPTIONS_PLAYBACK,
       .value = "<0.01-100>",
       .description = "Set playback speed and audio pitch (default 1).",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, playback_speed),
                              0.01,
                              100.0}},
      {.name = "--fps",
       .group = OPTIONS_PLAYBACK,
       .value = "<rate>",
       .description = "Limit animation FPS to at most the source FPS.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_fps_arg},
      {.name = "--refresh-rate",
       .group = OPTIONS_PLAYBACK,
       .value = "<Hz>",
       .description = "Set terminal refresh rate (default 60).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_refresh_rate_arg},
      {.name = "--no-text",
       .group = OPTIONS_PANEL,
       .description = "Play video alone.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, no_text)},
      {.name = "--logo",
       .group = OPTIONS_REPORT,
       .value = "<name|auto|none>",
       .description = "Choose an embedded logo.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_logo_arg},
      {.name = "--list-logos",
       .group = OPTIONS_REPORT,
       .description = "Print the names of available logos.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, list_logos)},
      {.name = "--list-modules",
       .group = OPTIONS_REPORT,
       .description = "Print the names of available system modules.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, list_modules)},
      {.name = "--no-logo",
       .group = OPTIONS_REPORT,
       .description = "Print just the system information.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, no_logo)},
      {.name = "--text-modules",
       .group = OPTIONS_TEXT,
       .value = "<name,...>",
       .description = "Choose which text modules to display, in order.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_text_modules_arg},
      {.name = "--fetch-tool",
       .group = OPTIONS_PANEL,
       .value = "<none>",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_fetch_tool_arg},
      {.name = "--text-interval",
       .group = OPTIONS_PANEL,
       .value = "<seconds|static>",
       .description = "Set panel refresh interval (default 5 seconds).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_fetch_interval_arg},
      {.name = "--fetch-interval",
       .group = OPTIONS_PANEL,
       .value = "<seconds|static>",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_fetch_interval_arg},
      {.name = "--layout",
       .group = OPTIONS_PANEL,
       .value = "<left|right|above|below>",
       .description = "Place video relative to the information panel.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_layout_arg},
      {.name = "--pad",
       .group = OPTIONS_PLAYBACK,
       .value = "<X[:Y]>",
       .description = "Set the offset in terminal cells (default 4:2).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_padding_arg},
      {.name = "--rebuild-cache",
       .group = OPTIONS_CACHE,
       .description = "Regenerate the frame cache even on a cache hit.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, rebuild_cache)},
      {.name = "--timings",
       .group = OPTIONS_CACHE,
       .description = "Report cache status and stage times to stderr.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, timings)},
      {.name = "--cache-workers",
       .group = OPTIONS_CACHE,
       .value = "<1-64|auto>",
       .description = "Set parallel frame renders (default 1).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_cache_workers_arg},
      {.name = "--cache-buffer-mib",
       .group = OPTIONS_CACHE,
       .value = "<1-4096>",
       .description = "Limit queued-frame memory (default 128 MiB).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_cache_buffer_arg},
      {.name = "--format",
       .group = OPTIONS_RENDER,
       .value = "<symbols|sixels|kitty|iterm2>",
       .description = "Choose the output format (default symbols).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_format_arg},
      {.name = "--size",
       .group = OPTIONS_RENDER,
       .value = "<W[xH]>",
       .description = "Set canvas size in cells (default 80 columns).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_size_arg},
      {.name = "--fit",
       .group = OPTIONS_RENDER,
       .value = "<stretch|contain|cover>",
       .description = "Fit video inside the canvas (default stretch).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_fit_arg},
      {.name = "--cell-aspect",
       .group = OPTIONS_RENDER,
       .value = "<ratio>",
       .description = "Set the cell width-to-height ratio (0.50).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_cell_aspect_arg},
      {.name = "--cell-size",
       .group = OPTIONS_RENDER,
       .value = "<WxH>",
       .description = "Override terminal cell size in pixels.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_cell_size_arg},
      {.name = "--crop",
       .group = OPTIONS_RENDER,
       .value = "<W:H:X:Y>",
       .description = "Keep a rectangle in source pixels.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_crop_arg},
      {.name = "--rotate",
       .group = OPTIONS_RENDER,
       .value = "<degrees>",
       .description = "Rotate by a multiple of 90 degrees.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_rotate_arg},
      {.name = "--mirror",
       .group = OPTIONS_RENDER,
       .description = "Flip video horizontally.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, mirror)},
      {.name = "--invert",
       .group = OPTIONS_RENDER,
       .description = "Invert video colors.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, invert)},
      {.name = "--contrast",
       .group = OPTIONS_RENDER,
       .value = "<-1000..1000>",
       .description = "Adjust contrast (default 1).",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, contrast),
                              -1000.0,
                              1000.0}},
      {.name = "--brightness",
       .group = OPTIONS_RENDER,
       .value = "<-1..1>",
       .description = "Adjust brightness (default 0).",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, brightness), -1.0, 1.0}},
      {.name = "--saturation",
       .group = OPTIONS_RENDER,
       .value = "<0..3>",
       .description = "Adjust saturation (default 1).",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, saturation), 0.0, 3.0}},
      {.name = "--gamma",
       .group = OPTIONS_RENDER,
       .value = "<0.1..10>",
       .description = "Adjust gamma (default 1).",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, gamma), 0.1, 10.0}},
      {.name = "--hue",
       .group = OPTIONS_RENDER,
       .value = "<-180..180>",
       .description = "Shift hue in degrees.",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, hue), -180.0, 180.0}},
      {.name = "--sharpen",
       .group = OPTIONS_RENDER,
       .value = "<-1.5..5>",
       .description = "Blur or sharpen the video.",
       .type = ARG_HANDLER_BOUNDED_FLOAT,
       .data.bounded_float = {offsetof(ProgramOptions, sharpen), -1.5, 5.0}},
      {.name = "--chroma",
       .group = OPTIONS_RENDER,
       .value = "<RRGGBB[:similarity]>",
       .description = "Key out a color (default similarity 0.15).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_chroma_arg},
      {.name = "--bg",
       .group = OPTIONS_RENDER,
       .value = "<RRGGBB>",
       .description = "Set the renderer background color.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_bg_arg},
      {.name = "--alpha-threshold",
       .group = OPTIONS_RENDER,
       .value = "<0..1>",
       .description = "Make pixels below this opacity transparent.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--alpha-threshold"},
      {.name = "--threshold",
       .group = OPTIONS_RENDER,
       .value = "<0..1>",
       .description = "Set threshold (--alpha-threshold overrides).",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--threshold"},
      {.name = "--threads",
       .group = OPTIONS_RENDER,
       .value = "<-1|0|count>",
       .description = "Set renderer threads (default 1, -1 for auto).",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_threads_arg},
      {.name = "--fg-only",
       .group = OPTIONS_SYMBOLS,
       .description = "Leave the background transparent.",
       .type = ARG_HANDLER_RENDER_FLAG,
       .data.render_key = "--fg-only"},
      {.name = "--symbols",
       .group = OPTIONS_SYMBOLS,
       .value = "<selectors>",
       .description = "Choose glyph classes such as block,braille.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_symbols_arg},
      {.name = "--fill",
       .group = OPTIONS_SYMBOLS,
       .value = "<characters>",
       .description = "Use literal characters for the fill glyphs.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--fill"},
      {.name = "--fill-symbols",
       .group = OPTIONS_SYMBOLS,
       .value = "<selectors>",
       .description = "Select fill glyphs and override --fill.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--fill-symbols"},
      {.name = "--color-extractor",
       .group = OPTIONS_SYMBOLS,
       .value = "<average|median>",
       .description = "Pick a color for each glyph.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--color-extractor"},
      {.name = "--preprocess",
       .group = OPTIONS_SYMBOLS,
       .value = "<true|false>",
       .description = "Allow contrast and saturation adjustment.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--preprocess"},
      {.name = "--optimize",
       .group = OPTIONS_SYMBOLS,
       .value = "<none|all|list>",
       .description = "Choose terminal output optimizations.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--optimize"},
      {.name = "--colors",
       .group = OPTIONS_PALETTE,
       .value = "<none|2|8|16/8|16|240|256|full>",
       .description = "Select a color mode.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_colors_arg},
      {.name = "--fg",
       .group = OPTIONS_PALETTE,
       .value = "<RRGGBB>",
       .description = "Set foreground color in terminal-color modes.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_fg_arg},
      {.name = "--color-space",
       .group = OPTIONS_PALETTE,
       .value = "<rgb|din99d>",
       .description = "Choose how to match colors.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_color_space_arg},
      {.name = "--work",
       .group = OPTIONS_PALETTE,
       .value = "<1-9>",
       .description = "Trade rendering time for quality (default 5).",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--work"},
      {.name = "--dither-mode",
       .group = OPTIONS_PALETTE,
       .value = "<none|bayer4|floyd-steinberg|noise>",
       .description = "Choose a dither pattern. Also accepts --dither.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--dither-mode"},
      {.name = "--dither",
       .group = OPTIONS_PALETTE,
       .value = "<mode>",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--dither-mode"},
      {.name = "--dither-grain",
       .group = OPTIONS_PALETTE,
       .value = "<WxH>",
       .description = "Set grain dimensions to 1, 2, 4, or 8.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--dither-grain"},
      {.name = "--dither-intensity",
       .group = OPTIONS_PALETTE,
       .value = "<value>",
       .description = "Adjust dither strength (default 1).",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--dither-intensity"},
      {.name = "--passthrough",
       .group = OPTIONS_MULTIPLEXER,
       .value = "<none|screen|tmux>",
       .description = "Wrap graphics for a terminal multiplexer.",
       .type = ARG_HANDLER_RENDER_MAP,
       .data.render_key = "--passthrough"},
      {.name = "--verbose",
       .group = OPTIONS_DIAGNOSTICS,
       .description = "Show progress and pipeline messages.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, verbose)},
      {.name = "--debug",
       .group = OPTIONS_DIAGNOSTICS,
       .description = "Show diagnostics and send progress to stderr.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, debug)},
      {.name = "--cache-only",
       .group = OPTIONS_LEGACY,
       .description = "Equivalent to the cache command.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, cache_only)},
      {.name = "--frame-at",
       .group = OPTIONS_LEGACY,
       .value = "<seconds>",
       .description = "Equivalent to frame with --at.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_frame_at_arg},
      {.name = "--detect-crop",
       .group = OPTIONS_LEGACY,
       .description = "Equivalent to crop detect.",
       .type = ARG_HANDLER_BOOLEAN,
       .data.boolean_offset = offsetof(ProgramOptions, detect_crop)},
      {.name = "--preview-crop",
       .group = OPTIONS_LEGACY,
       .value = "[seconds]",
       .description = "Equivalent to crop preview with an optional time.",
       .type = ARG_HANDLER_CUSTOM,
       .data.custom_parser = parse_preview_arg},
      {.name = NULL}};

  return argument_handlers;
}

static const ArgumentHandler *get_argument_handler(const char *arg_string) {
  for (const ArgumentHandler *handler = initialize_argument_handlers();
       handler->name != NULL;
       ++handler) {
    if (strcmp(arg_string, handler->name) == 0) {
      return handler;
    }
  }

  return NULL;
}

static Command read_command(int argc, const char *argv[], int *index) {
  if (*index >= argc) {
    return COMMAND_LEGACY;
  }
  const char *name = argv[*index];
  for (Command command = COMMAND_FETCH; command <= COMMAND_CROP; ++command) {
    if (strcmp(name, COMMAND_HELP[command].name) != 0) {
      continue;
    }
    ++(*index);
    if (command == COMMAND_CROP && *index < argc) {
      if (strcmp(argv[*index], "detect") == 0) {
        ++(*index);
        return COMMAND_CROP_DETECT;
      }
      if (strcmp(argv[*index], "preview") == 0) {
        ++(*index);
        return COMMAND_CROP_PREVIEW;
      }
    }
    return command;
  }
  return COMMAND_LEGACY;
}

static bool is_help_command(int argc, const char *argv[]) {
  return argc > 1 && strcmp(argv[1], "help") == 0;
}

static bool has_help_option(int argc, const char *argv[], bool full_only) {
  for (int index = 1; index < argc && strcmp(argv[index], "--") != 0; ++index) {
    if (strcmp(argv[index], "--help-all") == 0 ||
        (!full_only && (strcmp(argv[index], "--help") == 0 ||
                        strcmp(argv[index], "-h") == 0))) {
      return true;
    }
  }
  return false;
}

static bool option_applies(Command command, OptionGroup group) {
  switch (group) {
    case OPTIONS_INPUT:
      return command != COMMAND_FETCH;
    case OPTIONS_DIAGNOSTICS:
      return true;
    case OPTIONS_TEXT:
      return command == COMMAND_FETCH || command == COMMAND_PLAY ||
             command == COMMAND_LEGACY;
    case OPTIONS_REPORT:
      return command == COMMAND_FETCH || command == COMMAND_LEGACY;
    case OPTIONS_PANEL:
      return command == COMMAND_PLAY || command == COMMAND_LEGACY;
    case OPTIONS_TIME:
      return command == COMMAND_FRAME || command == COMMAND_CROP_PREVIEW;
    case OPTIONS_PLAYBACK:
      return command == COMMAND_PLAY || command == COMMAND_LEGACY;
    case OPTIONS_CACHE:
      return command == COMMAND_CACHE || command == COMMAND_PLAY ||
             command == COMMAND_LEGACY;
    case OPTIONS_RENDER:
    case OPTIONS_SYMBOLS:
    case OPTIONS_PALETTE:
    case OPTIONS_MULTIPLEXER:
      return command != COMMAND_FETCH && command != COMMAND_CROP_DETECT &&
             command != COMMAND_CROP;
    case OPTIONS_LEGACY:
      return command == COMMAND_LEGACY;
    case OPTION_GROUP_COUNT:
    default:
      return false;
  }
}

static void print_overview(FILE *output) {
  (void)fputs("Show system information or play video alongside it.\n\n"
              "Usage: vfetch [--config <path|none>] [command] [options]\n\n"
              "Commands\n",
              output);
  for (Command command = COMMAND_FETCH; command <= COMMAND_CROP; ++command) {
    (void)fprintf(output,
                  "  %-7s %s\n",
                  COMMAND_HELP[command].name,
                  COMMAND_HELP[command].description);
  }
  (void)fputs("  help    Show help for a command.\n"
              "\nExamples\n"
              "  vfetch play clip.mp4 --loop\n"
              "  vfetch frame clip.mp4 --at 1.5 --size 60\n"
              "  vfetch cache clip.mp4 --rebuild-cache --timings\n"
              "  vfetch crop detect clip.mp4\n\n"
              "Use 'vfetch <command> --help' for command options, or\n"
              "'vfetch --help-all' for the complete flag reference.\n"
              "The existing 'vfetch --file <video> [options]' syntax works.\n",
              output);
}

static void print_option_help(FILE *output, const ArgumentHandler *handler) {
  enum { DESCRIPTION_COLUMN = 33 };
  int length = fprintf(output,
                       "  %s%s%s",
                       handler->name,
                       handler->value ? " " : "",
                       handler->value ? handler->value : "");
  if (length < 0) {
    return;
  }
  if (length >= DESCRIPTION_COLUMN) {
    (void)fputc('\n', output);
    length = 0;
  }
  (void)fprintf(
      output, "%*s%s\n", DESCRIPTION_COLUMN - length, "", handler->description);
}

static void print_option_groups(FILE *output, Command command, bool full) {
  static const char *const titles[OPTION_GROUP_COUNT] = {
      [OPTIONS_INPUT] = "Input and clip",
      [OPTIONS_TIME] = "Frame selection",
      [OPTIONS_PLAYBACK] = "Playback only",
      [OPTIONS_TEXT] = "Text customization",
      [OPTIONS_PANEL] = "Text panel",
      [OPTIONS_REPORT] = "Static report",
      [OPTIONS_CACHE] = "Cache generation",
      [OPTIONS_RENDER] = "Video rendering",
      [OPTIONS_SYMBOLS] = "Symbol rendering (--format symbols)",
      [OPTIONS_PALETTE] = "Symbol and Sixel rendering",
      [OPTIONS_MULTIPLEXER] = "Kitty and Sixel rendering",
      [OPTIONS_DIAGNOSTICS] = "Diagnostics",
      [OPTIONS_LEGACY] = "Legacy action flags",
  };
  for (OptionGroup group = OPTIONS_INPUT; group < OPTION_GROUP_COUNT; ++group) {
    if (!full && !option_applies(command, group)) {
      continue;
    }
    (void)fprintf(output, "\n%s\n", titles[group]);
    for (const ArgumentHandler *handler = initialize_argument_handlers();
         handler->name;
         ++handler) {
      if (handler->group == group && handler->description) {
        print_option_help(output, handler);
      }
    }
    if (group == OPTIONS_SYMBOLS) {
      print_symbol_selectors(output);
    }
  }
}

void print_usage(FILE *output, int argc, const char *argv[]) {
  int index = is_help_command(argc, argv) ? 2 : 1;
  if (index == 1 && argc > 3 && strcmp(argv[index], "--config") == 0) {
    index += 2;
  }
  Command command = read_command(argc, argv, &index);
  if (has_help_option(argc, argv, true)) {
    print_overview(output);
    print_option_groups(output, COMMAND_LEGACY, true);
    (void)fputs(
        "\nWith --file syntax, --audio also accepts an optional path.\n",
        output);
  } else if (command == COMMAND_LEGACY) {
    print_overview(output);
  } else if (command == COMMAND_FETCH) {
    (void)fputs("Usage: vfetch [--config <path|none>] fetch [options]\n",
                output);
    print_option_groups(output, command, false);
  } else if (command == COMMAND_CROP) {
    (void)fputs(
        "Usage: vfetch crop <detect|preview> <video> [options]\n\n"
        "  detect   Find a crop that removes black bars.\n"
        "  preview  Render one frame with a specific crop.\n\n"
        "Run 'vfetch crop detect --help' or 'vfetch crop preview --help'.\n",
        output);
  } else {
    (void)fprintf(output,
                  "Usage: vfetch %s <video>%s [options]\n\n%s\n",
                  COMMAND_HELP[command].name,
                  command == COMMAND_CROP_PREVIEW ? " --crop W:H:X:Y" : "",
                  COMMAND_HELP[command].description);
    if (command == COMMAND_FRAME) {
      (void)fputs("The default time is the start of the selected clip.\n",
                  output);
    } else if (command == COMMAND_CROP_PREVIEW) {
      (void)fputs("The default time is the middle of the selected clip.\n",
                  output);
    } else if (command == COMMAND_CROP_DETECT) {
      (void)fputs("Pass the printed --crop value to 'vfetch crop preview'.\n",
                  output);
    }
    print_option_groups(output, command, false);
    (void)fputs("\nUse -- before a path beginning with a dash.\n", output);
    if (command == COMMAND_PLAY) {
      (void)fputs(
          "\nDuring playback, q quits, p pauses, and the left and right "
          "arrows seek.\n",
          output);
    }
  }
}

static void print_help_hint(FILE *output, Command command) {
  if (command == COMMAND_LEGACY) {
    (void)fputs("Run 'vfetch --help' for usage.\n", output);
  } else {
    (void)fprintf(output,
                  "Run 'vfetch %s --help' for usage.\n",
                  COMMAND_HELP[command].name);
  }
}

static bool one_edit_away(const char *input, const char *option) {
  while (*input && *input == *option) {
    ++input;
    ++option;
  }
  if ((*input && strcmp(input + 1, option) == 0) ||
      (*option && strcmp(input, option + 1) == 0)) {
    return true;
  }
  return *input && *option &&
         (strcmp(input + 1, option + 1) == 0 ||
          (*input == option[1] && input[1] == *option &&
           strcmp(input + 2, option + 2) == 0));
}

static AppResult
unknown_option(const char *name, Command command, FILE *diagnostics) {
  const char *suggestion = NULL;
  for (const ArgumentHandler *handler = initialize_argument_handlers();
       handler->name;
       ++handler) {
    if (!handler->description || !option_applies(command, handler->group) ||
        !one_edit_away(name, handler->name)) {
      continue;
    }
    if (suggestion) {
      suggestion = NULL;
      break;
    }
    suggestion = handler->name;
  }
  (void)fprintf(diagnostics, "\nERROR: Unrecognized option '%s'.\n", name);
  if (suggestion) {
    (void)fprintf(diagnostics, "Did you mean '%s'?\n", suggestion);
  }
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult
unknown_command(const char *name, bool help, FILE *diagnostics) {
  (void)fprintf(diagnostics,
                "\nERROR: Unknown %s '%s'.\n",
                help ? "help topic" : "command",
                name);
  for (Command command = COMMAND_FETCH; command <= COMMAND_CROP; ++command) {
    if (one_edit_away(name, COMMAND_HELP[command].name)) {
      (void)fprintf(
          diagnostics, "Did you mean '%s'?\n", COMMAND_HELP[command].name);
      break;
    }
  }
  print_help_hint(diagnostics, COMMAND_LEGACY);
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult misplaced_option(const ArgumentHandler *handler,
                                  FILE *diagnostics) {
  const char *usage = NULL;
  switch (handler->group) {
    case OPTIONS_TEXT:
      usage = "Use it with 'vfetch fetch' or 'vfetch play'.";
      break;
    case OPTIONS_REPORT:
      usage = "Use it with 'vfetch fetch'.";
      break;
    case OPTIONS_PANEL:
    case OPTIONS_PLAYBACK:
      usage = "Use it with 'vfetch play'.";
      break;
    case OPTIONS_CACHE:
      usage = "Use it with 'vfetch play' or 'vfetch cache'.";
      break;
    case OPTIONS_TIME:
      usage = "Use it with 'vfetch frame' or 'vfetch crop preview'.";
      break;
    case OPTIONS_LEGACY:
      usage = handler->description;
      break;
    case OPTIONS_RENDER:
    case OPTIONS_SYMBOLS:
    case OPTIONS_PALETTE:
    case OPTIONS_MULTIPLEXER:
      usage = "Use it with play, cache, frame, or crop preview.";
      break;
    case OPTIONS_INPUT:
    case OPTIONS_DIAGNOSTICS:
    case OPTION_GROUP_COUNT:
    default:
      usage = "Choose a command that supports this option.";
      break;
  }
  (void)fprintf(diagnostics,
                "\nERROR: %s does not apply to this command. %s\n",
                handler->name,
                usage);
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult process_single_argument(const ArgumentHandler *handler,
                                         int *idx,
                                         int argc,
                                         const char *argv[],
                                         ProgramOptions *args) {
  AppResult err = APP_SUCCESS;

  switch (handler->type) {
    case ARG_HANDLER_BOOLEAN: {
      bool temp_bool = true;
      memcpy((char *)args + handler->data.boolean_offset,
             &temp_bool,
             sizeof(bool));
      if (handler->data.boolean_offset == offsetof(ProgramOptions, mirror) ||
          handler->data.boolean_offset == offsetof(ProgramOptions, invert)) {
        remember_option(args, handler->name, "");
      }
      break;
    }
    case ARG_HANDLER_RENDER_MAP:
      err =
          parse_render_map_arg(idx, argc, argv, args, handler->data.render_key);
      break;
    case ARG_HANDLER_RENDER_FLAG:
      map_insert(args->render_options,
                 duplicate_string(handler->data.render_key),
                 duplicate_string(""));
      break;
    case ARG_HANDLER_BOUNDED_FLOAT: {
      if (*idx + 1 >= argc) {
        return missing_argument_value(args->diagnostics, handler->name);
      }
      const char *value = argv[++(*idx)];
      float temp_val = 0.0F;
      err =
          parse_bounded_float_arg(value, handler, &temp_val, args->diagnostics);
      if (!err) {
        memcpy((char *)args + handler->data.bounded_float.offset,
               &temp_val,
               sizeof(float));
        if (handler->data.bounded_float.offset !=
            offsetof(ProgramOptions, playback_speed)) {
          remember_option(args, handler->name, value);
        }
      }
      break;
    }
    case ARG_HANDLER_CUSTOM:
      err = handler->data.custom_parser(idx, argc, argv, args);
      break;
    default:
      break;
  }

  if (err == APP_ERROR_MEMORY_ALLOCATION) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: Could not allocate memory for the %s setting.\n",
                  handler->name);
  }
  return err;
}

static AppResult apply_config_boolean(const ArgumentHandler *handler,
                                      const char *value,
                                      ProgramOptions *args) {
  const bool enabled = strcmp(value, "true") == 0;
  if (!enabled && strcmp(value, "false") != 0) {
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (strcmp(handler->name, "--audio") == 0) {
    args->audio = enabled;
  } else if (!enabled) {
    if (handler->type == ARG_HANDLER_BOOLEAN) {
      memcpy((char *)args + handler->data.boolean_offset,
             &enabled,
             sizeof(enabled));
    }
    const char *key = handler->type == ARG_HANDLER_RENDER_FLAG
                          ? handler->data.render_key
                          : handler->name;
    (void)map_remove(args->render_options, key);
  } else {
    const char *tokens[] = {handler->name};
    int index = 0;
    return process_single_argument(handler, &index, 1, tokens, args);
  }
  return APP_SUCCESS;
}

AppResult apply_video_setting(const Setting *setting, ProgramOptions *args) {
  const char *key =
      strcmp(setting->section, "layout") == 0 ? "layout" : setting->key;
  char *flag = format_text("--%s", key);
  const ArgumentHandler *handler = get_argument_handler(flag);
  free(flag);
  if (!handler || handler->group == OPTIONS_LEGACY ||
      handler->group == OPTIONS_TEXT || handler->group == OPTIONS_REPORT ||
      handler->group == OPTIONS_TIME || handler->group == OPTIONS_DIAGNOSTICS ||
      strcmp(handler->name, "--rebuild-cache") == 0 ||
      strcmp(handler->name, "--fetch-tool") == 0) {
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (handler->type == ARG_HANDLER_BOOLEAN ||
      handler->type == ARG_HANDLER_RENDER_FLAG ||
      strcmp(handler->name, "--audio") == 0) {
    return apply_config_boolean(handler, setting->value, args);
  }
  const char *tokens[] = {handler->name, setting->value};
  int index = 0;
  return process_single_argument(handler, &index, 2, tokens, args);
}

static AppResult validate_final_arguments(Command command,
                                          const ProgramOptions *args) {
  if (args->text_only) {
    return APP_SUCCESS;
  }
  if (!args->filename) {
    (void)fputs("\nERROR: Filename required.\n", args->diagnostics);
    (void)fprintf(
        args->diagnostics,
        "Add the input video path, for example 'vfetch %s clip.mp4'.\n",
        command == COMMAND_LEGACY ? "play" : COMMAND_HELP[command].name);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  if (command == COMMAND_CROP_PREVIEW && args->crop.width == 0) {
    (void)fputs("\nERROR: crop preview requires --crop W:H:X:Y.\n"
                "Use 'vfetch crop detect <video>' to find a crop.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (args->preview_crop && (args->crop.width == 0 || args->detect_crop)) {
    (void)fputs("\nERROR: --preview-crop requires --crop and cannot be used "
                "with --detect-crop.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  unsigned int actions =
      (unsigned int)args->detect_crop + (unsigned int)args->preview_crop +
      (unsigned int)args->frame_at + (unsigned int)args->cache_only;
  if (actions > 1) {
    (void)fputs("\nERROR: Choose one of --detect-crop, --preview-crop, "
                "--frame-at, or --cache-only.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if ((args->detect_crop || args->preview_crop || args->frame_at) &&
      (args->rebuild_cache || args->timings)) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: %s applies to 'vfetch play' or 'vfetch cache'.\n",
                  args->rebuild_cache ? "--rebuild-cache" : "--timings");
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return APP_SUCCESS;
}

static AppResult validate_render_scope(const char *options[OPTION_GROUP_COUNT],
                                       const ProgramOptions *args) {
  const bool symbols = strcmp(args->format_arg, "symbols") == 0;
  const bool sixels = strcmp(args->format_arg, "sixels") == 0;
  const bool kitty = strcmp(args->format_arg, "kitty") == 0;
  const char *unsupported = NULL;
  const char *formats = NULL;
  if (!symbols && options[OPTIONS_SYMBOLS]) {
    unsupported = options[OPTIONS_SYMBOLS];
    formats = "symbols";
  } else if (!symbols && !sixels && options[OPTIONS_PALETTE]) {
    unsupported = options[OPTIONS_PALETTE];
    formats = "symbols or sixels";
  } else if (!kitty && !sixels && options[OPTIONS_MULTIPLEXER]) {
    unsupported = options[OPTIONS_MULTIPLEXER];
    formats = "kitty or sixels";
  }
  if (!unsupported) {
    return APP_SUCCESS;
  }
  (void)fprintf(args->diagnostics,
                "\nERROR: %s requires --format %s (current format is %s).\n",
                unsupported,
                formats,
                args->format_arg);
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult parse_positional_input(Command command,
                                        const char *path,
                                        ProgramOptions *args) {
  if (command == COMMAND_FETCH) {
    (void)fputs("\nERROR: fetch takes no video path. Use 'vfetch play'.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (!args->filename) {
    return set_input_path(path, args);
  }
  (void)fprintf(args->diagnostics,
                "\nERROR: Extra input '%s'. A command takes one video.\n",
                path);
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult parse_scoped_option(const ArgumentHandler *handler,
                                     int *index,
                                     int argc,
                                     const char *argv[],
                                     ProgramOptions *args) {
  if (strcmp(handler->name, "--file") == 0 && args->filename) {
    (void)fputs("\nERROR: The input video was already specified.\n",
                args->diagnostics);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (strcmp(handler->name, "--audio") == 0) {
    args->audio = true;
    return APP_SUCCESS;
  }
  if (handler->value &&
      (*index + 1 >= argc || string_has_prefix(argv[*index + 1], "--"))) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: %s requires %s.\n",
                  handler->name,
                  handler->value);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  return process_single_argument(handler, index, argc, argv, args);
}

static bool legacy_text_mode(const char *const options[OPTION_GROUP_COUNT],
                             const ProgramOptions *args) {
  if (args->filename) {
    return false;
  }
  if (args->configured_filename && !args->list_logos && !args->list_modules) {
    return false;
  }
  for (OptionGroup group = OPTIONS_INPUT; group < OPTION_GROUP_COUNT; ++group) {
    if (options[group] && group != OPTIONS_TEXT && group != OPTIONS_REPORT &&
        group != OPTIONS_DIAGNOSTICS) {
      return false;
    }
  }
  return true;
}

static AppResult parse_command_options(int argc,
                                       const char *argv[],
                                       int index,
                                       ProgramOptions *args,
                                       Command command) {
  bool positional_only = false;
  const bool task_syntax = command != COMMAND_LEGACY;
  const char *options[OPTION_GROUP_COUNT] = {0};
  for (; index < argc; ++index) {
    const char *arg = argv[index];
    if (task_syntax && !positional_only && strcmp(arg, "--") == 0) {
      positional_only = true;
      continue;
    }
    if (task_syntax && (positional_only || arg[0] != '-')) {
      AppResult err = parse_positional_input(command, arg, args);
      if (err) {
        return err;
      }
      continue;
    }
    const ArgumentHandler *handler = get_argument_handler(arg);
    if (!handler) {
      return unknown_option(arg, command, args->diagnostics);
    }
    if (!option_applies(command, handler->group)) {
      return misplaced_option(handler, args->diagnostics);
    }
    AppResult err =
        task_syntax
            ? parse_scoped_option(handler, &index, argc, argv, args)
            : process_single_argument(handler, &index, argc, argv, args);
    if (err) {
      return err;
    }
    options[handler->group] = arg;
  }

  args->text_only =
      command == COMMAND_FETCH ||
      (command == COMMAND_LEGACY && legacy_text_mode(options, args));
  if (!args->format_arg) {
    args->format_arg = duplicate_string("symbols");
  }
  if (!args->format_arg) {
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  return task_syntax ? validate_render_scope(options, args) : APP_SUCCESS;
}

static AppResult select_config(int argc,
                               const char *argv[],
                               int *index,
                               const char **path,
                               const ProgramOptions *args) {
  if (*index >= argc || strcmp(argv[*index], "--config") != 0) {
    return APP_SUCCESS;
  }
  const int value = *index + 1;
  if (value >= argc || string_has_prefix(argv[value], "--")) {
    return missing_argument_value(args->diagnostics, "--config");
  }
  *path = argv[value];
  *index = value + 1;
  return APP_SUCCESS;
}

AppResult parse_arguments(int argc, const char *argv[], ProgramOptions *args) {
  const bool help = is_help_command(argc, argv);
  int index = help ? 2 : 1;
  const char *settings = NULL;
  if (!help) {
    AppResult err = select_config(argc, argv, &index, &settings, args);
    if (err) {
      return err;
    }
  }
  Command command = read_command(argc, argv, &index);
  if (has_help_option(argc, argv, false) || (help && index == argc)) {
    return APP_SUCCESS_EXIT_EARLY;
  }
  if (command == COMMAND_CROP) {
    (void)fputs(
        "\nERROR: Choose 'vfetch crop detect' or 'vfetch crop preview'.\n",
        args->diagnostics);
    print_help_hint(args->diagnostics, command);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (help ||
      (command == COMMAND_LEGACY && index < argc && argv[index][0] != '-')) {
    return unknown_command(argv[index], help, args->diagnostics);
  }

  if (command != COMMAND_LEGACY) {
    args->cache_only = command == COMMAND_CACHE;
    args->frame_at = command == COMMAND_FRAME;
    args->detect_crop = command == COMMAND_CROP_DETECT;
    args->preview_crop = command == COMMAND_CROP_PREVIEW;
    args->preview_seconds = args->preview_crop ? -1.0 : 0.0;
  }

  AppResult err = APP_SUCCESS;
  if (!settings || strcmp(settings, "none") != 0) {
    err = read_settings(settings, args);
  }
  if (!err) {
    err = parse_command_options(argc, argv, index, args, command);
  }
  if (!err && !args->text_only && !args->filename &&
      args->configured_filename) {
    err = set_input_path(args->configured_filename, args);
  }
  if (!err) {
    args->verbose = args->verbose || args->debug;
    err = validate_final_arguments(command, args);
  }
  if (err == APP_ERROR_INVALID_ARGUMENT) {
    print_help_hint(args->diagnostics, command);
  }
  return err;
}

AppResult initialize_arguments(ProgramOptions *args, FILE *diagnostics) {
  enum {
    K_DEFAULT_ANIMATION_WIDTH = 80,
    K_DEFAULT_CELL_ASPECT_NUMERATOR = 1,
    K_DEFAULT_CELL_ASPECT_DENOMINATOR = 2,
    K_DEFAULT_PAD_X = 4,
    K_DEFAULT_PAD_Y = 2,
    K_DEFAULT_REFRESH_RATE_HZ = 60,
  };
  if (!args || !diagnostics) {
    return APP_ERROR_INVALID_ARGUMENT;
  }

  *args = (ProgramOptions){.diagnostics = diagnostics};
  const double default_fetch_interval = 5.0;
  args->fetch_interval = default_fetch_interval;
  args->playback_speed = 1.0F;
  args->contrast = 1.0F;
  args->saturation = 1.0F;
  args->gamma = 1.0F;
  args->render_threads = 1;
  args->cache_workers = 1;
  args->cache_buffer_mib = DEFAULT_CACHE_BUFFER_MIB;
  args->width = K_DEFAULT_ANIMATION_WIDTH;
  args->height = 0;
  args->cell_aspect_ratio = (double)K_DEFAULT_CELL_ASPECT_NUMERATOR /
                            (double)K_DEFAULT_CELL_ASPECT_DENOMINATOR;
  args->pad_x = K_DEFAULT_PAD_X;
  args->pad_y = K_DEFAULT_PAD_Y;
  args->fps = 0.0;
  args->refresh_rate = K_DEFAULT_REFRESH_RATE_HZ;
  args->render_options = string_map_new();
  args->module_settings = string_map_new();
  if (!args->render_options || !args->module_settings) {
    return APP_ERROR_MEMORY_ALLOCATION;
  }

  return APP_SUCCESS;
}

void cleanup_arguments(ProgramOptions *args) {
  if (!args) {
    return;
  }

  free(args->filename);
  free(args->audio_filename);
  free(args->colors_arg);
  free(args->fg_color_arg);
  free(args->bg_color_arg);
  free(args->format_arg);
  free(args->configured_filename);
  free(args->module_list);
  free(args->logo_name);

  if (args->render_options) {
    map_free(args->render_options);
  }
  if (args->module_settings) {
    map_free(args->module_settings);
  }
  *args = (ProgramOptions){0};
}
