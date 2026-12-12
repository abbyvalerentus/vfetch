/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_AUDIO_DEVICE_INTERNAL_H
#define SRC_AUDIO_DEVICE_INTERNAL_H

#include <sys/types.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "audio_device.h"

#if defined(__OpenBSD__) || defined(__NetBSD__)
#  define AUDIO4
#  define NATIVE_AUDIO
#elif defined(__FreeBSD__) || defined(__DragonFly__)
#  define OSS
#  define NATIVE_AUDIO
#elif defined(AUDIO_USE_SNDIO)
#  define NATIVE_AUDIO
#endif /* defined(__OpenBSD__) || defined(__NetBSD__) */

typedef struct {
  const char *name;
  void *context;
  unsigned int sample_rate;
  unsigned long buffer_frames;
  bool (*start)(void *context);
  bool (*stop)(void *context);
  ssize_t (*available)(void *context);
  ssize_t (*write)(void *context, const float *samples, size_t frames);
  void (*close)(void *context);
} AudioDriver;

bool open_alsa(AudioDriver *driver, const AudioOutput *output);
bool open_pulse(AudioDriver *driver, const AudioOutput *output);
bool open_jack(AudioDriver *driver, const AudioOutput *output);
bool open_native_audio(AudioDriver *driver, const AudioOutput *output);
bool audio_symbol(void *library, const char *name, void *function, size_t size);
double audio_seconds(void);
bool audio_little_endian(void);
void audio_pcm16(int16_t *output, const float *samples, size_t count);

#define AUDIO_SYMBOL(library, api, name)                                       \
  audio_symbol((library), #name, (void *)&(api)->name, sizeof((api)->name))

#endif /* SRC_AUDIO_DEVICE_INTERNAL_H */
