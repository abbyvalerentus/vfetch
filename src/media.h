/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__MEDIA_H
#define SRC__MEDIA_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "config.h"
#include "error.h"

enum { PCM_SAMPLE_RATE = 48000 };

typedef struct MediaReader MediaReader;

typedef struct MediaInfo {
  int width;
  int height;
  double fps;
  double duration;
} MediaInfo;

typedef struct MediaImage {
  uint8_t *pixels;
  struct AVFrame *owner;
  size_t buffer_bytes;
  int width;
  int height;
  int stride;
  double pts;
} MediaImage;

AppResult probe_media(const char *filename, MediaInfo *info);
AppResult open_media_video(const ProgramOptions *args, MediaReader **reader);
char *video_filter_chain(const ProgramOptions *args);
void close_media(MediaReader **reader);
AppResult read_media_image(MediaReader *reader, MediaImage *image);
AppResult
read_media_at(MediaReader **reader, MediaImage *image, double seconds);
AppResult take_media_image(MediaReader *reader, MediaImage *image);
void release_media_image(MediaImage *image);
AppResult seek_media_video(MediaReader *reader, double seconds);
AppResult detect_media_crop(const ProgramOptions *args, CropRect *crop);
typedef struct AudioRange {
  double start;
  double duration;
  bool align_to_video;
} AudioRange;

typedef struct {
  bool (*requested)(void *context);
  void *context;
} MediaCancellation;

AppResult write_media_audio(const char *filename,
                            const AudioRange *range,
                            FILE *output,
                            size_t *sample_frames,
                            const MediaCancellation *stop,
                            double *track_offset);

#endif /* SRC__MEDIA_H */
