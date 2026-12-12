/* SPDX-License-Identifier: Unlicense AND MIT */

#include "system_devices.h"
#include <sys/socket.h>
#include <arpa/inet.h>
#include <dirent.h>
#include <ifaddrs.h>
#include <inttypes.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "support.h"

#ifdef __linux__
#  include <errno.h>
#  include "display_identification.h"
#endif /* __linux__ */

#if defined(__OpenBSD__) && (defined(__x86_64__) || defined(__i386__))
#  include <sys/ioctl.h>
#  include <fcntl.h>
#  include <machine/apmvar.h>
#  include <unistd.h>
#  include "platform.h"
#endif /* defined(__OpenBSD__) && (defined(__x86_64__) || defined(__i386__))   \
        */

enum { SYSTEM_LINE_SIZE = 4096 };

static bool probe_space(char byte) {
  return byte == ' ' || (byte >= '\t' && byte <= '\r');
}

bool append_system_property(StringBuffer *output, SystemProperty property) {
  FILE *stream = fopen(property.file, "r");
  if (!stream) {
    return false;
  }
  char line[SYSTEM_LINE_SIZE];
  bool found = false;
  while (fgets(line, sizeof(line), stream)) {
    char *key = line;
    while (probe_space(*key)) {
      ++key;
    }
    char *separator = property.delimiter == ' '
                          ? strpbrk(key, " \t")
                          : strchr(key, property.delimiter);
    if (!separator) {
      continue;
    }
    char *value = separator + 1;
    while (separator > key && probe_space(separator[-1])) {
      --separator;
    }
    *separator = '\0';
    if (strcmp(key, property.key) == 0) {
      while (probe_space(*value)) {
        ++value;
      }
      size_t length = strlen(value);
      while (length && probe_space(value[length - 1U])) {
        --length;
      }
      if (length >= 2U && (*value == '"' || *value == '\'') &&
          value[length - 1U] == *value) {
        --length;
        ++value;
        --length;
      }
      string_append_len(output, value, length);
      found = length != 0U;
      break;
    }
  }
  (void)fclose(stream);
  return found;
}

bool append_system_file_line(StringBuffer *value, const char *path) {
  FILE *stream = fopen(path, "r");
  if (!stream) {
    return false;
  }
  char line[SYSTEM_LINE_SIZE];
  const bool read = fgets(line, sizeof(line), stream) != NULL;
  (void)fclose(stream);
  if (read) {
    const char *end = strpbrk(line, "\r\n");
    const size_t length = end ? (size_t)(end - line) : strlen(line);
    string_append_len(value, line, length);
    return length != 0U;
  }
  return false;
}

#ifdef __linux__
typedef struct {
  const char *directory;
  const char *entry;
  const char *property;
} DeviceProperty;

static bool read_device_property(StringBuffer *value, DeviceProperty property) {
  char *path = format_text(
      "%s/%s/%s", property.directory, property.entry, property.property);
  const bool read = append_system_file_line(value, path);
  free(path);
  return read;
}

static bool read_device_number(DeviceProperty property, uintmax_t *value) {
  StringBuffer *field = string_new("");
  bool valid = false;
  if (read_device_property(field, property) && field->str[0] >= '0' &&
      field->str[0] <= '9') {
    enum { DECIMAL_BASE = 10 };
    char *end = NULL;
    errno = 0;
    const uintmax_t number = strtoumax(field->str, &end, DECIMAL_BASE);
    if (!*end && !errno) {
      *value = number;
      valid = true;
    }
  }
  (void)string_release(field, true);
  return valid;
}

static bool has_device_value(DeviceProperty property, const char *value) {
  StringBuffer *status = string_new("");
  const bool connected =
      read_device_property(status, property) && strcmp(status->str, value) == 0;
  (void)string_release(status, true);
  return connected;
}

static unsigned int append_edid_name(StringBuffer *name,
                                     DeviceProperty device) {
  char *path = format_text("%s/%s/edid", device.directory, device.entry);
  FILE *stream = fopen(path, "rb");
  free(path);
  if (!stream) {
    return 0;
  }
  enum { MAX_EDID_SIZE = 32768 };
  uint8_t bytes[MAX_EDID_SIZE];
  const size_t length = fread(bytes, 1, sizeof(bytes), stream);
  const bool complete = !ferror(stream);
  (void)fclose(stream);
  return complete ? read_display_identification(name, bytes, length) : 0;
}

