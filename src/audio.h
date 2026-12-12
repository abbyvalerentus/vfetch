/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__AUDIO_H
#define SRC__AUDIO_H

#include <stdbool.h>
#include "error.h"
#include "state.h"

typedef struct PlaybackPosition {
  double seconds;
  bool reverse;
  bool playing;
} PlaybackPosition;

AppResult initialize_audio(AppState *state,
                           const char *audio_source_file,
                           double video_duration);
AppResult position_audio(AppState *state, const PlaybackPosition *position);
void shutdown_audio(AppState *state);

#endif /* SRC__AUDIO_H */
