/* SPDX-License-Identifier: Unlicense AND MIT */

#include "system_logo.h"
#include <sys/utsname.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include "support.h"
#include "system_probe.h"

typedef struct {
  const char *name;
  size_t index;
} LogoAlias;

#include "system_logos.inc"

void append_logo_names(StringBuffer *output) {
  for (size_t index = 0; index < sizeof(LOGO_ALIASES) / sizeof(LOGO_ALIASES[0]);
       ++index) {
    string_append_format(output, "%s\n", LOGO_ALIASES[index].name);
  }
}

const SystemLogo *find_system_logo(const char *name) {
  for (size_t index = 0; index < sizeof(LOGO_ALIASES) / sizeof(LOGO_ALIASES[0]);
       ++index) {
    const LogoAlias *alias = &LOGO_ALIASES[index];
    if (strcasecmp(name, alias->name) == 0) {
      return &LOGOS[alias->index];
    }
  }
  return NULL;
}

const SystemLogo *detect_system_logo(void) {
  StringBuffer *system_id = string_new("");
  append_system_id(system_id);
  const SystemLogo *logo = find_system_logo(system_id->str);
  (void)string_release(system_id, true);
  if (!logo) {
    struct utsname identity = {0};
    if (uname(&identity) == 0) {
      logo = find_system_logo(identity.sysname);
    }
  }
  return logo ? logo : find_system_logo("unknown");
}

bool use_report_color(void) {
  const char *term = getenv("TERM");
  const char *no_color = getenv("NO_COLOR");
  return isatty(STDOUT_FILENO) && (!no_color || !*no_color) &&
         (!term || strcmp(term, "dumb") != 0);
}

size_t report_text_width(const char *text) {
  size_t width = 0;
  while (*text) {
    const uint32_t codepoint = utf8_read(text, -1);
    if (codepoint >= (uint32_t)-2) {
      ++text;
      continue;
    }
    const unsigned int flags = unicode_character_flags(codepoint);
    if (!(flags & (UNICODE_ZERO_WIDTH | UNICODE_CONTROL))) {
      width += (flags & UNICODE_WIDE) ? 2U : 1U;
    }
    text = utf8_next(text);
  }
  return width;
}

void append_logo_row(StringBuffer *line,
                     const SystemLogo *logo,
                     size_t row,
                     const char **color) {
  const char *text = LOGO_ROWS[logo->first_row + row];
  if (color) {
    string_append_format(line, "\033[1;%sm", *color);
  }
  while (*text) {
    if (*text == '$' && text[1] == '$') {
      ++text;
    } else if (*text == '$' && text[1] >= '1' && text[1] <= '9') {
      if (color) {
        *color = logo->palette[text[1] - '1'];
        string_append_format(line, "\033[%sm", *color);
      }
      text += 2;
      continue;
    }
    string_append_char(line, *text++);
  }
  if (color) {
    string_append(line, "\033[m");
  }
}
