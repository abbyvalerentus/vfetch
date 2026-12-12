/* SPDX-License-Identifier: Unlicense */

#include "settings.h"
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "error.h"
#include "platform.h"
#include "support.h"

enum { SETTING_LINE_SIZE = 4096 };

typedef struct {
  char section[SETTING_LINE_SIZE];
  char line[SETTING_LINE_SIZE];
} SettingLine;

static bool setting_space(char byte) {
  return byte == ' ' || (byte >= '\t' && byte <= '\r');
}

char *trim_setting(char *value) {
  while (setting_space(*value)) {
    ++value;
  }
  size_t length = strlen(value);
  while (length && setting_space(value[length - 1U])) {
    value[--length] = '\0';
  }
  return value;
}

static bool unquote_setting(char *value) {
  const char quote = *value;
  if (quote != '"' && quote != '\'') {
    return true;
  }
  const char *read = value + 1;
  while (*read && *read != quote) {
    if (*read == '\\' && (read[1] == quote || read[1] == '\\')) {
      ++read;
    }
    *value++ = *read++;
  }
  *value = '\0';
  return *read == quote && read[1] == '\0';
}

static AppResult replace_setting(char **destination, const char *value) {
  char *copy = duplicate_string(value);
  if (!copy) {
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  free(*destination);
  *destination = copy;
  return APP_SUCCESS;
}

AppResult set_report_logo(ProgramOptions *args, const char *name) {
  args->no_logo = strcmp(name, "none") == 0;
  if (args->no_logo || strcmp(name, "auto") == 0) {
    free(args->logo_name);
    args->logo_name = NULL;
    return APP_SUCCESS;
  }
  return replace_setting(&args->logo_name, name);
}

static AppResult apply_text_setting(const Setting *setting,
                                    ProgramOptions *args) {
  if (strcmp(setting->key, "modules") == 0) {
    return replace_setting(&args->module_list, setting->value);
  }
  if (strcmp(setting->key, "interval") == 0) {
    Setting interval = *setting;
    interval.key = "text-interval";
    return apply_video_setting(&interval, args);
  }
  if (strcmp(setting->key, "logo") == 0) {
    return set_report_logo(args, setting->value);
  }
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult apply_module_setting(const Setting *setting,
                                      ProgramOptions *args) {
  const char *name = setting->section + strlen("module.");
  if (!*name || name[strspn(name,
                            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwx"
                            "yz0123456789_-")]) {
    return APP_ERROR_INVALID_ARGUMENT;
  }
  if (strcmp(setting->key, "type") != 0 && strcmp(setting->key, "path") != 0 &&
      strcmp(setting->key, "label") != 0 && strcmp(setting->key, "lua") != 0 &&
      strcmp(setting->key, "value") != 0) {
    return APP_ERROR_INVALID_ARGUMENT;
  }
  map_insert(args->module_settings,
             format_text("%s.%s", name, setting->key),
             duplicate_string(setting->value));
  return APP_SUCCESS;
}

static AppResult apply_setting(const Setting *setting, ProgramOptions *args) {
  if (strcmp(setting->section, "text") == 0) {
    return apply_text_setting(setting, args);
  }
  if (string_has_prefix(setting->section, "module.")) {
    return apply_module_setting(setting, args);
  }
  if (strcmp(setting->section, "video") == 0) {
    if (strcmp(setting->key, "file") == 0) {
      return replace_setting(&args->configured_filename, setting->value);
    }
    return apply_video_setting(setting, args);
  }
  if (strcmp(setting->section, "layout") == 0 &&
      strcmp(setting->key, "video") == 0) {
    return apply_video_setting(setting, args);
  }
  return APP_ERROR_INVALID_ARGUMENT;
}

static AppResult parse_setting_line(SettingLine *input, ProgramOptions *args) {
  char *value = trim_setting(input->line);
  if (!*value || *value == '#') {
    return APP_SUCCESS;
  }
  if (*value == '[') {
    char *end = strchr(value + 1, ']');
    if (!end || end[1] != '\0') {
      return APP_ERROR_INVALID_ARGUMENT;
    }
    *end = '\0';
    const char *name = trim_setting(value + 1);
    if (strcmp(name, "text") != 0 && strcmp(name, "video") != 0 &&
        strcmp(name, "layout") != 0 && !string_has_prefix(name, "module.")) {
      return APP_ERROR_INVALID_ARGUMENT;
    }
    memcpy(input->section, name, strlen(name) + 1U);
    return APP_SUCCESS;
  }
  char *separator = strchr(value, '=');
  if (!separator) {
    return APP_ERROR_INVALID_ARGUMENT;
  }
  *separator = '\0';
  char *key = trim_setting(value);
  value = trim_setting(separator + 1);
  if (!*key || !unquote_setting(value)) {
    return APP_ERROR_INVALID_ARGUMENT;
  }
  const Setting setting = {
      .section = input->section, .key = key, .value = value};
  return apply_setting(&setting, args);
}

AppResult
read_settings_stream(FILE *stream, const char *path, ProgramOptions *args) {
  SettingLine input = {0};
  size_t line_number = 1;
  size_t length = 0;
  AppResult err = APP_SUCCESS;
  int byte = 0;
  while (!err && (byte = fgetc(stream)) != EOF) {
    if (byte == '\n') {
      input.line[length] = '\0';
      err = parse_setting_line(&input, args);
      if (!err) {
        ++line_number;
        length = 0;
      }
    } else if (byte == '\0' || length >= sizeof(input.line) - 1U) {
      err = APP_ERROR_INVALID_ARGUMENT;
    } else {
      input.line[length++] = (char)byte;
    }
  }
  if (!err && ferror(stream)) {
    err = APP_ERROR_FILE_IO;
  } else if (!err && length) {
    input.line[length] = '\0';
    err = parse_setting_line(&input, args);
  }
  if (err) {
    (void)fprintf(args->diagnostics,
                  "\nERROR: %s:%zu: Could not read setting in [%s].\n",
                  path,
                  line_number,
                  input.section);
  }
  return err;
}

static char *default_settings_path(void) {
  char *root = user_config_root();
  char *path = root ? path_join((PathParts){.base = root,
                                            .component = "vfetch/config.ini"})
                    : NULL;
  free(root);
  return path;
}

AppResult read_settings(const char *path, ProgramOptions *args) {
  char *fallback = path ? NULL : default_settings_path();
  const char *filename = path ? path : fallback;
  AppResult err = APP_SUCCESS;
  if (filename) {
    FILE *stream = fopen(filename, "r");
    if (stream) {
      err = read_settings_stream(stream, filename, args);
      (void)fclose(stream);
    } else if (path || errno != ENOENT) {
      (void)fprintf(args->diagnostics,
                    "\nERROR: Could not open config '%s': %s.\n",
                    filename,
                    strerror(errno));
      err = APP_ERROR_FILE_IO;
    }
  }
  free(fallback);
  return err;
}
