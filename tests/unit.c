/* SPDX-License-Identifier: Unlicense */

#include <assert.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "audio_device_internal.h"
#include "config.h"
#include "error.h"
#include "internal/base64.h"
#include "platform.h"
#include "src/args.h"
#include "src/cache.h"
#include "src/media.h"
#include "support.h"
#include "temporary_stream.h"

typedef struct ArgumentCase {
  const char *option;
  const char *accepted;
  const char *rejected;
} ArgumentCase;

static const ArgumentCase OPTIONS[] = {
    {"--file", "movie.mp4|'/tmp/a b.mkv'", NULL},
    {"--size", "1|65535|80x20|65535x65535", "0|-1|65536|10x|10x0|10x20x30|x5"},
    {"--cell-aspect", "0.01|0.50|1", "0|-0.1|nan|inf|1e2"},
    {"--cell-size", "1x1|6x12|65535x65535", "0x1|1x0|65536x1|12|2x3x4"},
    {"--pad", "0|2|4:2|0:0", "-1|4:-2|4:|:3|1:2:3|65536:0"},
    {"--fps", "0.01|23.98|24|60", "0|-5|2.345|1e2|nan"},
    {"--refresh-rate", "1|60|65535", "0|-1|65536|1.5|1e2"},
    {"--fetch-tool", "none", "wrong"},
    {"--fetch-interval", "0|2.5|10.75|static", "-1|2.000|nan|once"},
    {"--format", "symbols|sixels|kitty|iterm2", "sixel|wrong"},
    {"--colors", "none|2|8|16/8|16|240|256|full", "0|15|257|truecolor"},
    {"--fg", "00FF00|'#1234ef'", "GGGGGG|12345|1234567|''"},
    {"--bg", "abcdef|'#000000'", "x0FF00|#12|abcd"},
    {"--symbols", "all|none|ascii|block,braille,stipple|+block,-dot", "nope"},
    {"--fill", "'.·'|''", NULL},
    {"--fill-symbols", "all|none|block|braille,stipple", "invalid"},
    {"--color-space", "rgb|din99d", "DIN99d|yuv"},
    {"--audio-file", "other.wav|'other audio.wav'", NULL},
    {"--crop",
     "1:1:0:0|32:24:16:12|2147483647:1:0:0",
     "0:1:0:0|1:0:0:0|1:1:-1:0|1:1:0:-1|1:2:3|1:2:3:4:5|2147483648:1:0:0|''"},
    {"--rotate", "0|90|-90|180|270|-540", "1|45|90.0|9999999999999999999990"},
    {"--chroma",
     "00FF00|00FF00:0|00FF00:0.15|00FF00:1|'#FF0000:0.2'",
     "''|green|00FF00:|00FF00:-0.01|00FF00:1.01|00FF00:0.001|00FF00:0:1"},
    {"--start", "0|0.25|8.001|2147483647", "-0.01|0.0001|nan|2147483648"},
    {"--duration", "0.001|5|10.25", "0|-1|0.0001|inf"},
    {"--frame-at", "0|5|23.125", "-1|1.2345|nan"},
    {"--fit", "contain|cover|stretch", "fit|fit-to-window"},
    {"--layout", "left|right|above|below", "bottom|top|center"},
    {"--loop-mode", "repeat|ping-pong", "forward|none"},
    {"--cache-workers", "1|2|4|64|auto", "0|-1|65|1.5|''|AUTO"},
    {"--cache-buffer-mib", "1|64|128|4096", "0|-1|4097|1.5|auto|''"},
    {"--threads", "-1|0|1|4|2147483647", "-2|2147483648|1.5|''"},
    {"--playback-speed", "0.01|0.75|1|2|100", "0|0.009|100.01|-1|1.123|1e1"},
    {"--contrast", "-1000|0|1|1000", "-1000.01|1000.01|1.123"},
    {"--brightness", "-1|0|1", "-1.01|1.01|0.001"},
    {"--saturation", "0|1|3", "-0.01|3.01|0.001"},
    {"--gamma", "0.1|1|10", "0.09|10.01|1.001"},
    {"--hue", "-180|0|180", "-180.01|180.01|1.001"},
    {"--sharpen", "-1.5|0|5", "-1.51|5.01|1.001"},
    {"--passthrough", "none|screen|tmux", "auto|bad"},
    {"--dither-mode", "none|bayer4|floyd-steinberg|noise", "random"},
    {"--dither", "none|bayer4|floyd-steinberg|noise", "random"},
    {"--dither-grain", "1x1|2x4|4x2|8x8", "0x0|3x4|4x9|2X4|1x1x1"},
    {"--dither-intensity", "0|0.25|1|2.5", "-0.01|1.001|nan"},
    {"--work", "1|5|9", "0|10|2.5"},
    {"--color-extractor", "average|median", "mode"},
    {"--preprocess", "true|false|on|off", "yes|0"},
    {"--optimize",
     "none|all|reuse-attributes|skip-cells|repeat-cells|reuse-attributes,skip-"
     "cells,repeat-cells",
     "all,repeat-cells|none,skip-cells|unknown|''"},
    {"--alpha-threshold", "0|0.5|1", "-0.01|1.01|0.123"},
    {"--threshold", "0|0.5|1", "-0.01|1.01|0.123"},
};

