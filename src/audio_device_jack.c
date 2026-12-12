/* SPDX-License-Identifier: Unlicense AND MIT-0 */

#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "audio_device.h"
#include "audio_device_internal.h"

/* The dynamic library fixes this ABI tag. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
typedef struct _jack_client JackClient;
/* The dynamic library fixes this ABI tag. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp) */
typedef struct _jack_port JackPort;
typedef int (*JackProcess)(uint32_t frames, void *context);

typedef struct {
  void *library;
  JackClient *client;
  JackPort *ports[AUDIO_CHANNELS];
  AudioOutput output;
  JackClient *(*jack_client_open)(const char *name,
                                  unsigned int options,
                                  unsigned int *status,
                                  ...);
  int (*jack_client_close)(JackClient *client);
  int (*jack_activate)(JackClient *client);
  int (*jack_deactivate)(JackClient *client);
  uint32_t (*jack_get_sample_rate)(JackClient *client);
  uint32_t (*jack_get_buffer_size)(JackClient *client);
  int (*jack_set_process_callback)(JackClient *client,
                                   JackProcess process,
                                   void *context);
  JackPort *(*jack_port_register)(JackClient *client,
                                  const char *name,
                                  const char *type,
                                  unsigned long flags,
                                  unsigned long size);
  void *(*jack_port_get_buffer)(JackPort *port, uint32_t frames);
  const char *(*jack_port_name)(const JackPort *port);
  const char **(*jack_get_ports)(JackClient *client,
                                 const char *pattern,
                                 const char *type,
                                 unsigned long flags);
  int (*jack_connect)(JackClient *client,
                      const char *source,
                      const char *destination);
  void (*jack_free)(void *memory);
} Jack;

enum {
  JACK_NO_START_SERVER = 1,
  JACK_PORT_INPUT = 1,
  JACK_PORT_OUTPUT = 2,
  JACK_PORT_PHYSICAL = 4
};

static const char JACK_AUDIO_TYPE[] = "32 bit float mono audio";

static bool jack_api(Jack *jack) {
  void *library = jack->library;
  return library != NULL && AUDIO_SYMBOL(library, jack, jack_client_open) &&
         AUDIO_SYMBOL(library, jack, jack_client_close) &&
         AUDIO_SYMBOL(library, jack, jack_activate) &&
         AUDIO_SYMBOL(library, jack, jack_deactivate) &&
         AUDIO_SYMBOL(library, jack, jack_get_sample_rate) &&
         AUDIO_SYMBOL(library, jack, jack_get_buffer_size) &&
         AUDIO_SYMBOL(library, jack, jack_set_process_callback) &&
         AUDIO_SYMBOL(library, jack, jack_port_register) &&
         AUDIO_SYMBOL(library, jack, jack_port_get_buffer) &&
         AUDIO_SYMBOL(library, jack, jack_port_name) &&
         AUDIO_SYMBOL(library, jack, jack_get_ports) &&
         AUDIO_SYMBOL(library, jack, jack_connect) &&
         AUDIO_SYMBOL(library, jack, jack_free);
}

static int jack_process(uint32_t frames, void *context) {
  Jack *jack = context;
  float *left = jack->jack_port_get_buffer(jack->ports[0], frames);
  float *right = jack->jack_port_get_buffer(jack->ports[1], frames);
  if (left == NULL || right == NULL) {
    return 0;
  }
  float samples[AUDIO_BLOCK_FRAMES * AUDIO_CHANNELS];
  for (size_t offset = 0U; offset < frames;) {
    const size_t remaining = frames - offset;
    const size_t count =
        remaining < AUDIO_BLOCK_FRAMES ? remaining : AUDIO_BLOCK_FRAMES;
    jack->output.fill(jack->output.context, samples, count);
    for (size_t index = 0U; index < count; ++index) {
      left[offset + index] = samples[index * AUDIO_CHANNELS];
      right[offset + index] = samples[(index * AUDIO_CHANNELS) + 1U];
    }
    offset += count;
  }
  return 0;
}

static void jack_close(void *context) {
  Jack *jack = context;
  if (jack->client != NULL) {
    (void)jack->jack_client_close(jack->client);
  }
  if (jack->library != NULL) {
    (void)dlclose(jack->library);
  }
  free(jack);
}

static bool jack_register_ports(Jack *jack, const AudioOutput *output) {
  jack->client = jack->jack_client_open("vfetch", JACK_NO_START_SERVER, NULL);
  if (jack->client == NULL) {
    return false;
  }
  jack->output = *output;
  const char *names[AUDIO_CHANNELS] = {"left", "right"};
  for (size_t index = 0U; index < AUDIO_CHANNELS; ++index) {
    jack->ports[index] = jack->jack_port_register(
        jack->client, names[index], JACK_AUDIO_TYPE, JACK_PORT_OUTPUT, 0UL);
    if (jack->ports[index] == NULL) {
      return false;
    }
  }
  return jack->jack_set_process_callback(jack->client, jack_process, jack) == 0;
}

static bool jack_route(Jack *jack, const char **destinations) {
  for (size_t index = 0U; index < AUDIO_CHANNELS; ++index) {
    if (destinations[index] == NULL) {
      return index > 0U;
    }
    if (jack->jack_connect(jack->client,
                           jack->jack_port_name(jack->ports[index]),
                           destinations[index]) != 0) {
      return false;
    }
  }
  return true;
}

static bool jack_start(void *context) {
  Jack *jack = context;
  if (jack->jack_activate(jack->client) != 0) {
    return false;
  }
  const char **destinations =
      jack->jack_get_ports(jack->client,
                           NULL,
                           JACK_AUDIO_TYPE,
                           JACK_PORT_INPUT | JACK_PORT_PHYSICAL);
  const bool connected = destinations != NULL && jack_route(jack, destinations);
  if (destinations != NULL) {
    jack->jack_free((void *)destinations);
  }
  if (!connected) {
    (void)jack->jack_deactivate(jack->client);
  }
  return connected;
}

static bool jack_stop(void *context) {
  Jack *jack = context;
  return jack->jack_deactivate(jack->client) == 0;
}

bool open_jack(AudioDriver *driver, const AudioOutput *output) {
  Jack *jack = calloc(1U, sizeof(*jack));
  if (jack == NULL) {
    return false;
  }
  jack->library = dlopen("libjack.so.0", RTLD_NOW | RTLD_LOCAL);
  if (!jack_api(jack) || !jack_register_ports(jack, output)) {
    jack_close(jack);
    return false;
  }
  const uint32_t sample_rate = jack->jack_get_sample_rate(jack->client);
  if (sample_rate == 0U) {
    jack_close(jack);
    return false;
  }
  *driver =
      (AudioDriver){.name = "JACK",
                    .context = jack,
                    .sample_rate = sample_rate,
                    .buffer_frames = jack->jack_get_buffer_size(jack->client),
                    .start = jack_start,
                    .stop = jack_stop,
                    .close = jack_close};
  return true;
}
