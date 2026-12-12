/* SPDX-License-Identifier: Unlicense AND MIT */

#include "system_report.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "error.h"
#include "settings.h"
#include "support.h"
#include "system_devices.h"
#include "system_logo.h"
#include "system_probe.h"
#include "utils.h"

typedef struct {
  const char *name;
  const char *label;
  SystemField field;
} Module;

static const Module MODULES[] = {
    {"title", "", SYSTEM_TITLE},
    {"os", "OS", SYSTEM_OS},
    {"host", "Host", SYSTEM_HOST},
    {"kernel", "Kernel", SYSTEM_KERNEL},
    {"uptime", "Uptime", SYSTEM_UPTIME},
    {"cpu", "CPU", SYSTEM_CPU},
    {"cpuusage", "CPU Usage", SYSTEM_CPU_USAGE},
    {"gpu", "GPU", SYSTEM_GPU},
    {"memory", "Memory", SYSTEM_MEMORY},
    {"swap", "Swap", SYSTEM_SWAP},
    {"disk", "Disk", SYSTEM_DISK},
    {"packages", "Packages", SYSTEM_PACKAGES},
    {"shell", "Shell", SYSTEM_SHELL},
    {"terminal", "Terminal", SYSTEM_TERMINAL},
    {"terminalfont", "Terminal Font", SYSTEM_TERMINAL_FONT},
    {"locale", "Locale", SYSTEM_LOCALE},
    {"display", "Display", SYSTEM_DISPLAY},
    {"de", "DE", SYSTEM_DE},
    {"wm", "WM", SYSTEM_WM},
    {"wmtheme", "WM Theme", SYSTEM_WM_THEME},
    {"theme", "Theme", SYSTEM_THEME},
    {"icons", "Icons", SYSTEM_ICONS},
    {"font", "Font", SYSTEM_FONT},
    {"cursor", "Cursor", SYSTEM_CURSOR},
    {"localip", "Local IP", SYSTEM_LOCAL_IP},
    {"battery", "Battery", SYSTEM_BATTERY},
    {"poweradapter", "Power Adapter", SYSTEM_POWER_ADAPTER},
    {"brightness", "Brightness", SYSTEM_BRIGHTNESS},
    {"bios", "Bios", SYSTEM_BIOS},
    {"board", "Board", SYSTEM_BOARD},
    {"chassis", "Chassis", SYSTEM_CHASSIS},
    {"tpm", "TPM", SYSTEM_TPM},
    {"initsystem", "Init System", SYSTEM_INITSYSTEM},
    {"loadavg", "Loadavg", SYSTEM_LOADAVG},
    {"processes", "Processes", SYSTEM_PROCESSES},
    {"datetime", "Date & Time", SYSTEM_DATETIME},
    {"terminalsize", "Terminal Size", SYSTEM_TERMINALSIZE},
    {"editor", "Editor", SYSTEM_EDITOR},
    {"dns", "DNS", SYSTEM_DNS},
    {"custom", "", SYSTEM_CUSTOM},
};

static const Module *find_module(const char *name) {
  for (size_t index = 0; index < sizeof(MODULES) / sizeof(MODULES[0]);
       ++index) {
    if (strcmp(MODULES[index].name, name) == 0) {
      return &MODULES[index];
    }
  }
  return NULL;
}

static const char *lookup_module_setting(const ProgramOptions *args,
                                         const char *name,
                                         const char *field) {
  char *key = format_text("%s.%s", name, field);
  const char *value = map_lookup(args->module_settings, key);
  free(key);
  return value;
}

static void append_printable(StringBuffer *report, const char *text) {
  while (*text) {
    const uint32_t codepoint = utf8_read(text, -1);
    if (codepoint == (uint32_t)-1 || codepoint == (uint32_t)-2) {
      ++text;
    } else {
      const char *next = utf8_next(text);
      if (!(unicode_character_flags(codepoint) & UNICODE_CONTROL)) {
        string_append_len(report, text, (size_t)(next - text));
      }
      text = next;
    }
  }
}

