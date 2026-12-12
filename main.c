/* SPDX-License-Identifier: Unlicense */

#include "src/config.h"
#include "src/core.h"
#include "src/error.h"
#include "src/state.h"

int main(int argc, const char *argv[]) {
  AppState state = {.cache_lock_fd = -1};
  ProgramOptions args = {0};

  AppResult err = execute_program(argc, argv, &state, &args);

  int exit_code = result_exit_code(err);

  cleanup_application(&state, &args);
  return exit_code;
}