static AppResult
parse_command(const char *command, ProgramOptions *args, FILE *diagnostics) {
  char **argv = command_argv(command);
  assert(argv != NULL);
  const size_t count = strings_count(argv);
  const char **arguments =
      (const char **)allocate_array(count, sizeof(*arguments), false);
  for (size_t index = 0; index < count; ++index) {
    arguments[index] = argv[index];
  }
  assert(count <= INT_MAX);
  assert(initialize_arguments(args, diagnostics) == APP_SUCCESS);
  AppResult error = parse_arguments((int)count, arguments, args);
  free((void *)arguments);
  strings_free(argv);
  return error;
}

static void
expect_parse(const char *command, AppResult want, FILE *diagnostics) {
  ProgramOptions args = {0};
  AppResult got = parse_command(command, &args, diagnostics);
  if (got != want) {
    (void)fprintf(stderr,
                  "Unexpected result for %s: %d (expected %d)\n",
                  command,
                  (int)got,
                  (int)want);
  }
  assert((got) == (want));
  cleanup_arguments(&args);
  cleanup_arguments(&args);
}

static void check_values(const ArgumentCase *test,
                         const char *values,
                         AppResult want,
                         FILE *diagnostics) {
  if (!values) {
    return;
  }
  char **variants = string_split(values, "|", -1);
  for (char **variant = variants; *variant; variant++) {
    char *command =
        format_text("vfetch --file movie.mp4 %s %s", test->option, *variant);
    expect_parse(command, want, diagnostics);
    free(command);
  }
  strings_free(variants);
}

static void check_option(const void *data) {
  const ArgumentCase *test = data;
  FILE *diagnostics = fopen("/dev/null", "w");
  assert((diagnostics) != NULL);
  check_values(test, test->accepted, APP_SUCCESS, diagnostics);
  check_values(test, test->rejected, APP_ERROR_INVALID_ARGUMENT, diagnostics);
  char *missing = format_text("vfetch --file movie.mp4 %s", test->option);
  expect_parse(missing, APP_ERROR_INVALID_ARGUMENT, diagnostics);
  free(missing);
  assert((fclose(diagnostics)) == (0));
}

static void check_combinations(void) {
  FILE *diagnostics = fopen("/dev/null", "w");
  assert((diagnostics) != NULL);
  expect_parse("vfetch", APP_SUCCESS, diagnostics);
  expect_parse("vfetch --bogus", APP_ERROR_INVALID_ARGUMENT, diagnostics);
  expect_parse("vfetch --bogus --help", APP_SUCCESS_EXIT_EARLY, diagnostics);
  expect_parse("vfetch --file clip.mkv --preview-crop",
               APP_ERROR_INVALID_ARGUMENT,
               diagnostics);
  expect_parse(
      "vfetch --file clip.mkv --preview-crop --crop 1:1:0:0 --detect-crop",
      APP_ERROR_INVALID_ARGUMENT,
      diagnostics);
  expect_parse("vfetch --file clip.mkv --crop 1:1:0:0 --preview-crop -1",
               APP_ERROR_INVALID_ARGUMENT,
               diagnostics);
  expect_parse("vfetch --file clip.mkv --crop 1:1:0:0 --preview-crop 0.0001",
               APP_ERROR_INVALID_ARGUMENT,
               diagnostics);

  assert(fclose(diagnostics) == 0);
}

