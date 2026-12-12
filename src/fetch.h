/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__FETCH_H
#define SRC__FETCH_H

#include <stddef.h>
#include "config.h"
#include "error.h"
#include "state.h"
#include "utils.h"

AppResult start_fetch_thread(AppState *state);
typedef struct FetchPanel {
  char *text;
  Rect area;
  Rect video;
} FetchPanel;

FetchPanel make_fetch_panel(AppState *state, const ProgramOptions *args);
void render_fetch_panel(char *screen_buffer,
                        size_t screen_buffer_size,
                        size_t *current_len,
                        const FetchPanel *panel);

#endif /* SRC__FETCH_H */
