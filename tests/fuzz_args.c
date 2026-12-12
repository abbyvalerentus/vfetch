/* SPDX-License-Identifier: Unlicense */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "error.h"
#include "fuzz.h"
#include "src/args.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  enum { MAX_INPUT_BYTES = 4096, MAX_ARGUMENTS = 65 };
  static FILE *diagnostics;
  if (!diagnostics) {
    diagnostics = fopen("/dev/null", "w");
    if (!diagnostics) {
      abort();
    }
  }
  if (size > MAX_INPUT_BYTES) {
    return 0;
  }
  char input[MAX_INPUT_BYTES + 1];
  memcpy(input, data, size);
  input[size] = '\0';
  const char *argv[MAX_ARGUMENTS] = {"vfetch"};
  int argc = 1;
  for (size_t offset = 0; offset < size && argc < MAX_ARGUMENTS;) {
    const char *token = input + offset;
    if (argc == 1 && strcmp(token, "--config") == 0) {
      return 0;
    }
    argv[argc++] = token;
    offset += strlen(token) + 1;
  }

  ProgramOptions args = {0};
  if (initialize_arguments(&args, diagnostics) != APP_SUCCESS) {
    abort();
  }
  AppResult result = parse_arguments(argc, argv, &args);
  if (result == APP_SUCCESS && ((!args.filename && !args.text_only) ||
                                !args.format_arg || args.width == 0)) {
    abort();
  }
  cleanup_arguments(&args);
  return 0;
}