static void check_audio_defaults(FILE *diagnostics) {
  ProgramOptions args = {0};
  assert(
      (parse_command("vfetch --file clip.mkv --audio", &args, diagnostics)) ==
      (APP_SUCCESS));
  assert(args.audio);
  assert(!args.no_audio_sync);
  assert((args.audio_filename) == NULL);
  assert((args.width) == (80));
  assert((args.cache_workers) == (1));
  assert((args.cache_buffer_mib) == (128));
  assert((args.render_threads) == (1));
  assert(strcmp(args.format_arg, "symbols") == 0);
  assert(fabsf(args.playback_speed - 1.0F) <= FLT_EPSILON);
  cleanup_arguments(&args);
}

static void check_render_overrides(const ProgramOptions *args) {
  assert((args->rotation) == (270));
  assert((args->crop.left) == (16));
  assert((args->crop.top) == (12));
  assert((args->crop.width) == (32));
  assert((args->crop.height) == (24));
  assert((args->width) == (3));
  assert((args->cache_workers) == (0));
  assert((args->cache_buffer_mib) == (24));
  assert((args->height) == (2));
  assert((args->cell_px_w) == (6));
  assert((args->cell_px_h) == (12));
  assert((args->pad_x) == (4));
  assert((args->pad_y) == (2));
  assert(strcmp(args->format_arg, "kitty") == 0);
  assert(map_contains(args->render_options, "--fg-only"));
}

static void check_overrides(FILE *diagnostics) {
  ProgramOptions args = {0};

  assert(
      (parse_command("vfetch --file old --file clip.mkv --audio alternate.wav "
                     "--loop --debug --verbose --fg-only --no-audio-sync "
                     "--mirror --invert --reverse --rotate -90 --crop "
                     "32:24:16:12 --preview-crop 0.125 "
                     "--playback-speed 0.75 --fetch-interval static --size 3x2 "
                     "--pad 4:2 --cell-size 6x12 "
                     "--threshold 0.1 --alpha-threshold 0.8 --format kitty "
                     "--cache-workers auto --cache-buffer-mib 24",
                     &args,
                     diagnostics)) == (APP_SUCCESS));
  assert(strcmp(args.filename, "clip.mkv") == 0);
  assert(strcmp(args.audio_filename, "alternate.wav") == 0);
  assert(args.audio && args.loop && args.debug && args.verbose);
  assert(args.no_audio_sync);
  assert(args.mirror && args.invert && args.reverse);
  assert(args.preview_crop && args.alpha_threshold_set);
  const double preview_seconds = 0.125;
  const float speed = 0.75F;
  assert(fabs(args.preview_seconds - preview_seconds) <= DBL_EPSILON);
  assert(fabsf(args.playback_speed - speed) <= FLT_EPSILON);
  assert(fabs(args.fetch_interval + 1.0) <= DBL_EPSILON);
  check_render_overrides(&args);
  cleanup_arguments(&args);
}

static void check_clip_options(FILE *diagnostics) {
  ProgramOptions args = {0};
  expect_parse("vfetch --file clip.mkv --cache-only --frame-at 0",
               APP_ERROR_INVALID_ARGUMENT,
               diagnostics);
  expect_parse(
      "vfetch --file clip.mkv --frame-at 1 --crop 2:2:0:0 --preview-crop",
      APP_ERROR_INVALID_ARGUMENT,
      diagnostics);
  assert(
      (parse_command(
          "vfetch --file clip.mkv --start 1.25 --start 0 --duration 5.25 --fit "
          "cover "
          "--fit stretch --layout below --loop-mode ping-pong --cache-only",
          &args,
          diagnostics)) == (APP_SUCCESS));
  const double clip_duration = 5.25;
  assert(fabs(args.clip_start) <= DBL_EPSILON);
  assert(fabs(args.clip_duration - clip_duration) <= DBL_EPSILON);
  assert((args.fit) == (FIT_STRETCH));
  assert((args.layout) == (LAYOUT_BELOW));
  assert(args.loop && args.ping_pong && args.cache_only);
  assert(!(map_contains(args.render_options, "--start")));
  assert(!(map_contains(args.render_options, "--fit")));
  cleanup_arguments(&args);
  expect_parse("vfetch --file clip.mkv --detect-crop --verbose",
               APP_SUCCESS,
               diagnostics);
  expect_parse("vfetch --file clip.mkv --crop 1:1:0:0 --preview-crop",
               APP_SUCCESS,
               diagnostics);
}

static void check_option_sets(void) {
  FILE *diagnostics = fopen("/dev/null", "w");
  assert(diagnostics != NULL);
  check_audio_defaults(diagnostics);
  check_overrides(diagnostics);
  check_clip_options(diagnostics);
  assert(fclose(diagnostics) == 0);
}

