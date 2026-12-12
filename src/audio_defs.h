/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__AUDIO_DEFS_H
#define SRC__AUDIO_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio_device.h"
#include "platform.h"

typedef struct AudioState {
  AudioDevice *device;
  unsigned int device_sample_rate;
  FileMapping *pcm_cache;
  size_t pcm_sample_frames;
  double playback_speed;
  double pcm_position;
  double pcm_offset_seconds;
  bool reverse;
  double output_latency_seconds;
  uint64_t frames_consumed;
} AudioState;

#endif /* SRC__AUDIO_DEFS_H */
