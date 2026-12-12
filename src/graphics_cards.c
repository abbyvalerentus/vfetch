/* SPDX-License-Identifier: Unlicense AND MIT */

#include "support.h"
#include "system_devices.h"

#ifdef __linux__
#  include <dirent.h>
#  include <errno.h>
#  include <stdbool.h>
#  include <stdio.h>
#  include <stdlib.h>
#  include <string.h>
#  include <unistd.h>

enum {
  PCI_CLASS_MASK = 0xff0000,
  PCI_DISPLAY_CLASS = 0x030000,
  PCI_AUXILIARY_DISPLAY = 0x038000,
  PCI_VENDOR_AMD = 0x1002,
  PCI_VENDOR_INTEL = 0x8086,
  PCI_VENDOR_NVIDIA = 0x10de,
  PCI_HEX_BASE = 16
};

static const char PCI_DIRECTORY[] = "/sys/bus/pci/devices";

typedef struct {
  unsigned long vendor;
  unsigned long device;
} PciId;

/* Detection order and the AMD APU sensor follow upstream 2.72.0. */
static unsigned long read_pci_number(const char *slot, const char *property) {
  char *path = format_text("%s/%s/%s", PCI_DIRECTORY, slot, property);
  StringBuffer *line = string_new("");
  unsigned long number = 0;
  if (append_system_file_line(line, path)) {
    char *end = NULL;
    errno = 0;
    number = strtoul(line->str, &end, PCI_HEX_BASE);
    if (errno || *end) {
      number = 0;
    }
  }
  (void)string_release(line, true);
  free(path);
  return number;
}

static bool has_apu_sensor(const char *slot) {
  char *root = format_text("%s/%s/hwmon", PCI_DIRECTORY, slot);
  DIR *directory = opendir(root);
  if (!directory) {
    free(root);
    return false;
  }
  bool found = false;
  const struct dirent *entry = NULL;
  while (!found && (entry = readdir(directory))) {
    if (entry->d_name[0] != '.') {
      char *path = format_text("%s/%s/in1_input", root, entry->d_name);
      found = access(path, F_OK) == 0;
      free(path);
    }
  }
  (void)closedir(directory);
  free(root);
  return found;
}

static FILE *open_pci_database(void) {
  const char *const paths[] = {"/usr/share/hwdata/pci.ids",
                               "/usr/share/misc/pci.ids",
                               "/usr/local/share/hwdata/pci.ids",
                               "/run/current-system/sw/share/hwdata/pci.ids"};
  for (size_t index = 0; index < sizeof(paths) / sizeof(paths[0]); ++index) {
    FILE *stream = fopen(paths[index], "r");
    if (stream) {
      return stream;
    }
  }
  return NULL;
}

static void append_pci_device_name(StringBuffer *name, PciId identifier) {
  FILE *stream = open_pci_database();
  if (!stream) {
    return;
  }
  enum { LINE_SIZE = 1024, PCI_ID_DIGITS = 4 };
  bool vendor_found = false;
  char line[LINE_SIZE];
  while (fgets(line, sizeof(line), stream)) {
    if (line[0] == '#' || line[0] == '\n' ||
        (line[0] == '\t' && line[1] == '\t')) {
      continue;
    }
    const bool device_line = line[0] == '\t';
    char *start = line + (device_line ? 1 : 0);
    char *end = NULL;
    const unsigned long number = strtoul(start, &end, PCI_HEX_BASE);
    if (end - start != PCI_ID_DIGITS || *end != ' ') {
      continue;
    }
    if (!device_line) {
      if (vendor_found) {
        break;
      }
      vendor_found = number == identifier.vendor;
    } else if (vendor_found && number == identifier.device) {
      string_append(name, string_strip(end));
      break;
    }
  }
  (void)fclose(stream);
}

static void
append_graphics_model(StringBuffer *name, const char *slot, PciId identifier) {
  if (identifier.vendor == PCI_VENDOR_NVIDIA) {
    char *path = format_text("/proc/driver/nvidia/gpus/%s/information", slot);
    const bool found = append_system_property(
        name, (SystemProperty){.file = path, .key = "Model", .delimiter = ':'});
    free(path);
    if (found) {
      return;
    }
  }
  StringBuffer *raw = string_new("");
  char *path = format_text("/run/udev/data/+pci:%s", slot);
  if (!append_system_property(
          raw,
          (SystemProperty){.file = path,
                           .key = "E:ID_MODEL_FROM_DATABASE",
                           .delimiter = '='})) {
    append_pci_device_name(raw, identifier);
  }
  free(path);
  const char *begin = strchr(raw->str, '[');
  const char *end = begin ? strchr(begin + 1, ']') : NULL;
  if (end && end > begin + 1) {
    string_append_len(name, begin + 1, (size_t)(end - begin - 1));
  } else if (raw->len) {
    string_append(name, raw->str);
  } else {
    string_append_format(
        name, "PCI %04lx:%04lx", identifier.vendor, identifier.device);
  }
  (void)string_release(raw, true);
}

static void append_card(const DeviceReading *reading, const char *slot) {
  const PciId identifier = {.vendor = read_pci_number(slot, "vendor"),
                            .device = read_pci_number(slot, "device")};
  const char *vendor = NULL;
  switch (identifier.vendor) {
    case PCI_VENDOR_AMD:
      vendor = "AMD";
      break;
    case PCI_VENDOR_INTEL:
      vendor = "Intel";
      break;
    case PCI_VENDOR_NVIDIA:
      vendor = "NVIDIA";
      break;
    default:
      break;
  }
  StringBuffer *model = string_new("");
  append_graphics_model(model, slot, identifier);
  if (vendor && !string_has_prefix(model->str, vendor)) {
    string_append_format(reading->value, "%s ", vendor);
  }
  string_append(reading->value, model->str);
  (void)string_release(model, true);
  if (identifier.vendor == PCI_VENDOR_NVIDIA) {
    string_append(reading->value, " [Discrete]");
  } else if (identifier.vendor == PCI_VENDOR_AMD) {
    const char *type = has_apu_sensor(slot) ? "Integrated" : "Discrete";
    string_append_format(reading->value, " [%s]", type);
  }
  string_append(reading->name, slot);
}

static int compare_slots(const void *left, const void *right) {
  return strcmp(((const DeviceReading *)left)->name->str,
                ((const DeviceReading *)right)->name->str);
}
#endif /* __linux__ */

void read_graphics_cards(DynamicArray *readings) {
#ifdef __linux__
  DIR *directory = opendir(PCI_DIRECTORY);
  if (!directory) {
    return;
  }
  const struct dirent *entry = NULL;
  while ((entry = readdir(directory))) {
    const char *slot = entry->d_name;
    if (*slot == '.') {
      continue;
    }
    const unsigned long kind = read_pci_number(slot, "class");
    const char *function = strrchr(slot, '.');
    if ((kind & PCI_CLASS_MASK) != PCI_DISPLAY_CLASS ||
        (kind == PCI_AUXILIARY_DISPLAY && function &&
         strcmp(function + 1, "0") != 0)) {
      continue;
    }
    const DeviceReading reading = {.value = string_new(""),
                                   .name = string_new("")};
    append_card(&reading, slot);
    array_append(readings, &reading, 1);
  }
  (void)closedir(directory);
  if (readings->len > 1) {
    qsort(readings->data, readings->len, readings->stride, compare_slots);
  }
#else
  (void)readings;
#endif /* __linux__ */
}