typedef struct {
  StringBuffer *text;
  const SystemLogo *logo;
  bool color;
  bool defaults;
} SystemReport;

static void append_color(StringBuffer *text, const char *color) {
  string_append_format(text, "\033[1;%sm", color);
}

static void append_title(SystemReport *report, const char *title) {
  StringBuffer *clean = string_new("");
  append_printable(clean, title);
  const char *separator = strchr(clean->str, '@');
  append_color(report->text, report->logo->title_color);
  if (separator) {
    string_append_len(
        report->text, clean->str, (size_t)(separator - clean->str));
    string_append(report->text, "\033[m@");
    append_color(report->text, report->logo->title_color);
    string_append(report->text, separator + 1);
  } else {
    string_append(report->text, clean->str);
  }
  string_append(report->text, "\033[m");
  (void)string_release(clean, true);
}

static void append_percent_value(SystemReport *report, const char *value) {
  const char *end = strchr(value, '%');
  if (end) {
    const char *begin = end;
    while (begin > value && begin[-1] >= '0' && begin[-1] <= '9') {
      --begin;
    }
    if (begin < end) {
      enum { LOW_PERCENT = 50, HIGH_PERCENT = 80, DECIMAL_BASE = 10 };
      const unsigned long percent = strtoul(begin, NULL, DECIMAL_BASE);
      const char *color = "\033[32m";
      if (percent >= HIGH_PERCENT) {
        color = "\033[31m";
      } else if (percent >= LOW_PERCENT) {
        color = "\033[33m";
      }
      StringBuffer *prefix = string_new("");
      string_append_len(prefix, value, (size_t)(begin - value));
      append_printable(report->text, prefix->str);
      (void)string_release(prefix, true);
      string_append(report->text, color);
      string_append_len(report->text, begin, (size_t)(end - begin) + 1U);
      string_append(report->text, "\033[m");
      value = end + 1;
    }
  }
  append_printable(report->text, value);
}

static void append_default_row(SystemReport *report,
                               const TextRow *row,
                               SystemField field) {
  if (report->color && field == SYSTEM_TITLE) {
    append_title(report, row->value);
    return;
  }
  if (*row->label) {
    if (report->color) {
      append_color(report->text, report->logo->key_color);
    }
    append_printable(report->text, row->label);
    if (report->color) {
      string_append(report->text, "\033[m");
    }
    string_append(report->text, ": ");
  }
  if (report->color &&
      (field == SYSTEM_MEMORY || field == SYSTEM_SWAP || field == SYSTEM_DISK ||
       field == SYSTEM_BATTERY || field == SYSTEM_CPU_USAGE)) {
    append_percent_value(report, row->value);
  } else {
    append_printable(report->text, row->value);
  }
}

static bool append_layout_module(SystemReport *report, const char *name) {
  if (strcmp(name, "separator") == 0) {
    StringBuffer *title = string_new("");
    append_system_title(title);
    size_t width = report_text_width(title->str);
    (void)string_release(title, true);
    for (size_t index = 0; index < width; ++index) {
      string_append_char(report->text, '-');
    }
    string_append_char(report->text, '\n');
  } else if (strcmp(name, "break") == 0) {
    string_append_char(report->text, '\n');
  } else if (strcmp(name, "colors") == 0) {
    if (report->color) {
      enum {
        COLOR_COLUMNS = 8,
        NORMAL_BACKGROUND = 40,
        BRIGHT_BACKGROUND = 100
      };
      for (size_t index = 0; index < 2U; ++index) {
        int base = index == 0U ? NORMAL_BACKGROUND : BRIGHT_BACKGROUND;
        for (int color = 0; color < COLOR_COLUMNS; ++color) {
          string_append_format(report->text, "\033[%dm   ", base + color);
        }
        string_append(report->text, "\033[m\n");
      }
    }
  } else {
    return false;
  }
  return true;
}

typedef struct {
  const char *instance;
  const char *lua;
  SystemField field;
} ModuleFormat;

