/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__RENDER_OPTIONS_H
#define SRC__RENDER_OPTIONS_H

#include "canvas-config.h"
#include "config.h"

const char *render_option_error(const char *key, const char *value);
void apply_render_options(CanvasConfig *config, const ProgramOptions *args);

#endif /* SRC__RENDER_OPTIONS_H */
