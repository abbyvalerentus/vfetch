/* SPDX-License-Identifier: Unlicense AND MIT-0 */

#include <sys/types.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "audio_device.h"
#include "audio_device_internal.h"
#include "platform.h"

typedef struct pa_mainloop PulseLoop;
typedef struct pa_mainloop_api PulseApi;
typedef struct pa_context PulseContext;
typedef struct pa_stream PulseStream;
typedef struct pa_operation PulseOperation;
typedef struct pa_channel_map PulseChannelMap;
typedef struct pa_cvolume PulseVolume;
typedef struct pa_spawn_api PulseSpawn;
typedef void (*PulseSuccess)(PulseStream *stream, int success, void *context);
typedef void (*PulseFree)(void *data);

/* The dynamic library fixes this ABI tag. */
/* NOLINTNEXTLINE(readability-identifier-naming) */
typedef struct pa_sample_spec {
  int format;
  uint32_t rate;
  uint8_t channels;
} PulseSampleSpec;

/* The dynamic library fixes this ABI tag. */
/* NOLINTNEXTLINE(readability-identifier-naming) */
typedef struct pa_buffer_attr {
  uint32_t maxlength;
  uint32_t tlength;
  uint32_t prebuf;
  uint32_t minreq;
  uint32_t fragsize;
} PulseBuffer;

typedef struct {
  void *library;
  PulseLoop *loop;
  PulseContext *context;
  PulseStream *stream;
  PulseLoop *(*pa_mainloop_new)(void);
  void (*pa_mainloop_free)(PulseLoop *loop);
  PulseApi *(*pa_mainloop_get_api)(PulseLoop *loop);
  int (*pa_mainloop_iterate)(PulseLoop *loop, int block, int *result);
  PulseContext *(*pa_context_new)(PulseApi *api, const char *name);
  int (*pa_context_connect)(PulseContext *context,
                            const char *server,
                            int flags,
                            const PulseSpawn *spawn);
  int (*pa_context_get_state)(const PulseContext *context);
  void (*pa_context_disconnect)(PulseContext *context);
  void (*pa_context_unref)(PulseContext *context);
  PulseStream *(*pa_stream_new)(PulseContext *context,
                                const char *name,
                                const PulseSampleSpec *samples,
                                const PulseChannelMap *channels);
  int (*pa_stream_connect_playback)(PulseStream *stream,
                                    const char *device,
                                    const PulseBuffer *buffer,
                                    int flags,
                                    const PulseVolume *volume,
                                    PulseStream *sync);
  int (*pa_stream_get_state)(const PulseStream *stream);
  const PulseBuffer *(*pa_stream_get_buffer_attr)(PulseStream *stream);
  size_t (*pa_stream_writable_size)(const PulseStream *stream);
  int (*pa_stream_write)(PulseStream *stream,
                         const void *data,
                         size_t bytes,
                         PulseFree release,
                         int64_t offset,
                         int seek);
  PulseOperation *(*pa_stream_cork)(PulseStream *stream,
                                    int cork,
                                    PulseSuccess callback,
                                    void *context);
  PulseOperation *(*pa_stream_flush)(PulseStream *stream,
                                     PulseSuccess callback,
                                     void *context);
  int (*pa_operation_get_state)(const PulseOperation *operation);
  void (*pa_operation_cancel)(PulseOperation *operation);
  void (*pa_operation_unref)(PulseOperation *operation);
  int (*pa_stream_disconnect)(PulseStream *stream);
  void (*pa_stream_unref)(PulseStream *stream);
} Pulse;

enum {
  PULSE_CONTEXT_READY = 4,
  PULSE_STREAM_READY = 2,
  PULSE_OPERATION_RUNNING = 0,
  PULSE_FLOAT32_LE = 5,
  PULSE_FLOAT32_BE = 6,
  PULSE_START_CORKED = 1,
  PULSE_ADJUST_LATENCY = 0x2000,
  PULSE_ITERATE_DELAY_US = 2000,
  PULSE_TIMEOUT_SECONDS = 2
};