typedef struct {
  FrameMetadata *records;
  size_t length;
} MetadataInput;

static size_t check_metadata(MetadataInput input, uint64_t payload_size) {
  FILE *stream = temporary_stream();
  assert(stream != NULL);
  assert(fwrite(input.records, 1U, input.length, stream) == input.length);
  assert(fseek(stream, 0L, SEEK_SET) == 0);
  size_t result = validate_cache_metadata(stream, payload_size);
  assert(fclose(stream) == 0);
  return result;
}

static void check_cache(void) {
  static const FrameMetadata valid[] = {
      {0, 8, 0.0}, {8, 9, 0.05}, {17, 1, 0.10}};
  FrameMetadata frames[sizeof(valid) / sizeof(valid[0])];
  memcpy(frames, valid, sizeof(frames));
  const MetadataInput complete = {.records = frames, .length = sizeof(frames)};
  const MetadataInput truncated = {.records = frames,
                                   .length = sizeof(frames) - 1};
  const MetadataInput empty = {.records = frames, .length = 0};
  assert((check_metadata(complete, 18)) == (3));
  assert((check_metadata(complete, 17)) == (0));
  assert((check_metadata(complete, 19)) == (0));
  assert((check_metadata(truncated, 18)) == (0));
  assert((check_metadata(truncated, 17)) == (0));
  assert((check_metadata(empty, 0)) == (0));

  static const FrameMetadata invalid[] = {{7, 9, 0.05},
                                          {9, 9, 0.05},
                                          {8, 0, 0.05},
                                          {8, UINT64_MAX, 0.05},
                                          {8, 9, 0.0},
                                          {8, 9, -0.25},
                                          {8, 9, (double)NAN},
                                          {8, 9, (double)INFINITY}};
  for (size_t i = 0; i < (sizeof(invalid) / sizeof((invalid)[0])); i++) {
    frames[1] = invalid[i];
    assert((check_metadata(complete, 18)) == (0));
  }
  FrameMetadata largest = {0, UINT64_MAX, 0.0};
  assert((check_metadata(
             (MetadataInput){.records = &largest, .length = sizeof(largest)},
             UINT64_MAX)) == (1));
}

static void check_media_audio(const char *path) {
  FILE *audio = temporary_stream();
  assert((audio) != NULL);
  size_t samples = 0;
  double offset = 0.0;
  assert((write_media_audio(path, NULL, audio, &samples, NULL, &offset)) ==
         (APP_SUCCESS));
  assert((samples) > (4800));
  assert(isfinite(offset));
  const long pcm_size = ftell(audio);
  assert(pcm_size >= 0);
  assert((size_t)pcm_size == samples * 2U * sizeof(float));
  assert(fseek(audio, 0L, SEEK_SET) == 0);
  const float audible_threshold = 0.002F;
  bool audible = false;
  for (size_t i = 0; i < (size_t)pcm_size; i += sizeof(float)) {
    float value = 0;
    assert(fread(&value, sizeof(value), 1U, audio) == 1U);
    assert(isfinite(value));
    audible |= fabsf(value) > audible_threshold;
  }
  assert(audible);
  assert(fclose(audio) == 0);
}

static void check_media(const void *name) {
  const char *directory = getenv("TEST_MEDIA_DIR");
  if (!directory) {
    return;
  }
  char *path = path_join((PathParts){.base = directory, .component = name});
  MediaInfo info = {0};
  assert((probe_media(path, &info)) == (APP_SUCCESS));
  assert((info.width) == (64));
  assert((info.height) == (48));
  assert((info.fps) > (0.0));

  enum { CROP_WIDTH = 20, CROP_HEIGHT = 16, ROTATION = 90 };
  ProgramOptions args = {.filename = path,
                         .crop = {CROP_WIDTH, CROP_HEIGHT, 4, 4},
                         .rotation = ROTATION,
                         .contrast = 1,
                         .saturation = 1,
                         .gamma = 1};
  MediaReader *reader = NULL;
  assert((open_media_video(&args, &reader)) == (APP_SUCCESS));
  MediaImage frame = {0};
  assert((read_media_image(reader, &frame)) == (APP_SUCCESS));
  assert((frame.pixels) != NULL);
  assert(frame.width == CROP_HEIGHT);
  assert(frame.height == CROP_WIDTH);
  assert((frame.stride) >= (frame.width * 4));
  assert((frame.pts) >= (0.0));
  assert((seek_media_video(reader, 0.0)) == (APP_SUCCESS));
  assert((read_media_image(reader, &frame)) == (APP_SUCCESS));
  close_media(&reader);
  assert((reader) == NULL);

  check_media_audio(path);
  free(path);
}

