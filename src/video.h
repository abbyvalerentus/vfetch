/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__VIDEO_H
#define SRC__VIDEO_H

#include <stddef.h>
#include "canvas.h"
#include "config.h"
#include "error.h"
#include "media.h"
#include "support.h"

AppResult configure_canvas(Canvas **canvas_out, const ProgramOptions *args);
char *video_cache_settings(const ProgramOptions *args);
StringBuffer *render_image(Canvas *canvas,
                           const MediaImage *image,
                           const ProgramOptions *args);
AppResult resolve_geometry(ProgramOptions *args);
AppResult get_video_frame_count(const ProgramOptions *args,
                                size_t *frame_count_out);
AppResult preview_video_frame(const ProgramOptions *args);
double selected_video_duration(const ProgramOptions *args);
#endif /* SRC__VIDEO_H */