static bool pulse_api(Pulse *pulse) {
  void *library = pulse->library;
  return library != NULL && AUDIO_SYMBOL(library, pulse, pa_mainloop_new) &&
         AUDIO_SYMBOL(library, pulse, pa_mainloop_free) &&
         AUDIO_SYMBOL(library, pulse, pa_mainloop_get_api) &&
         AUDIO_SYMBOL(library, pulse, pa_mainloop_iterate) &&
         AUDIO_SYMBOL(library, pulse, pa_context_new) &&
         AUDIO_SYMBOL(library, pulse, pa_context_connect) &&
         AUDIO_SYMBOL(library, pulse, pa_context_get_state) &&
         AUDIO_SYMBOL(library, pulse, pa_context_disconnect) &&
         AUDIO_SYMBOL(library, pulse, pa_context_unref) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_new) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_connect_playback) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_get_state) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_get_buffer_attr) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_writable_size) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_write) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_cork) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_flush) &&
         AUDIO_SYMBOL(library, pulse, pa_operation_get_state) &&
         AUDIO_SYMBOL(library, pulse, pa_operation_cancel) &&
         AUDIO_SYMBOL(library, pulse, pa_operation_unref) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_disconnect) &&
         AUDIO_SYMBOL(library, pulse, pa_stream_unref);
}

static void pulse_close(void *context) {
  Pulse *pulse = context;
  if (pulse->stream != NULL) {
    (void)pulse->pa_stream_disconnect(pulse->stream);
    pulse->pa_stream_unref(pulse->stream);
  }
  if (pulse->context != NULL) {
    pulse->pa_context_disconnect(pulse->context);
    pulse->pa_context_unref(pulse->context);
  }
  if (pulse->loop != NULL) {
    pulse->pa_mainloop_free(pulse->loop);
  }
  if (pulse->library != NULL) {
    (void)dlclose(pulse->library);
  }
  free(pulse);
}

static bool pulse_ready(Pulse *pulse, bool stream) {
  const int ready = stream ? PULSE_STREAM_READY : PULSE_CONTEXT_READY;
  const double deadline = audio_seconds() + (double)PULSE_TIMEOUT_SECONDS;
  while (audio_seconds() < deadline &&
         pulse->pa_mainloop_iterate(pulse->loop, 0, NULL) >= 0) {
    const int state = stream ? pulse->pa_stream_get_state(pulse->stream)
                             : pulse->pa_context_get_state(pulse->context);
    if (state >= ready) {
      return state == ready;
    }
    sleep_us(PULSE_ITERATE_DELAY_US);
  }
  return false;
}

static bool pulse_connect(Pulse *pulse, const AudioOutput *output) {
  pulse->loop = pulse->pa_mainloop_new();
  if (pulse->loop == NULL) {
    return false;
  }
  pulse->context =
      pulse->pa_context_new(pulse->pa_mainloop_get_api(pulse->loop), "vfetch");
  if (pulse->context == NULL ||
      pulse->pa_context_connect(pulse->context, NULL, 0, NULL) < 0 ||
      !pulse_ready(pulse, false)) {
    return false;
  }
  enum { PULSE_BUFFER_BLOCKS = 3 };
  const PulseSampleSpec spec = {
      .format = audio_little_endian() ? PULSE_FLOAT32_LE : PULSE_FLOAT32_BE,
      .rate = output->sample_rate,
      .channels = AUDIO_CHANNELS};
  const PulseBuffer attr = {.maxlength = UINT32_MAX,
                            .tlength = sizeof(float) * AUDIO_CHANNELS *
                                       AUDIO_BLOCK_FRAMES * PULSE_BUFFER_BLOCKS,
                            .prebuf = UINT32_MAX,
                            .minreq = UINT32_MAX,
                            .fragsize = UINT32_MAX};
  pulse->stream = pulse->pa_stream_new(pulse->context, "Playback", &spec, NULL);
  return pulse->stream != NULL &&
         pulse->pa_stream_connect_playback(pulse->stream,
                                           NULL,
                                           &attr,
                                           PULSE_START_CORKED |
                                               PULSE_ADJUST_LATENCY,
                                           NULL,
                                           NULL) == 0 &&
         pulse_ready(pulse, true);
}

