/* SPDX-License-Identifier: Unlicense */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "canvas.h"
#include "config.h"
#include "error.h"
#include "fuzz.h"
#include "media.h"
#include "render-threads.h"
#include "src/args.h"
#include "src/video.h"
#include "support.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  enum {
    FORMAT_BYTE,
    COLORS_BYTE,
    COLOR_SPACE_BYTE,
    SYMBOLS_BYTE,
    DITHER_BYTE,
    THRESHOLD_BYTE,
    FLAGS_BYTE,
    WIDTH_BYTE,
    HEIGHT_BYTE,
    IMAGE_LAYOUT_BYTE,
    INPUT_HEADER
  };
  enum {
    DIMENSION_BITS = 3,
    MAX_DIMENSION = 1 << DIMENSION_BITS,
    DIMENSION_MASK = MAX_DIMENSION - 1,
    CHANNELS = 4,
    PADDING_MASK = CHANNELS - 1
  };
  if (size < INPUT_HEADER + 1) {
    return 0;
  }
  const char *formats[] = {"symbols", "sixels", "kitty", "iterm2"};
  const char *colors[] = {"none", "2", "8", "16/8", "16", "240", "256", "full"};
  const char *spaces[] = {"rgb", "din99d"};
  const char *symbols[] = {"none", "ascii", "all", "block,braille", "space"};
  const char *dithers[] = {"none", "bayer4", "floyd-steinberg", "noise"};
  const char *thresholds[] = {"0", "0.25", "0.75", "1"};
  const char *optimizations[] = {
      "none", "all", "skip-cells", "reuse-attributes,repeat-cells"};
  const char *passthroughs[] = {"none", "screen", "tmux"};
  const char *argv[] = {
      "vfetch",
      "--file",
      "synthetic.mkv",
      "--format",
      formats[data[FORMAT_BYTE] % (sizeof(formats) / sizeof((formats)[0]))],
      "--colors",
      colors[data[COLORS_BYTE] % (sizeof(colors) / sizeof((colors)[0]))],
      "--color-space",
      spaces[data[COLOR_SPACE_BYTE] % (sizeof(spaces) / sizeof((spaces)[0]))],
      "--symbols",
      symbols[data[SYMBOLS_BYTE] % (sizeof(symbols) / sizeof((symbols)[0]))],
      "--dither-mode",
      dithers[data[DITHER_BYTE] % (sizeof(dithers) / sizeof((dithers)[0]))],
      "--alpha-threshold",
      thresholds[data[THRESHOLD_BYTE] %
                 (sizeof(thresholds) / sizeof((thresholds)[0]))],
      "--optimize",
      optimizations[(data[FLAGS_BYTE] >> 1) %
                    (sizeof(optimizations) / sizeof((optimizations)[0]))],
      "--passthrough",
      passthroughs[(data[FLAGS_BYTE] >> 3) %
                   (sizeof(passthroughs) / sizeof((passthroughs)[0]))],
      "--chroma",
      "00FF00:0.35",
      "--fill",
      "*.·",
      "--fg-only",
  };
  ProgramOptions args = {0};
  if (initialize_arguments(&args, stderr) != APP_SUCCESS ||
      parse_arguments((int)(sizeof(argv) / sizeof((argv)[0])) -
                          (data[FLAGS_BYTE] % 2),
                      argv,
                      &args) != APP_SUCCESS) {
    abort();
  }

  args.width = 1 + (data[WIDTH_BYTE] % 3);
  args.height = 1 + (data[HEIGHT_BYTE] % 3);
  args.cell_px_w = 1 + ((data[WIDTH_BYTE] >> 2) % MAX_DIMENSION);
  args.cell_px_h = 1 + ((data[HEIGHT_BYTE] >> 2) % MAX_DIMENSION);
  set_render_thread_count(1);

  uint8_t pixels[MAX_DIMENSION * ((MAX_DIMENSION * CHANNELS) + CHANNELS)];
  int width = 1 + (data[IMAGE_LAYOUT_BYTE] & DIMENSION_MASK);
  int height =
      1 + ((data[IMAGE_LAYOUT_BYTE] >> DIMENSION_BITS) & DIMENSION_MASK);
  int stride =
      (width * CHANNELS) +
      ((data[IMAGE_LAYOUT_BYTE] >> (2 * DIMENSION_BITS)) & PADDING_MASK);
  for (int index = 0; index < stride * height; ++index) {
    pixels[index] =
        data[INPUT_HEADER + ((size_t)index % (size - INPUT_HEADER))];
  }
  MediaImage image = {
      .pixels = pixels, .width = width, .height = height, .stride = stride};
  Canvas *canvas = NULL;
  if (configure_canvas(&canvas, &args) != APP_SUCCESS) {
    abort();
  }
  StringBuffer *rendered = render_image(canvas, &image, &args);
  if (!rendered ||
      !utf8_validate(rendered->str, (ptrdiff_t)rendered->len, NULL)) {
    abort();
  }
  string_release(rendered, true);
  canvas_unref(canvas);
  cleanup_arguments(&args);
  return 0;
}
