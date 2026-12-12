/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_SYSTEM_DEVICES_H
#define SRC_SYSTEM_DEVICES_H

#include <stdbool.h>
#include "support.h"

typedef struct {
  StringBuffer *value;
  StringBuffer *name;
} DeviceReading;

typedef struct {
  const char *file;
  const char *key;
  int delimiter;
} SystemProperty;

bool append_system_file_line(StringBuffer *value, const char *path);
bool append_system_property(StringBuffer *value, SystemProperty property);
void read_displays(DynamicArray *readings);
void read_batteries(DynamicArray *readings);
void read_power_adapters(DynamicArray *readings);
void read_backlights(DynamicArray *readings);
void read_local_address(const DeviceReading *reading);
void read_graphics_cards(DynamicArray *readings);

#endif /* SRC_SYSTEM_DEVICES_H */