static void pulse_success(PulseStream *stream, int success, void *context) {
  (void)stream;
  int *result = context;
  *result = success;
}

static bool
pulse_operation(Pulse *pulse, PulseOperation *operation, const int *success) {
  if (operation == NULL) {
    return false;
  }
  const double deadline = audio_seconds() + (double)PULSE_TIMEOUT_SECONDS;
  while (pulse->pa_operation_get_state(operation) == PULSE_OPERATION_RUNNING &&
         audio_seconds() < deadline &&
         pulse->pa_mainloop_iterate(pulse->loop, 0, NULL) >= 0) {
    sleep_us(PULSE_ITERATE_DELAY_US);
  }
  if (pulse->pa_operation_get_state(operation) == PULSE_OPERATION_RUNNING) {
    pulse->pa_operation_cancel(operation);
  }
  pulse->pa_operation_unref(operation);
  return *success != 0;
}

static bool pulse_start(void *context) {
  Pulse *pulse = context;
  int success = 0;
  return pulse_operation(
      pulse,
      pulse->pa_stream_cork(pulse->stream, 0, pulse_success, &success),
      &success);
}

static bool pulse_stop(void *context) {
  Pulse *pulse = context;
  int success = 0;
  if (!pulse_operation(
          pulse,
          pulse->pa_stream_cork(pulse->stream, 1, pulse_success, &success),
          &success)) {
    return false;
  }
  success = 0;
  return pulse_operation(
      pulse,
      pulse->pa_stream_flush(pulse->stream, pulse_success, &success),
      &success);
}

static ssize_t pulse_available(void *context) {
  Pulse *pulse = context;
  if (pulse->pa_mainloop_iterate(pulse->loop, 0, NULL) < 0 ||
      pulse->pa_stream_get_state(pulse->stream) != PULSE_STREAM_READY) {
    return -1;
  }
  const size_t bytes = pulse->pa_stream_writable_size(pulse->stream);
  return bytes == SIZE_MAX
             ? -1
             : (ssize_t)(bytes / (AUDIO_CHANNELS * sizeof(float)));
}

static ssize_t pulse_write(void *context, const float *samples, size_t frames) {
  Pulse *pulse = context;
  const size_t bytes = frames * AUDIO_CHANNELS * sizeof(*samples);
  return pulse->pa_stream_write(pulse->stream, samples, bytes, NULL, 0, 0) == 0
             ? (ssize_t)frames
             : -1;
}

bool open_pulse(AudioDriver *driver, const AudioOutput *output) {
  Pulse *pulse = calloc(1U, sizeof(*pulse));
  if (pulse == NULL) {
    return false;
  }
  pulse->library = dlopen("libpulse.so.0", RTLD_NOW | RTLD_LOCAL);
  if (!pulse_api(pulse) || !pulse_connect(pulse, output)) {
    pulse_close(pulse);
    return false;
  }
  const PulseBuffer *attr = pulse->pa_stream_get_buffer_attr(pulse->stream);
  *driver = (AudioDriver){
      .name = "PulseAudio",
      .context = pulse,
      .sample_rate = output->sample_rate,
      .buffer_frames = attr == NULL
                           ? AUDIO_BLOCK_FRAMES
                           : attr->tlength / (AUDIO_CHANNELS * sizeof(float)),
      .start = pulse_start,
      .stop = pulse_stop,
      .available = pulse_available,
      .write = pulse_write,
      .close = pulse_close};
  return true;
}
