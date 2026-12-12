/* SPDX-License-Identifier: Unlicense AND MIT-0 */

#include "audio_device_internal.h"
#if defined(__linux__) && !defined(__ANDROID__)
#  include <sys/types.h>
#  include <dlfcn.h>
#  include <errno.h>
#  include <stdbool.h>
#  include <stdint.h>
#  include <stdlib.h>
#  include "audio_device.h"

/* The dynamic library fixes this ABI tag. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
typedef struct _snd_pcm AlsaPcm;

typedef struct {
  void *library;
  AlsaPcm *pcm;
  bool pcm16;
  int (*snd_pcm_open)(AlsaPcm **pcm, const char *device, int stream, int flags);
  int (*snd_pcm_close)(AlsaPcm *pcm);
  int (*snd_config_update_free_global)(void);
  int (*snd_pcm_format_value)(const char *format);
  int (*snd_pcm_set_params)(AlsaPcm *pcm,
                            int format,
                            int access,
                            unsigned int channels,
                            unsigned int rate,
                            int soft_resample,
                            unsigned int latency);
  int (*snd_pcm_get_params)(AlsaPcm *pcm,
                            unsigned long *buffer,
                            unsigned long *period);
  int (*snd_pcm_prepare)(AlsaPcm *pcm);
  int (*snd_pcm_drop)(AlsaPcm *pcm);
  long (*snd_pcm_avail_update)(AlsaPcm *pcm);
  long (*snd_pcm_writei)(AlsaPcm *pcm,
                         const void *samples,
                         unsigned long frames);
  int (*snd_pcm_recover)(AlsaPcm *pcm, int error, int silent);
} Alsa;

static void alsa_close(void *context) {
  Alsa *alsa = context;
  if (alsa->pcm != NULL) {
    (void)alsa->snd_pcm_close(alsa->pcm);
  }
  if (alsa->snd_config_update_free_global != NULL) {
    (void)alsa->snd_config_update_free_global();
  }
  if (alsa->library != NULL) {
    (void)dlclose(alsa->library);
  }
  free(alsa);
}

static bool
alsa_set_format(Alsa *alsa, const AudioOutput *output, const char *format) {
  enum {
    ALSA_PLAYBACK = 0,
    ALSA_NONBLOCK = 1,
    ALSA_RW_INTERLEAVED = 3,
    ALSA_LATENCY_US = 48000
  };
  if (alsa->snd_pcm_open(&alsa->pcm, "default", ALSA_PLAYBACK, ALSA_NONBLOCK) <
      0) {
    return false;
  }
  if (alsa->snd_pcm_set_params(alsa->pcm,
                               alsa->snd_pcm_format_value(format),
                               ALSA_RW_INTERLEAVED,
                               AUDIO_CHANNELS,
                               output->sample_rate,
                               1,
                               ALSA_LATENCY_US) == 0) {
    return true;
  }
  (void)alsa->snd_pcm_close(alsa->pcm);
  alsa->pcm = NULL;
  return false;
}

static bool alsa_configure(Alsa *alsa, const AudioOutput *output) {
  const bool little_endian = audio_little_endian();
  const char *float_format = little_endian ? "FLOAT_LE" : "FLOAT_BE";
  if (alsa_set_format(alsa, output, float_format)) {
    return true;
  }
  const char *integer_format = little_endian ? "S16_LE" : "S16_BE";
  alsa->pcm16 = true;
  return alsa_set_format(alsa, output, integer_format);
}

static bool alsa_prepare(void *context) {
  Alsa *alsa = context;
  return alsa->snd_pcm_prepare(alsa->pcm) == 0;
}

static bool alsa_stop(void *context) {
  Alsa *alsa = context;
  return alsa->snd_pcm_drop(alsa->pcm) == 0;
}

static ssize_t alsa_frames(Alsa *alsa, long result) {
  if (result >= 0) {
    return result;
  }
  if (result == -EAGAIN || result == -EINTR) {
    return 0;
  }
  if (result == -EPIPE || result == -ESTRPIPE) {
    /* Recover without letting a suspended device block the playback thread. */
    return alsa->snd_pcm_recover(alsa->pcm, -EPIPE, 1) == 0 ? 0 : -1;
  }
  return -1;
}

static ssize_t alsa_available(void *context) {
  Alsa *alsa = context;
  return alsa_frames(alsa, alsa->snd_pcm_avail_update(alsa->pcm));
}

static ssize_t alsa_write(void *context, const float *samples, size_t frames) {
  Alsa *alsa = context;
  if (alsa->pcm16) {
    int16_t converted[AUDIO_BLOCK_FRAMES * AUDIO_CHANNELS];
    audio_pcm16(converted, samples, frames * AUDIO_CHANNELS);
    return alsa_frames(alsa,
                       alsa->snd_pcm_writei(alsa->pcm, converted, frames));
  }
  return alsa_frames(alsa, alsa->snd_pcm_writei(alsa->pcm, samples, frames));
}

bool open_alsa(AudioDriver *driver, const AudioOutput *output) {
  Alsa *alsa = calloc(1U, sizeof(*alsa));
  if (alsa == NULL) {
    return false;
  }
  alsa->library = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
  void *library = alsa->library;
  unsigned long buffer = 0UL;
  unsigned long period = 0UL;
  if (library == NULL || !AUDIO_SYMBOL(library, alsa, snd_pcm_open) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_close) ||
      !AUDIO_SYMBOL(library, alsa, snd_config_update_free_global) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_format_value) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_set_params) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_get_params) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_prepare) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_drop) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_avail_update) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_writei) ||
      !AUDIO_SYMBOL(library, alsa, snd_pcm_recover) ||
      !alsa_configure(alsa, output) ||
      alsa->snd_pcm_get_params(alsa->pcm, &buffer, &period) != 0) {
    alsa_close(alsa);
    return false;
  }
  *driver = (AudioDriver){.name = "ALSA",
                          .context = alsa,
                          .sample_rate = output->sample_rate,
                          .buffer_frames = buffer,
                          .start = alsa_prepare,
                          .stop = alsa_stop,
                          .available = alsa_available,
                          .write = alsa_write,
                          .close = alsa_close};
  return true;
}
#endif /* defined(__linux__) && !defined(__ANDROID__) */
