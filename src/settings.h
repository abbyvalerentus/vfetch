/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_SETTINGS_H
#define SRC_SETTINGS_H

#include <stdio.h>
#include "config.h"
#include "error.h"

typedef struct {
  const char *section;
  const char *key;
  const char *value;
} Setting;

AppResult set_report_logo(ProgramOptions *args, const char *name);
char *trim_setting(char *value);
AppResult read_settings(const char *path, ProgramOptions *args);
AppResult
read_settings_stream(FILE *stream, const char *path, ProgramOptions *args);
AppResult apply_video_setting(const Setting *setting, ProgramOptions *args);

#endif /* SRC_SETTINGS_H */
