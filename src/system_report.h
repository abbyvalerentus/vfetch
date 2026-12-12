/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_SYSTEM_REPORT_H
#define SRC_SYSTEM_REPORT_H

#include "config.h"
#include "error.h"
#include "support.h"

typedef struct {
  const char *module;
  const char *label;
  const char *value;
} TextRow;

AppResult apply_lua_format(const char *script,
                           const TextRow *row,
                           StringBuffer *formatted);

AppResult format_system_report(const ProgramOptions *args, char **output);
AppResult print_system_report(const ProgramOptions *args);

#endif /* SRC_SYSTEM_REPORT_H */
