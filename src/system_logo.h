/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_SYSTEM_LOGO_H
#define SRC_SYSTEM_LOGO_H

#include <stdbool.h>
#include <stddef.h>
#include "support.h"

enum { LOGO_COLOR_COUNT = 9 };

typedef struct {
  size_t first_row;
  size_t row_count;
  const char *palette[LOGO_COLOR_COUNT];
  const char *key_color;
  const char *title_color;
} SystemLogo;

void append_logo_names(StringBuffer *output);
const SystemLogo *find_system_logo(const char *name);
const SystemLogo *detect_system_logo(void);
bool use_report_color(void);
size_t report_text_width(const char *text);
void append_logo_row(StringBuffer *line,
                     const SystemLogo *logo,
                     size_t row,
                     const char **color);

#endif /* SRC_SYSTEM_LOGO_H */
