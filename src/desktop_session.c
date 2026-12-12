/* SPDX-License-Identifier: Unlicense AND MIT */

#include "desktop_session.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "platform.h"
#include "support.h"
#include "system_devices.h"

typedef struct {
  const char *key;
  const char *desktop;
  const char *manager;
} DesktopSession;

/* The environment lookup order and desktop names follow upstream 2.72.0. */
static const DesktopSession DESKTOPS[] = {
    {"gnome", "GNOME", "Mutter"},
    {"ubuntu", "GNOME", "Mutter"},
    {"gnome-shell", "GNOME", "Mutter"},
    {"kde", "KDE Plasma", "KWin"},
    {"plasma", "KDE Plasma", "KWin"},
    {"plasmawayland", "KDE Plasma", "KWin"},
    {"plasmashell", "KDE Plasma", "KWin"},
    {"cinnamon", "Cinnamon", "Muffin"},
    {"x-cinnamon", "Cinnamon", "Muffin"},
    {"xfce", "Xfce", "Xfwm4"},
    {"xfce4", "Xfce", "Xfwm4"},
    {"x-xfce", "Xfce", "Xfwm4"},
    {"mate", "MATE", "Marco"},
    {"x-mate", "MATE", "Marco"},
    {"lxqt", "LXQt", NULL},
    {"lxde", "LXDE", "Openbox"},
    {"budgie", "Budgie", NULL},
    {"cosmic", "COSMIC", "cosmic-comp"},
    {"pantheon", "Pantheon", "Gala"},
    {"trinity", "Trinity", "TWin"},
    {"sway", NULL, "Sway"},
    {"hyprland", NULL, "Hyprland"},
    {"niri", NULL, "niri"},
    {"river", NULL, "river"},
    {"labwc", NULL, "labwc"},
    {"weston", NULL, "Weston"},
    {"wayfire", NULL, "Wayfire"},
    {"i3", NULL, "i3"},
    {"dwm", NULL, "dwm"},
    {"openbox", NULL, "Openbox"},
    {"xmonad", NULL, "xmonad"},
    {"bspwm", NULL, "bspwm"},
    {"qtile", NULL, "Qtile"},
    {"fvwm", NULL, "FVWM"},
    {"icewm", NULL, "IceWM"},
    {"ratpoison", NULL, "ratpoison"},
};

static const char *nonempty_environment(const char *name) {
  const char *value = getenv(name);
  return value && *value ? value : NULL;
}

static const char *session_name(void) {
  static const char *const keys[] = {"XDG_CURRENT_DESKTOP",
                                     "XDG_SESSION_DESKTOP",
                                     "CURRENT_DESKTOP",
                                     "SESSION_DESKTOP",
                                     "DESKTOP_SESSION"};
  for (size_t index = 0; index < sizeof(keys) / sizeof(keys[0]); ++index) {
    const char *name = nonempty_environment(keys[index]);
    if (name) {
      return name;
    }
  }
  if (nonempty_environment("SWAYSOCK")) {
    return "sway";
  }
  if (nonempty_environment("HYPRLAND_INSTANCE_SIGNATURE")) {
    return "hyprland";
  }
  if (nonempty_environment("NIRI_SOCKET")) {
    return "niri";
  }
  return "";
}

static const DesktopSession *current_desktop(void) {
  char **names = string_split(session_name(), ":", -1);
  const DesktopSession *desktop = NULL;
  for (size_t name_index = 0; names[name_index] && !desktop; ++name_index) {
    for (size_t index = 0; index < sizeof(DESKTOPS) / sizeof(DESKTOPS[0]);
         ++index) {
      if (ascii_compare(names[name_index], DESKTOPS[index].key) == 0) {
        desktop = &DESKTOPS[index];
        break;
      }
    }
  }
  strings_free(names);
  return desktop;
}

static const char *desktop_protocol(void) {
  const char *session = nonempty_environment("XDG_SESSION_TYPE");
  if (session && ascii_compare(session, "tty") == 0) {
    return NULL;
  }
  if ((session && ascii_compare(session, "wayland") == 0) ||
      nonempty_environment("WAYLAND_DISPLAY")) {
    return "Wayland";
  }
  if ((session && ascii_compare(session, "x11") == 0) ||
      nonempty_environment("DISPLAY")) {
    return "X11";
  }
  return NULL;
}

void append_desktop_environment(StringBuffer *value) {
  const DesktopSession *desktop = current_desktop();
  if (desktop && desktop->desktop) {
    const char *mode = nonempty_environment("GNOME_SHELL_SESSION_MODE");
    const char *display_name = desktop->desktop;
    if (strcmp(display_name, "GNOME") == 0 && mode &&
        ascii_compare(mode, "classic") == 0) {
      display_name = "GNOME Classic";
    }
    string_append(value, display_name);
  }
}

void append_window_manager(StringBuffer *value) {
  const DesktopSession *desktop = current_desktop();
  if (desktop && desktop->manager) {
    const char *protocol = desktop_protocol();
    string_append(value, desktop->manager);
    if (protocol) {
      string_append_format(value, " (%s)", protocol);
    }
  }
}

static bool append_config_property(StringBuffer *value,
                                   SystemProperty property) {
  char *root = user_config_root();
  if (!root) {
    return false;
  }
  char *path = path_join((PathParts){.base = root, .component = property.file});
  property.file = path;
  const bool found = append_system_property(value, property);
  free(path);
  free(root);
  return found;
}

enum { GTK_3 = 3, GTK_4 = 4 };

