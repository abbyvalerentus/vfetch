/* SPDX-License-Identifier: Unlicense AND MIT-0 */

#include "audio_device.h"
#include <sys/types.h>
#include <dlfcn.h>
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "audio_device_internal.h"
#include "platform.h"

struct AudioDevice {
  AudioDriver driver;
  AudioOutput output;
  pthread_mutex_t mutex;
  pthread_t worker;
  bool active;
  bool stopping;
  bool failed;
};

bool audio_symbol(void *library,
                  const char *name,
                  void *function,
                  size_t size) {
  void *symbol = dlsym(library, name);
  if (symbol == NULL || size != sizeof(symbol)) {
    return false;
  }
  /* POSIX specifies that dlsym can return the address of a function. */
  memcpy(function, (const void *)&symbol, size);
  return true;
}

bool audio_little_endian(void) {
  const uint16_t value = 1U;
  const unsigned char *bytes = (const unsigned char *)&value;
  return bytes[0] == 1U;
}

void audio_pcm16(int16_t *output, const float *samples, size_t count) {
  for (size_t index = 0U; index < count; ++index) {
    const float sample = samples[index];
    if (sample >= 1.0F) {
      output[index] = INT16_MAX;
    } else if (sample <= -1.0F) {
      output[index] = INT16_MIN;
    } else if (sample < 1.0F) {
      output[index] = (int16_t)(sample * -(float)INT16_MIN);
    } else {
      output[index] = 0;
    }
  }
}

static bool audio_stopping(AudioDevice *device) {
  (void)pthread_mutex_lock(&device->mutex);
  const bool stopping = device->stopping;
  (void)pthread_mutex_unlock(&device->mutex);
  return stopping;
}

static void audio_failed(AudioDevice *device) {
  (void)pthread_mutex_lock(&device->mutex);
  device->failed = true;
  (void)pthread_mutex_unlock(&device->mutex);
}

double audio_seconds(void) {
  enum { K_NANOSECONDS_PER_SECOND = 1000000000 };
  struct timespec now = {0};
  (void)clock_gettime(CLOCK_MONOTONIC, &now);
  const double fractional =
      (double)now.tv_nsec / (double)K_NANOSECONDS_PER_SECOND;
  return (double)now.tv_sec + fractional;
}

typedef struct {
  float samples[AUDIO_BLOCK_FRAMES * AUDIO_CHANNELS];
  size_t offset;
  size_t count;
} AudioBlock;

static ssize_t write_audio_block(AudioDevice *device, AudioBlock *block) {
  enum { AUDIO_IDLE_US = 2000 };
  AudioDriver *driver = &device->driver;
  const ssize_t available = driver->available(driver->context);
  if (available <= 0) {
    if (available == 0) {
      sleep_us(AUDIO_IDLE_US);
    }
    return available;
  }
  const size_t ready = (size_t)available;
  if (block->offset == block->count) {
    block->offset = 0U;
    block->count = ready < AUDIO_BLOCK_FRAMES ? ready : AUDIO_BLOCK_FRAMES;
    device->output.fill(device->output.context, block->samples, block->count);
  }
  const size_t remaining = block->count - block->offset;
  const size_t requested = remaining < ready ? remaining : ready;
  const ssize_t written =
      driver->write(driver->context,
                    block->samples + (block->offset * AUDIO_CHANNELS),
                    requested);
  if (written < 0 || (size_t)written > requested) {
    return -1;
  }
  if (written == 0) {
    sleep_us(AUDIO_IDLE_US);
  }
  block->offset += (size_t)written;
  return written;
}

static void *audio_worker(void *context) {
  enum { AUDIO_LEAD_US = 2000 };
  AudioDevice *device = context;
  AudioBlock block = {0};
  const double start = audio_seconds();
  const double rate = (double)device->driver.sample_rate;
  double submitted = 0.0;
  while (!audio_stopping(device)) {
    /* Some virtual devices accept frames without waiting for their clock. */
    const double played = (audio_seconds() - start) * rate;
    const double window =
        (double)device->driver.buffer_frames + (double)AUDIO_BLOCK_FRAMES;
    if (submitted > played + window) {
      sleep_us(AUDIO_LEAD_US);
      continue;
    }
    const ssize_t written = write_audio_block(device, &block);
    if (written < 0) {
      audio_failed(device);
      break;
    }
    submitted += (double)written;
  }
  return NULL;
}

static bool open_audio_driver(AudioDriver *driver, const AudioOutput *output) {
#if defined(__linux__) && !defined(__ANDROID__)
  if (open_pulse(driver, output) || open_alsa(driver, output) ||
      open_jack(driver, output)) {
    return true;
  }
#endif /* defined(__linux__) && !defined(__ANDROID__) */
#ifdef NATIVE_AUDIO
  return open_native_audio(driver, output);
#else
  (void)driver;
  (void)output;
  return false;
#endif /* NATIVE_AUDIO */
}

AudioDevice *audio_device_open(AudioOutput output) {
  AudioDevice *device = calloc(1U, sizeof(*device));
  if (device == NULL) {
    return NULL;
  }
  device->output = output;
  const int error = pthread_mutex_init(&device->mutex, NULL);
  if (error != 0) {
    free(device);
    errno = error;
    return NULL;
  }
  if (!open_audio_driver(&device->driver, &output)) {
    (void)pthread_mutex_destroy(&device->mutex);
    free(device);
    errno = ENODEV;
    return NULL;
  }
  return device;
}

bool audio_device_start(AudioDevice *device) {
  if (device->active) {
    return true;
  }
  if (!device->driver.start(device->driver.context)) {
    errno = EIO;
    return false;
  }
  device->stopping = false;
  device->failed = false;
  if (device->driver.write != NULL) {
    const int error =
        pthread_create(&device->worker, NULL, audio_worker, device);
    if (error != 0) {
      (void)device->driver.stop(device->driver.context);
      errno = error;
      return false;
    }
  }
  device->active = true;
  return true;
}

bool audio_device_stop(AudioDevice *device) {
  if (!device->active) {
    return true;
  }
  if (device->driver.write != NULL) {
    (void)pthread_mutex_lock(&device->mutex);
    device->stopping = true;
    (void)pthread_mutex_unlock(&device->mutex);
    if (pthread_join(device->worker, NULL) != 0) {
      abort();
    }
  }
  device->active = false;
  if (!device->driver.stop(device->driver.context)) {
    errno = EIO;
    return false;
  }
  return true;
}

bool audio_device_failed(AudioDevice *device) {
  (void)pthread_mutex_lock(&device->mutex);
  const bool failed = device->failed;
  (void)pthread_mutex_unlock(&device->mutex);
  return failed;
}

const char *audio_device_name(const AudioDevice *device) {
  return device->driver.name;
}

unsigned int audio_device_rate(const AudioDevice *device) {
  return device->driver.sample_rate;
}

double audio_device_latency(const AudioDevice *device) {
  return (double)device->driver.buffer_frames / device->driver.sample_rate;
}

void audio_device_close(AudioDevice *device) {
  if (device != NULL) {
    (void)audio_device_stop(device);
    device->driver.close(device->driver.context);
    (void)pthread_mutex_destroy(&device->mutex);
    free(device);
  }
}
