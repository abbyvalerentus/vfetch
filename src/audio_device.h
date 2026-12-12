/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_AUDIO_DEVICE_H
#define SRC_AUDIO_DEVICE_H

#include <stdbool.h>
#include <stddef.h>

enum { AUDIO_CHANNELS = 2, AUDIO_BLOCK_FRAMES = 480 };

typedef struct AudioDevice AudioDevice;

typedef struct {
  void (*fill)(void *context, float *output, size_t frames);
  void *context;
  unsigned int sample_rate;
} AudioOutput;

AudioDevice *audio_device_open(AudioOutput output);
bool audio_device_start(AudioDevice *device);
bool audio_device_stop(AudioDevice *device);
bool audio_device_failed(AudioDevice *device);
const char *audio_device_name(const AudioDevice *device);
unsigned int audio_device_rate(const AudioDevice *device);
double audio_device_latency(const AudioDevice *device);
void audio_device_close(AudioDevice *device);

#endif /* SRC_AUDIO_DEVICE_H */
