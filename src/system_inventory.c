/* SPDX-License-Identifier: Unlicense AND MIT */

#include "system_inventory.h"
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include "platform.h"
#include "support.h"
#include "system_devices.h"

#ifdef __linux__
#  include <dirent.h>
#endif /* __linux__ */

static void append_dmi_version(StringBuffer *value, const char *path) {
  StringBuffer *version = string_new("");
  if (append_system_file_line(version, path) &&
      strcmp(version->str, value->str) != 0) {
    string_append_format(value, " (%s)", version->str);
  }
  (void)string_release(version, true);
}

void append_firmware(const DeviceReading *reading) {
#ifdef __linux__
  if (append_system_file_line(reading->value,
                              "/sys/class/dmi/id/bios_version")) {
    append_dmi_version(reading->value, "/sys/class/dmi/id/bios_release");
    string_append(reading->name,
                  access("/sys/firmware/efi", F_OK) == 0 ? "UEFI" : "Legacy");
  }
#else
  (void)reading;
#endif /* __linux__ */
}

void append_baseboard(StringBuffer *value) {
  if (append_system_file_line(value, "/sys/class/dmi/id/board_name")) {
    append_dmi_version(value, "/sys/class/dmi/id/board_version");
  } else {
    (void)append_system_file_line(value, "/sys/firmware/devicetree/base/board");
  }
}

/* Chassis type names come from the SMBIOS mapping in upstream 2.72.0. */
void append_chassis(StringBuffer *value) {
  static const char *const types[] = {
      NULL,
      "Other",
      "Unknown",
      "Desktop",
      "Low Profile Desktop",
      "Pizza Box",
      "Mini Tower",
      "Tower",
      "Portable",
      "Laptop",
      "Notebook",
      "Hand Held",
      "Docking Station",
      "All in One",
      "Sub Notebook",
      "Space-saving",
      "Lunch Box",
      "Main Server Chassis",
      "Expansion Chassis",
      "SubChassis",
      "Bus Expansion Chassis",
      "Peripheral Chassis",
      "RAID Chassis",
      "Rack Mount Chassis",
      "Sealed-case PC",
      "Multi-system chassis",
      "Compact PCI",
      "Advanced TCA",
      "Blade",
      "Blade Enclosure",
      "Tablet",
      "Convertible",
      "Detachable",
      "IoT Gateway",
      "Embedded PC",
      "Mini PC",
      "Stick PC",
  };
  StringBuffer *field = string_new("");
  if (append_system_file_line(field, "/sys/class/dmi/id/chassis_type")) {
    enum { DECIMAL_BASE = 10, TYPE_MASK = 0x7f };
    char *end = NULL;
    errno = 0;
    const unsigned long raw = strtoul(field->str, &end, DECIMAL_BASE);
    const unsigned long index = raw & TYPE_MASK;
    if (!*end && !errno && index < sizeof(types) / sizeof(types[0]) &&
        types[index]) {
      string_append(value, types[index]);
      append_dmi_version(value, "/sys/class/dmi/id/chassis_version");
    }
  } else {
    (void)append_system_file_line(value,
                                  "/sys/firmware/devicetree/base/chassis-type");
  }
  (void)string_release(field, true);
}

void append_security_processor(StringBuffer *value) {
  if (!append_system_file_line(value,
                               "/sys/class/tpm/tpm0/device/description") &&
      append_system_file_line(value, "/sys/class/tpm/tpm0/tpm_version_major") &&
      strcmp(value->str, "2") == 0) {
    string_append(value, ".0");
  }
}

void append_init_system(StringBuffer *value) {
#if defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__) ||     \
    defined(__DragonFly__)
  string_append(value, "init");
#else
  (void)append_system_file_line(value, "/proc/1/comm");
#endif /* defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__)  \
          || defined(__DragonFly__) */
}

void append_load_average(StringBuffer *value) {
  enum { SAMPLE_COUNT = 3 };
  double averages[SAMPLE_COUNT] = {0};
#if defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__) ||     \
    defined(__DragonFly__)
  const int samples = getloadavg(averages, SAMPLE_COUNT);
#else
  StringBuffer *line = string_new("");
  int samples = 0;
  if (append_system_file_line(line, "/proc/loadavg")) {
    const char *cursor = line->str;
    while (samples < SAMPLE_COUNT) {
      char *end = NULL;
      errno = 0;
      const double load = strtod(cursor, &end);
      if (end == cursor || errno || !isfinite(load) || load < 0.0) {
        break;
      }
      averages[samples++] = load;
      cursor = end;
    }
  }
  (void)string_release(line, true);
#endif /* defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__)  \
          || defined(__DragonFly__) */
  if (samples == SAMPLE_COUNT) {
    string_append_format(
        value, "%.2f, %.2f, %.2f", averages[0], averages[1], averages[2]);
  }
}

#ifdef __linux__
typedef struct {
  uintmax_t total;
  uintmax_t idle;
} CpuTicks;

