/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_SYSTEM_INVENTORY_H
#define SRC_SYSTEM_INVENTORY_H

#include "support.h"
#include "system_devices.h"

void append_firmware(const DeviceReading *reading);
void append_baseboard(StringBuffer *value);
void append_init_system(StringBuffer *value);
void append_load_average(StringBuffer *value);
void append_cpu_usage(StringBuffer *value);
void append_chassis(StringBuffer *value);
void append_security_processor(StringBuffer *value);
void append_process_count(StringBuffer *value);
void append_local_datetime(StringBuffer *value);
void append_terminal_size(StringBuffer *value);
void append_editor(StringBuffer *value);
void append_dns_servers(StringBuffer *value, const char *path);

#endif /* SRC_SYSTEM_INVENTORY_H */