void read_displays(DynamicArray *readings) {
  const char *directory = "/sys/class/drm";
  DIR *stream = opendir(directory);
  if (!stream) {
    return;
  }
  const struct dirent *entry = NULL;
  while ((entry = readdir(stream))) {
    const char *connector = strchr(entry->d_name, '-');
    DeviceProperty device = {
        .directory = directory, .entry = entry->d_name, .property = "status"};
    if (!connector || !has_device_value(device, "connected")) {
      continue;
    }
    const DeviceReading reading = {.value = string_new(""),
                                   .name = string_new("")};
    device.property = "modes";
    if (!read_device_property(reading.value, device)) {
      (void)string_release(reading.value, true);
      (void)string_release(reading.name, true);
      continue;
    }
    ++connector;
    const unsigned int inches = append_edid_name(reading.name, device);
    if (!reading.name->len) {
      string_append(reading.name, connector);
    }
    if (inches > 1U) {
      string_append_format(reading.value, " in %u\"", inches);
    }
    if (string_has_prefix(connector, "eDP-") ||
        string_has_prefix(connector, "LVDS-") ||
        string_has_prefix(connector, "DSI-")) {
      string_append(reading.value, " [Built-in]");
    } else {
      string_append(reading.value, " [External]");
    }
    array_append(readings, &reading, 1);
  }
  (void)closedir(stream);
}

static bool append_battery(const DeviceReading *reading,
                           DeviceProperty device) {
  StringBuffer *field = string_new("");
  device.property = "type";
  const bool is_battery =
      read_device_property(field, device) && strcmp(field->str, "Battery") == 0;
  (void)string_resize(field, 0);
  device.property = "capacity";
  if (!is_battery || !read_device_property(field, device)) {
    (void)string_release(field, true);
    return false;
  }
  string_append_format(reading->value, "%s%%", field->str);
  (void)string_resize(field, 0);
  device.property = "status";
  if (read_device_property(field, device)) {
    const char *status =
        strcmp(field->str, "Full") == 0 ? "AC Connected" : field->str;
    string_append_format(reading->value, " [%s]", status);
  }
  device.property = "model_name";
  if (!read_device_property(reading->name, device)) {
    string_append(reading->name, device.entry);
  }
  (void)string_release(field, true);
  return true;
}

/* Power supply selection follows upstream 2.72.0. */
static bool append_power_adapter(const DeviceReading *reading,
                                 DeviceProperty device) {
  device.property = "type";
  if (!has_device_value(device, "Mains")) {
    return false;
  }
  device.property = "scope";
  if (has_device_value(device, "Device")) {
    return false;
  }
  device.property = "present";
  if (has_device_value(device, "0")) {
    return false;
  }
  device.property = "online";
  if (!has_device_value(device, "1")) {
    return false;
  }
  device.property = "input_power_limit";
  uintmax_t microwatts = 0;
  if (!read_device_number(device, &microwatts) || !microwatts) {
    return false;
  }
  const double microwatts_per_watt = 1000000.0;
  string_append_format(
      reading->value, "%.0fW", (double)microwatts / microwatts_per_watt);
  return true;
}

static bool append_backlight(const DeviceReading *reading,
                             DeviceProperty device) {
  uintmax_t maximum = 0;
  device.property = "max_brightness";
  if (!read_device_number(device, &maximum) || !maximum) {
    return false;
  }
  uintmax_t current = 0;
  device.property = "actual_brightness";
  if (!read_device_number(device, &current)) {
    device.property = "brightness";
    if (!read_device_number(device, &current)) {
      return false;
    }
  }
  if (current > maximum) {
    return false;
  }
  const double percent_scale = 100.0;
  string_append_format(reading->value,
                       "%.0f%%",
                       percent_scale * ((double)current / (double)maximum));
  string_append(reading->name, device.entry);
  return true;
}

static void read_devices(DynamicArray *readings,
                         const char *directory,
                         bool (*append)(const DeviceReading *,
                                        DeviceProperty)) {
  DIR *stream = opendir(directory);
  if (!stream) {
    return;
  }
  const struct dirent *entry = NULL;
  while ((entry = readdir(stream))) {
    if (entry->d_name[0] == '.') {
      continue;
    }
    const DeviceReading reading = {.value = string_new(""),
                                   .name = string_new("")};
    if (append(
            &reading,
            (DeviceProperty){.directory = directory, .entry = entry->d_name})) {
      array_append(readings, &reading, 1);
    } else {
      (void)string_release(reading.value, true);
      (void)string_release(reading.name, true);
    }
  }
  (void)closedir(stream);
}
#else
void read_displays(DynamicArray *readings) {
  (void)readings;
}

