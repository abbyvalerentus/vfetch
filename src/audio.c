/* SPDX-License-Identifier: Unlicense */

#include "audio.h"
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "audio_defs.h"
#include "audio_device.h"
#include "config.h"
#include "media.h"
#include "platform.h"
#include "support.h"
#include "utils.h"

static void copy_cached_audio(void *context, float *out, size_t frame_count) {
  AppState *state = context;
  AudioState *audio = &state->audio_state;
  const void *mapping = audio->pcm_cache ? audio->pcm_cache->bytes : NULL;
  const float *samples = mapping;
  const size_t channels = AUDIO_CHANNELS;
  const double rate_scale = (double)PCM_SAMPLE_RATE / audio->device_sample_rate;
  const double step =
      (audio->reverse ? -audio->playback_speed : audio->playback_speed) *
      rate_scale;
  for (size_t frame = 0; frame < frame_count; frame++) {
    size_t output = frame * channels;
    if (samples && audio->pcm_position >= 0.0 &&
        audio->pcm_position < (double)audio->pcm_sample_frames) {
      size_t first = (size_t)audio->pcm_position;
      size_t second = MIN_VALUE(first + 1, audio->pcm_sample_frames - 1);
      float blend = (float)(audio->pcm_position - (double)first);
      for (size_t channel = 0; channel < channels; channel++) {
        float current = samples[(first * channels) + channel];
        float next = samples[(second * channels) + channel];
        out[output + channel] = current + ((next - current) * blend);
      }
    } else {
      out[output] = 0.0F;
      out[output + 1] = 0.0F;
    }
    audio->pcm_position += step;
  }
  (void)pthread_mutex_lock(&state->status_mutex);
  audio->frames_consumed += frame_count;
  (void)pthread_mutex_unlock(&state->status_mutex);
}

static bool stop_audio_cache(void *context) {
  return app_exit_requested(context);
}

static AppResult
cache_audio(AppState *state, const char *filename, double video_duration) {
  AudioState *audio = &state->audio_state;
  char *location = path_join((PathParts){
      .base = state->video_specific_cache_root, .component = ".audio.XXXXXX"});
  int descriptor = temporary_file(location);
  if (descriptor < 0) {
    AppResult err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not create temporary PCM cache '%s' for '%s'",
                 errno,
                 location,
                 filename);
    free(location);
    return err;
  }
  if (unlink(location) != 0) {
    AppResult err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not unlink temporary PCM cache '%s' for '%s'",
                 errno,
                 location,
                 filename);
    (void)close(descriptor);
    free(location);
    return err;
  }
  free(location);
  FILE *stream = fdopen(descriptor, "wb+");
  if (!stream) {
    AppResult err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not open the PCM cache stream for '%s'",
                 errno,
                 filename);
    (void)close(descriptor);
    return err;
  }

  AudioRange range = {.start = state->args->clip_start,
                      .duration = video_duration,
                      .align_to_video = state->args->audio_filename == NULL};
  const MediaCancellation stop = {.requested = stop_audio_cache,
                                  .context = state};
  double track_offset = 0.0;
  AppResult err = write_media_audio(filename,
                                    &range,
                                    stream,
                                    &audio->pcm_sample_frames,
                                    &stop,
                                    &track_offset);
  if (!err && fflush(stream) != 0) {
    err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not flush %zu cached audio sample frames from '%s'",
                 errno,
                 audio->pcm_sample_frames,
                 filename);
  }
  if (!err && audio->pcm_sample_frames) {
    audio->pcm_cache = map_descriptor(descriptor);
    if (!audio->pcm_cache) {
      err = APP_ERROR_MMAP_FAILED;
      report_error(APP_ERROR_MMAP_FAILED,
                   "Could not map the PCM cache for '%s'",
                   errno,
                   filename);
    }
  }
  if (fclose(stream) != 0 && !err) {
    err = APP_ERROR_FILE_IO;
    report_error(APP_ERROR_FILE_IO,
                 "Could not close the PCM cache stream for '%s'",
                 errno,
                 filename);
  }
  audio->pcm_offset_seconds = track_offset - state->args->clip_start;
  return err;
}

AppResult initialize_audio(AppState *state,
                           const char *audio_source_file,
                           double video_duration) {
  AudioState *audio = &state->audio_state;
  const ProgramOptions *args = state->args;
  audio->playback_speed = (double)args->playback_speed;
  AppResult err = cache_audio(state, audio_source_file, video_duration);
  if (err) {
    shutdown_audio(state);
    return err;
  }

  audio->device =
      audio_device_open((AudioOutput){.fill = copy_cached_audio,
                                      .context = state,
                                      .sample_rate = PCM_SAMPLE_RATE});
  if (audio->device == NULL) {
    const int error = errno;
    shutdown_audio(state);
    report_error(
        APP_ERROR_AUDIO_DEVICE,
        "Could not initialize the default stereo audio "
        "output for '%s' at %u Hz. Check your audio session or omit --audio",
        error,
        audio_source_file,
        (unsigned int)PCM_SAMPLE_RATE);
    return APP_ERROR_AUDIO_DEVICE;
  }

  log_debug(state->args->debug,
            "Audio backend: %s",
            audio_device_name(audio->device));
  audio->device_sample_rate = audio_device_rate(audio->device);
  audio->output_latency_seconds = audio_device_latency(audio->device);

  return APP_SUCCESS;
}

AppResult position_audio(AppState *state, const PlaybackPosition *position) {
  AudioState *audio = &state->audio_state;
  const char *backend = audio_device_name(audio->device);
  if (!audio_device_stop(audio->device)) {
    report_error(APP_ERROR_AUDIO_DEVICE,
                 "Could not stop %s audio output before moving to %.3f s",
                 errno,
                 backend,
                 position->seconds);
    return APP_ERROR_AUDIO_DEVICE;
  }

  audio->reverse = position->reverse;
  audio->pcm_position =
      (position->seconds - audio->pcm_offset_seconds) * (double)PCM_SAMPLE_RATE;
  if (position->reverse && audio->pcm_position > 0.0) {
    audio->pcm_position -= 1.0;
  }
  (void)pthread_mutex_lock(&state->status_mutex);
  audio->frames_consumed = 0;
  (void)pthread_mutex_unlock(&state->status_mutex);
  state->media_sync_start_time = 0;

  if (position->playing && !audio_device_start(audio->device)) {
    report_error(APP_ERROR_AUDIO_DEVICE,
                 "Could not start %s audio output at %.3f s",
                 errno,
                 backend,
                 position->seconds);
    return APP_ERROR_AUDIO_DEVICE;
  }
  return APP_SUCCESS;
}

void shutdown_audio(AppState *state) {
  AudioState *audio = &state->audio_state;
  audio_device_close(audio->device);
  audio->device = NULL;
  unmap_file(audio->pcm_cache);
  audio->pcm_cache = NULL;
}
