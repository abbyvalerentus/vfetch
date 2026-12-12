/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_DESKTOP_SESSION_H
#define SRC_DESKTOP_SESSION_H

#include "support.h"

typedef enum { DESKTOP_THEME, DESKTOP_ICONS, DESKTOP_FONT } DesktopStyle;

void append_desktop_environment(StringBuffer *value);
void append_window_manager(StringBuffer *value);
void append_desktop_style(StringBuffer *value, DesktopStyle style);
void append_desktop_cursor(StringBuffer *value);
void append_window_manager_theme(StringBuffer *value);
void append_terminal_name(StringBuffer *value);
void append_terminal_font(StringBuffer *value);

#endif /* SRC_DESKTOP_SESSION_H */