static AppResult append_module_row(SystemReport *report,
                                   const ProgramOptions *args,
                                   const TextRow *row,
                                   ModuleFormat format) {
  AppResult err = APP_SUCCESS;
  const size_t before = report->text->len;
  if (format.lua) {
    StringBuffer *formatted = string_new("");
    err = apply_lua_format(format.lua, row, formatted);
    if (err) {
      StringBuffer *message = string_new("");
      append_printable(message, formatted->str);
      (void)fprintf(args->diagnostics,
                    "\nERROR: Lua format for text module '%s': %s\n",
                    format.instance,
                    message->str);
      (void)string_release(message, true);
    } else {
      append_printable(report->text, formatted->str);
    }
    (void)string_release(formatted, true);
  } else {
    append_default_row(report, row, format.field);
  }
  if (report->text->len > before) {
    string_append_char(report->text, '\n');
  }
  return err;
}

typedef struct {
  const char *label;
  const Module *module;
} RowLabel;

static char *qualified_label(RowLabel row,
                             const DeviceReading *reading,
                             unsigned int index,
                             unsigned int count) {
  if (row.label) {
    return NULL;
  }
  if (row.module->field == SYSTEM_GPU) {
    return count > 1 ? format_text("%s %u", row.module->label, index + 1U)
                     : NULL;
  }
  return reading->name->len
             ? format_text("%s (%s)", row.module->label, reading->name->str)
             : NULL;
}

static AppResult append_module(SystemReport *report,
                               const ProgramOptions *args,
                               const char *name) {
  if (append_layout_module(report, name)) {
    return APP_SUCCESS;
  }
  const char *type = lookup_module_setting(args, name, "type");
  const Module *module = find_module(type ? type : name);
  if (!module) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Unknown text module '%s'.\n", name);
    return APP_ERROR_INVALID_ARGUMENT;
  }

  const char *setting = lookup_module_setting(
      args, name, module->field == SYSTEM_CUSTOM ? "value" : "path");
  const char *label = lookup_module_setting(args, name, "label");
  const ModuleFormat format = {.instance = name,
                               .lua = lookup_module_setting(args, name, "lua"),
                               .field = module->field};
  DynamicArray *values = read_system_values(module->field, setting);
  DeviceReading *readings = values->data;
  AppResult err = APP_SUCCESS;
  for (unsigned int index = 0; index < values->len; ++index) {
    const DeviceReading *reading = &readings[index];
    if (!err && (!report->defaults || reading->value->len)) {
      char *qualified =
          qualified_label((RowLabel){.label = label, .module = module},
                          reading,
                          index,
                          values->len);
      const char *default_label = qualified ? qualified : module->label;
      const TextRow row = {.module = module->name,
                           .label = label ? label : default_label,
                           .value = reading->value->len ? reading->value->str
                                                        : "Unavailable"};
      err = append_module_row(report, args, &row, format);
      free(qualified);
    }
    (void)string_release(reading->value, true);
    (void)string_release(reading->name, true);
  }
  if (!values->len && !report->defaults) {
    const TextRow row = {.module = module->name,
                         .label = label ? label : module->label,
                         .value = "Unavailable"};
    err = append_module_row(report, args, &row, format);
  }
  array_free(values);
  return err;
}

static AppResult format_report(const ProgramOptions *args,
                               const SystemLogo *logo,
                               bool color,
                               char **output) {
  const char *defaults = "title,separator,os,host,kernel,uptime,packages,shell,"
                         "display,de,wm,wmtheme,theme,icons,font,cursor,"
                         "terminal,terminalfont,cpu,gpu,memory,swap,disk,"
                         "localip,battery,poweradapter,locale,"
                         "break,colors";
  const char *panel_defaults =
      "title,os,host,kernel,uptime,shell,display,de,wm,wmtheme,theme,icons,"
      "font,cursor,"
      "terminal,terminalfont,cpu,gpu,memory,swap,disk,localip,battery,"
      "poweradapter,locale";
  const char *default_list = args->text_only ? defaults : panel_defaults;
  const char *selection = args->module_list ? args->module_list : default_list;
  char **names = string_split(selection, ",", -1);
  SystemReport report = {.text = string_new(""),
                         .logo = logo,
                         .color = color,
                         .defaults = !args->module_list};
  AppResult err = APP_SUCCESS;
  for (size_t index = 0; names[index] && !err; ++index) {
    const char *name = trim_setting(names[index]);
    if (!*name) {
      (void)fputs("\nERROR: Expected a name in the text module list.\n",
                  args->diagnostics);
      err = APP_ERROR_INVALID_ARGUMENT;
    } else {
      err = append_module(&report, args, name);
    }
  }
  strings_free(names);
  *output = string_release(report.text, err != APP_SUCCESS);
  return err;
}