static void check_selected_samples(FILE *audio, size_t samples) {
  enum { EXPECTED_FRAMES = 12000 };
  const float sample = 0.25F;
  const float tolerance = 0.00001F;
  assert(samples == EXPECTED_FRAMES);
  const size_t bytes = samples * 2 * sizeof(float);
  for (size_t index = 0; index < bytes; index += sizeof(float)) {
    float value = 0.0F;
    assert(fread(&value, sizeof(value), 1U, audio) == 1U);
    assert(fabsf(value - sample) <= tolerance);
  }
}

static void check_range_samples(const char *path,
                                const AudioRange *range,
                                bool expect_samples) {
  const double tolerance = 0.00001;
  FILE *audio = temporary_stream();
  assert((audio) != NULL);
  double offset = 0.0;
  size_t samples = 0;
  assert((write_media_audio(path, range, audio, &samples, NULL, &offset)) ==
         (APP_SUCCESS));
  const long bytes = ftell(audio);
  assert(bytes >= 0);
  if (expect_samples) {
    assert(fabs(offset - range->start) <= tolerance);
    assert((size_t)bytes == samples * 2U * sizeof(float));
    assert(fseek(audio, 0L, SEEK_SET) == 0);
    check_selected_samples(audio, samples);
  } else {
    assert((samples) == (0));
    assert((bytes) == (0));
  }
  assert(fclose(audio) == 0);
}

static void check_audio_range(void) {
  const char *directory = getenv("TEST_MEDIA_DIR");
  if (!directory) {
    return;
  }
  char *path =
      path_join((PathParts){.base = directory, .component = "timeline.wav"});
  static const AudioRange ranges[] = {{.start = 5.25, .duration = 0.25},
                                      {.start = 20.0, .duration = 1.0}};
  for (size_t i = 0; i < sizeof(ranges) / sizeof(*ranges); ++i) {
    check_range_samples(path, &ranges[i], i == 0U);
  }
  free(path);
}

static void check_empty_split_delimiter(void) {
  char **parts = string_split("one value", "", -1);
  assert(strings_count(parts) == 1U);
  assert(strcmp(parts[0], "one value") == 0);
  strings_free(parts);
}

static void check_base64_chunks(void) {
  static const char input[] = "foobar";
  static const char *const expected[] = {
      "prefix:",
      "prefix:Zg==",
      "prefix:Zm8=",
      "prefix:Zm9v",
      "prefix:Zm9vYg==",
      "prefix:Zm9vYmE=",
      "prefix:Zm9vYmFy",
  };
  for (size_t length = 0U; length < sizeof(input); ++length) {
    for (size_t split = 0U; split <= length; ++split) {
      Base64 encoder;
      base64_init(&encoder);
      StringBuffer *output = string_new("prefix:");
      base64_encode(&encoder, output, input, split);
      base64_encode(&encoder, output, input + split, length - split);
      base64_encode_end(&encoder, output);
      assert(strcmp(output->str, expected[length]) == 0);
      (void)string_release(output, true);
    }
  }
}

static void test_pcm16_conversion(void) {
  const float samples[] = {-2.0F, -1.0F, -0.5F, 0.0F, 0.5F, 1.0F, 2.0F, NAN};
  const int16_t expected[] = {
      INT16_MIN, INT16_MIN, -16384, 0, 16384, INT16_MAX, INT16_MAX, 0};
  int16_t converted[sizeof(expected) / sizeof(expected[0])] = {0};

  audio_pcm16(converted, samples, sizeof(samples) / sizeof(samples[0]));
  assert(memcmp(converted, expected, sizeof(expected)) == 0);
}

int main(void) {
  test_pcm16_conversion();
  check_empty_split_delimiter();
  check_base64_chunks();
  for (size_t index = 0U; index < sizeof(OPTIONS) / sizeof(OPTIONS[0]);
       ++index) {
    check_option(&OPTIONS[index]);
  }
  check_combinations();
  check_option_sets();
  check_cache();
  check_media("av.mpg");
  check_media("av.mp4");
  check_media("av.mkv");
  check_media("av.webm");
  check_audio_range();
  return EXIT_SUCCESS;
}