#endif /* __linux__ */

void read_batteries(DynamicArray *readings) {
#ifdef __linux__
  read_devices(readings, "/sys/class/power_supply", append_battery);
#elif defined(__OpenBSD__) && (defined(__x86_64__) || defined(__i386__))
  const int descriptor = open_close_on_exec("/dev/apm", O_RDONLY, 0);
  if (descriptor < 0) {
    return;
  }
  struct apm_power_info info = {0};
  const int status = ioctl(descriptor, APM_IOC_GETPOWER, &info);
  (void)close(descriptor);
  enum { MAX_BATTERY_PERCENT = 100 };
  if (status < 0 || info.battery_state == APM_BATTERY_ABSENT ||
      info.battery_life > MAX_BATTERY_PERCENT) {
    return;
  }
  const DeviceReading reading = {.value = string_new(""),
                                 .name = string_new("")};
  string_append_format(reading.value, "%u%%", (unsigned int)info.battery_life);
  if (info.battery_state == APM_BATT_CHARGING) {
    string_append(reading.value, " [Charging]");
  } else if (info.ac_state == APM_AC_ON || info.ac_state == APM_AC_BACKUP) {
    string_append(reading.value, " [AC Connected]");
  } else if (info.ac_state == APM_AC_OFF) {
    string_append(reading.value, " [Discharging]");
  }
  array_append(readings, &reading, 1);
#else
  (void)readings;
#endif /* __linux__ */
}

void read_power_adapters(DynamicArray *readings) {
#ifdef __linux__
  read_devices(readings, "/sys/class/power_supply", append_power_adapter);
#else
  (void)readings;
#endif /* __linux__ */
}

void read_backlights(DynamicArray *readings) {
#ifdef __linux__
  read_devices(readings, "/sys/class/backlight", append_backlight);
#else
  (void)readings;
#endif /* __linux__ */
}

static unsigned int prefix_bits(const struct sockaddr_in *mask) {
  if (!mask) {
    return 0;
  }
  uint32_t bits = ntohl(mask->sin_addr.s_addr);
  unsigned int count = 0;
  while (bits) {
    count += bits & UINT32_C(1);
    bits >>= 1;
  }
  return count;
}

static bool is_local_address(const struct sockaddr_in *address) {
  const uint32_t host = ntohl(address->sin_addr.s_addr);
  enum { NETWORK_OCTET_SHIFT = 24, LOOPBACK_OCTET = 127 };
  return host && (host >> NETWORK_OCTET_SHIFT) != LOOPBACK_OCTET;
}

static void copy_ipv4_address(struct sockaddr_in *destination,
                              const struct sockaddr *source) {
  size_t length = sizeof(*destination);
#if defined(__OpenBSD__) || defined(__FreeBSD__) || defined(__NetBSD__) ||     \
    defined(__DragonFly__)
  if (source->sa_len < length) {
    length = source->sa_len;
  }
#endif /* defined(__OpenBSD__) || defined(__FreeBSD__) || defined(__NetBSD__)  \
          || defined(__DragonFly__) */
  memcpy(destination, source, length);
}

void read_local_address(const DeviceReading *reading) {
  struct ifaddrs *interfaces = NULL;
  if (getifaddrs(&interfaces) != 0) {
    return;
  }
  for (const struct ifaddrs *item = interfaces; item; item = item->ifa_next) {
    if (!item->ifa_addr || item->ifa_addr->sa_family != AF_INET) {
      continue;
    }
    struct sockaddr_in address = {0};
    copy_ipv4_address(&address, item->ifa_addr);
    if (!is_local_address(&address)) {
      continue;
    }
    char ip_text[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &address.sin_addr, ip_text, sizeof(ip_text))) {
      struct sockaddr_in mask = {0};
      if (item->ifa_netmask) {
        copy_ipv4_address(&mask, item->ifa_netmask);
      }
      string_append(reading->name, item->ifa_name);
      string_append_format(
          reading->value, "%s/%u", ip_text, prefix_bits(&mask));
      break;
    }
  }
  freeifaddrs(interfaces);
}
