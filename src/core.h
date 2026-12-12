/* SPDX-License-Identifier: Unlicense */

#ifndef SRC__CORE_H
#define SRC__CORE_H

#include "config.h"
#include "error.h"
#include "state.h"

AppResult execute_program(int argc,
                          const char *argv[],
                          AppState *state,
                          ProgramOptions *args);
void cleanup_application(AppState *state, ProgramOptions *args);

#endif /* SRC__CORE_H */
