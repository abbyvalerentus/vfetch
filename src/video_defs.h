/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__VIDEO_DEFS_H
#define SRC__VIDEO_DEFS_H

#include <sys/types.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "cache.h"
#include "platform.h"

typedef struct CacheFiles {
  FILE *data_file;
  FILE *meta_file;
  uint64_t next_offset;
} CacheFiles;

typedef struct CacheFilePaths {
  char *data_file_path;
  char *meta_file_path;
} CacheFilePaths;

enum { MD5_DIGEST_BYTES = 16 };

typedef struct {
  int64_t file_size;
  int64_t file_mtime;
  int64_t file_mtime_ns;
  uint32_t width;
  uint32_t height;
  int cell_px_w;
  int cell_px_h;
  double cell_aspect_ratio;
  uint8_t symbols_md5[MD5_DIGEST_BYTES];
  uint8_t colors_md5[MD5_DIGEST_BYTES];
  uint8_t fg_md5[MD5_DIGEST_BYTES];
  uint8_t bg_md5[MD5_DIGEST_BYTES];
  uint8_t format_md5[MD5_DIGEST_BYTES];
  uint8_t opts_md5[MD5_DIGEST_BYTES];
  uint32_t version_tag;
} CacheKey;

typedef struct VideoAnimationArgs {
  FrameMetadata *frames;
  char *data_map;
  char *screen_buffer;
  off_t data_file_size;
  size_t num_frames;
  size_t screen_buffer_size;
  uint32_t video_x;
  uint32_t video_y;
  bool have_video_position;
} VideoAnimationArgs;

typedef struct AnimationResources {
  FILE *meta_stream;
  FileMapping *mapped_file;
  VideoAnimationArgs anim_args;
  off_t data_file_size;
} AnimationResources;

#endif /* SRC__VIDEO_DEFS_H */
