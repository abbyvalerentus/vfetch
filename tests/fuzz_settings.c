/* SPDX-License-Identifier: Unlicense */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "args.h"
#include "config.h"
#include "error.h"
#include "fuzz.h"
#include "settings.h"
#include "temporary_stream.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  static FILE *diagnostics;
  if (!diagnostics) {
    diagnostics = fopen("/dev/null", "w");
  }
  FILE *stream = temporary_stream();
  if (!stream || !diagnostics) {
    abort();
  }
  if (fwrite(data, 1U, size, stream) != size ||
      fseek(stream, 0L, SEEK_SET) != 0) {
    abort();
  }
  ProgramOptions args = {0};
  if (initialize_arguments(&args, diagnostics) != APP_SUCCESS) {
    abort();
  }
  (void)read_settings_stream(stream, "config.ini", &args);
  cleanup_arguments(&args);
  (void)fclose(stream);
  return 0;
}