AppResult format_system_report(const ProgramOptions *args, char **output) {
  return format_report(args, NULL, false, output);
}

static size_t logo_width(const SystemLogo *logo) {
  size_t width = 0;
  for (size_t index = 0; index < logo->row_count; ++index) {
    StringBuffer *line = string_new("");
    append_logo_row(line, logo, index, NULL);
    size_t columns = report_text_width(line->str);
    width = columns > width ? columns : width;
    (void)string_release(line, true);
  }
  return width;
}

static bool print_rows(const char *report, const SystemLogo *logo, bool color) {
  enum { REPORT_GAP = 4 };
  const size_t width = logo_width(logo);
  const char *current = logo->palette[0];
  for (size_t row = 0; *report || row < logo->row_count; ++row) {
    const char *end = strchr(report, '\n');
    const size_t length = end ? (size_t)(end - report) : strlen(report);
    StringBuffer *line = string_new("");
    size_t visible_columns = 0;
    if (row < logo->row_count) {
      append_logo_row(line, logo, row, NULL);
      visible_columns = report_text_width(line->str);
      if (color) {
        (void)string_resize(line, 0);
        append_logo_row(line, logo, row, &current);
      }
    }
    const bool written = fputs(line->str, stdout) >= 0;
    (void)string_release(line, true);
    if (!written) {
      return false;
    }
    if (length || end) {
      const int padding = (int)((width - visible_columns) + REPORT_GAP);
      if (fprintf(stdout, "%*s", padding, "") < 0 ||
          fwrite(report, 1U, length, stdout) != length) {
        return false;
      }
    }
    if (fputc('\n', stdout) == EOF) {
      return false;
    }
    report = end ? end + 1 : report + length;
  }
  return true;
}

static AppResult print_selection(const ProgramOptions *args) {
  StringBuffer *names = string_new("");
  if (args->list_modules) {
    for (size_t index = 0; index < sizeof(MODULES) / sizeof(MODULES[0]);
         ++index) {
      string_append_format(names, "%s\n", MODULES[index].name);
    }
    string_append(names, "separator\nbreak\ncolors\n");
  }
  if (args->list_logos) {
    append_logo_names(names);
  }
  const bool written = fputs(names->str, stdout) >= 0 && fflush(stdout) == 0;
  (void)string_release(names, true);
  return written ? APP_SUCCESS : APP_ERROR_FILE_IO;
}

AppResult print_system_report(const ProgramOptions *args) {
  if (args->list_logos || args->list_modules) {
    return print_selection(args);
  }
  char *report = NULL;
  const SystemLogo *logo = args->logo_name ? find_system_logo(args->logo_name)
                                           : detect_system_logo();
  if (!logo) {
    (void)fprintf(
        args->diagnostics, "\nERROR: Unknown logo '%s'.\n", args->logo_name);
    return APP_ERROR_INVALID_ARGUMENT;
  }
  const bool color = use_report_color();
  AppResult err = format_report(args, logo, color, &report);
  if (!err) {
    const bool written = args->no_logo ? fputs(report, stdout) >= 0
                                       : print_rows(report, logo, color);
    if (!written || fflush(stdout) != 0) {
      report_error(APP_ERROR_FILE_IO, "Could not write the system report", 0);
      err = APP_ERROR_FILE_IO;
    }
  }
  free(report);
  return err;
}
