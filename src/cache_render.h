/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__CACHE_RENDER_H
#define SRC__CACHE_RENDER_H

#include "error.h"
#include "state.h"
#include "video_defs.h"

AppResult render_frame_cache(AppState *state, CacheFiles *files);

#endif /* SRC__CACHE_RENDER_H */