static CpuTicks read_cpu_ticks(void) {
  CpuTicks ticks = {0};
  StringBuffer *line = string_new("");
  if (append_system_file_line(line, "/proc/stat") &&
      string_has_prefix(line->str, "cpu ")) {
    enum { IDLE = 3, IO_WAIT = 4, TICK_FIELDS = 8, DECIMAL_BASE = 10 };
    const char *cursor = line->str + strlen("cpu ");
    unsigned int field = 0;
    for (; field < TICK_FIELDS; ++field) {
      char *end = NULL;
      errno = 0;
      const uintmax_t count = strtoumax(cursor, &end, DECIMAL_BASE);
      if (end == cursor || errno || count > UINTMAX_MAX - ticks.total) {
        break;
      }
      ticks.total += count;
      if (field == IDLE || field == IO_WAIT) {
        ticks.idle += count;
      }
      cursor = end;
    }
    if (field <= IDLE) {
      ticks = (CpuTicks){0};
    }
  }
  (void)string_release(line, true);
  return ticks;
}
#endif /* __linux__ */

void append_cpu_usage(StringBuffer *value) {
#ifdef __linux__
  const CpuTicks start = read_cpu_ticks();
  if (!start.total) {
    return;
  }
  enum { SAMPLE_INTERVAL_US = 100000 };
  sleep_us(SAMPLE_INTERVAL_US);
  const CpuTicks finish = read_cpu_ticks();
  if (finish.total <= start.total || finish.idle < start.idle) {
    return;
  }
  const uintmax_t total = finish.total - start.total;
  const uintmax_t idle = finish.idle - start.idle;
  if (idle <= total) {
    const double percent_scale = 100.0;
    string_append_format(value,
                         "%.0f%%",
                         percent_scale *
                             ((double)(total - idle) / (double)total));
  }
#else
  (void)value;
#endif /* __linux__ */
}

void append_process_count(StringBuffer *value) {
#ifdef __linux__
  DIR *directory = opendir("/proc");
  if (!directory) {
    return;
  }
  uintmax_t count = 0;
  const struct dirent *entry = NULL;
  while ((entry = readdir(directory))) {
    const size_t digits = strspn(entry->d_name, "0123456789");
    if (digits && entry->d_name[digits] == '\0') {
      ++count;
    }
  }
  (void)closedir(directory);
  string_append_format(value, "%" PRIuMAX, count);
#else
  (void)value;
#endif /* __linux__ */
}

void append_local_datetime(StringBuffer *value) {
  const time_t clock = time(NULL);
  struct tm local = {0};
  enum { DATE_LENGTH = 32 };
  char text[DATE_LENGTH];
  if (clock != (time_t)-1 && localtime_r(&clock, &local) &&
      strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &local)) {
    string_append(value, text);
  }
}

void append_terminal_size(StringBuffer *value) {
  struct winsize size = {0};
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col &&
      size.ws_row) {
    string_append_format(value,
                         "%u columns x %u rows",
                         (unsigned int)size.ws_col,
                         (unsigned int)size.ws_row);
    if (size.ws_xpixel && size.ws_ypixel) {
      string_append_format(value,
                           " (%upx x %upx)",
                           (unsigned int)size.ws_xpixel,
                           (unsigned int)size.ws_ypixel);
    }
  }
}

void append_editor(StringBuffer *value) {
  const char *editor = getenv("VISUAL");
  if (!editor || !*editor) {
    editor = getenv("EDITOR");
  }
  if (!editor || !*editor) {
    return;
  }
  char **words = command_argv(editor);
  if (words && words[0]) {
    char *name = path_basename(words[0]);
    string_append(value, name);
    free(name);
  }
  strings_free(words);
}

static void append_address(StringBuffer *value, const char *address) {
  if (value->len) {
    string_append_char(value, ' ');
  }
  string_append(value, address);
}

void append_dns_servers(StringBuffer *value, const char *path) {
  FILE *stream = fopen(path ? path : "/etc/resolv.conf", "r");
  if (!stream) {
    return;
  }
  enum { DNS_LINE_LENGTH = 4096 };
  const char *spaces = " \t\r\n";
  const char *separators = " \t\r\n#;";
  StringBuffer *ipv6 = string_new("");
  char line[DNS_LINE_LENGTH];
  while (fgets(line, sizeof(line), stream)) {
    const char *key = line + strspn(line, spaces);
    const size_t key_length = strcspn(key, spaces);
    if (key_length != sizeof("nameserver") - 1U ||
        strncmp(key, "nameserver", key_length) != 0) {
      continue;
    }
    char *address = line + ((size_t)(key - line) + key_length);
    address += strspn(address, spaces);
    address[strcspn(address, separators)] = '\0';
    struct in_addr address4 = {0};
    struct in6_addr address6 = {0};
    if (inet_pton(AF_INET, address, &address4) == 1) {
      append_address(value, address);
    } else if (inet_pton(AF_INET6, address, &address6) == 1) {
      append_address(ipv6, address);
    }
  }
  (void)fclose(stream);
  if (ipv6->len) {
    append_address(value, ipv6->str);
  }
  (void)string_release(ipv6, true);
}