static bool
append_gtk_setting(StringBuffer *value, const char *key, unsigned int version) {
  const char *file =
      version == GTK_3 ? "gtk-3.0/settings.ini" : "gtk-4.0/settings.ini";
  return append_config_property(
      value, (SystemProperty){.file = file, .key = key, .delimiter = '='});
}

void append_desktop_style(StringBuffer *value, DesktopStyle style) {
  static const char *const keys[] = {[DESKTOP_THEME] = "gtk-theme-name",
                                     [DESKTOP_ICONS] = "gtk-icon-theme-name",
                                     [DESKTOP_FONT] = "gtk-font-name"};
  StringBuffer *gtk3 = string_new("");
  StringBuffer *gtk4 = string_new("");
  (void)append_gtk_setting(gtk3, keys[style], GTK_3);
  (void)append_gtk_setting(gtk4, keys[style], GTK_4);
  if (gtk3->len && strcmp(gtk3->str, gtk4->str) == 0) {
    string_append_format(value, "%s [GTK3/4]", gtk3->str);
  } else {
    if (gtk3->len) {
      string_append_format(value, "%s [GTK3]", gtk3->str);
    }
    if (gtk4->len) {
      string_append_format(
          value, "%s%s [GTK4]", gtk3->len ? ", " : "", gtk4->str);
    }
  }
  (void)string_release(gtk3, true);
  (void)string_release(gtk4, true);
}

void append_desktop_cursor(StringBuffer *value) {
  const char *theme = nonempty_environment("HYPRCURSOR_THEME");
  const char *size = nonempty_environment("HYPRCURSOR_SIZE");
  if (!theme) {
    theme = nonempty_environment("XCURSOR_THEME");
    size = nonempty_environment("XCURSOR_SIZE");
  }
  StringBuffer *configured_theme = string_new("");
  StringBuffer *configured_size = string_new("");
  if (!theme) {
    unsigned int version = GTK_4;
    if (!append_gtk_setting(
            configured_theme, "gtk-cursor-theme-name", version)) {
      version = GTK_3;
      (void)append_gtk_setting(
          configured_theme, "gtk-cursor-theme-name", version);
    }
    (void)append_gtk_setting(configured_size, "gtk-cursor-theme-size", version);
    theme = configured_theme->str;
    size = configured_size->str;
  }
  if (*theme) {
    string_append(value, theme);
    if (size && *size && strcmp(size, "0") != 0) {
      string_append_format(value, " (%spx)", size);
    }
  }
  (void)string_release(configured_theme, true);
  (void)string_release(configured_size, true);
}

void append_window_manager_theme(StringBuffer *value) {
  const DesktopSession *desktop = current_desktop();
  if (!desktop || !desktop->manager) {
    return;
  }
  const char *manager = desktop->manager;
  if (strcmp(manager, "KWin") == 0) {
    const SystemProperty theme = {
        .file = "kwinrc", .key = "theme", .delimiter = '='};
    if (!append_config_property(value, theme)) {
      string_append(value, "Breeze");
    }
  } else if (strcmp(manager, "Mutter") == 0 || strcmp(manager, "Muffin") == 0) {
    if (!append_gtk_setting(value, "gtk-theme-name", GTK_4)) {
      (void)append_gtk_setting(value, "gtk-theme-name", GTK_3);
    }
  }
}

static const char *terminal_name(void) {
  const char *program = nonempty_environment("TERM_PROGRAM");
  if (program) {
    return program;
  }
  const char *terminal = nonempty_environment("TERM");
  if (terminal && strcmp(terminal, "xterm-kitty") == 0) {
    return "kitty";
  }
  if (terminal && strcmp(terminal, "foot-extra") == 0) {
    return "foot";
  }
  return terminal;
}

void append_terminal_name(StringBuffer *value) {
  const char *terminal = terminal_name();
  if (terminal) {
    string_append(value, terminal);
    const char *version = nonempty_environment("TERM_PROGRAM_VERSION");
    if (version) {
      string_append_format(value, " %s", version);
    }
  }
}

static void append_kitty_font(StringBuffer *value) {
  const char *file = "kitty/kitty.conf";
  const SystemProperty family = {
      .file = file, .key = "font_family", .delimiter = ' '};
  const SystemProperty points = {
      .file = file, .key = "font_size", .delimiter = ' '};
  if (!append_config_property(value, family)) {
    string_append(value, "monospace");
  }
  StringBuffer *size = string_new("");
  if (!append_config_property(size, points)) {
    string_append(size, "11");
  }
  string_append_format(value, " (%spt)", size->str);
  (void)string_release(size, true);
}

static void append_foot_font(StringBuffer *value) {
  const SystemProperty setting = {
      .file = "foot/foot.ini", .key = "font", .delimiter = '='};
  StringBuffer *font = string_new("");
  if (append_config_property(font, setting)) {
    char *fallback = strchr(font->str, ',');
    if (fallback) {
      *fallback = '\0';
    }
    const char *size = strstr(font->str, ":size=");
    string_append_len(value, font->str, strcspn(font->str, ":"));
    if (size) {
      const char *points = size + strlen(":size=");
      string_append(value, " (");
      string_append_len(value, points, strcspn(points, ":"));
      string_append(value, "pt)");
    }
  } else {
    string_append(value, "monospace (8pt)");
  }
  (void)string_release(font, true);
}

void append_terminal_font(StringBuffer *value) {
  const char *terminal = terminal_name();
  if (terminal && ascii_compare(terminal, "kitty") == 0) {
    append_kitty_font(value);
  } else if (terminal && ascii_compare(terminal, "foot") == 0) {
    append_foot_font(value);
  }
}
