/* SPDX-License-Identifier: Unlicense AND MIT */

#include "system_probe.h"
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "desktop_session.h"
#include "package_inventory.h"
#include "support.h"
#include "system_devices.h"
#include "system_inventory.h"

#if defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__) ||     \
    defined(__DragonFly__)
#  include <sys/mount.h>
#  include <sys/param.h>
#  include <sys/sysctl.h>
#  include <sys/time.h>
#  include <time.h>
#endif /* defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__)  \
          || defined(__DragonFly__) */
#if defined(__OpenBSD__) || defined(__NetBSD__)
#  include <uvm/uvm_extern.h>
#endif /* defined(__OpenBSD__) || defined(__NetBSD__) */

#ifdef __linux__
#  include <limits.h>
#endif /* __linux__ */

enum {
  PROBE_LINE_SIZE = 4096,
  DECIMAL_BASE = 10,
  KIBIBYTE = 1024,
  SECONDS_PER_MINUTE = 60,
  MINUTES_PER_HOUR = 60,
  HOURS_PER_DAY = 24
};

typedef struct {
  uintmax_t used;
  uintmax_t total;
} Capacity;

#ifdef __linux__
/* Linux probe algorithms adapted from upstream 2.72.0.
 * See LICENSES/system-probes.MIT. */
static uintmax_t read_uptime(void) {
  FILE *stream = fopen("/proc/uptime", "r");
  if (!stream) {
    return 0;
  }
  uintmax_t seconds = 0;
  char line[PROBE_LINE_SIZE];
  if (fgets(line, sizeof(line), stream) && *line >= '0' && *line <= '9') {
    errno = 0;
    seconds = strtoumax(line, NULL, DECIMAL_BASE);
    if (errno) {
      seconds = 0;
    }
  }
  (void)fclose(stream);
  return seconds;
}

static Capacity read_memory(void) {
  static const char *const keys[] = {"MemTotal:",
                                     "MemAvailable:",
                                     "MemFree:",
                                     "Buffers:",
                                     "Cached:",
                                     "SReclaimable:",
                                     "Shmem:"};
  enum { TOTAL, AVAILABLE, FREE, BUFFERS, CACHE, RECLAIMABLE, SHARED };
  uintmax_t kib[sizeof(keys) / sizeof(keys[0])] = {0};
  FILE *stream = fopen("/proc/meminfo", "r");
  if (stream) {
    char line[PROBE_LINE_SIZE];
    while (fgets(line, sizeof(line), stream)) {
      for (size_t field = 0; field < sizeof(keys) / sizeof(keys[0]); ++field) {
        size_t length = strlen(keys[field]);
        if (strncmp(line, keys[field], length) == 0) {
          kib[field] = strtoumax(line + length, NULL, DECIMAL_BASE);
          kib[field] = kib[field] > UINTMAX_MAX / KIBIBYTE ? 0 : kib[field];
        }
      }
    }
    (void)fclose(stream);
  }
  uintmax_t available = kib[AVAILABLE];
  if (available == 0 || available > kib[TOTAL]) {
    uintmax_t spare = kib[FREE] + kib[BUFFERS] + kib[CACHE] + kib[RECLAIMABLE];
    available = spare > kib[SHARED] ? spare - kib[SHARED] : 0;
  }
  return (Capacity){
      .used = available <= kib[TOTAL] ? (kib[TOTAL] - available) * KIBIBYTE : 0,
      .total = kib[TOTAL] * KIBIBYTE};
}

static void append_cpu_model(StringBuffer *value) {
  if (!append_system_property(value,
                              (SystemProperty){.file = "/proc/cpuinfo",
                                               .key = "model name",
                                               .delimiter = ':'})) {
    (void)append_system_property(value,
                                 (SystemProperty){.file = "/proc/cpuinfo",
                                                  .key = "Hardware",
                                                  .delimiter = ':'});
  }
}
#elif defined(__OpenBSD__) || defined(__NetBSD__) || defined(__FreeBSD__) ||   \
    defined(__DragonFly__)
/* BSD probes adapted from upstream 2.72.0. See LICENSES/system-probes.MIT. */
static uintmax_t read_uptime(void) {
#  ifdef __NetBSD__
  struct timespec boot = {0};
#  else
  struct timeval boot = {0};
#  endif /* __NetBSD__ */
  size_t length = sizeof(boot);
  int mib[] = {CTL_KERN, KERN_BOOTTIME};
  if (sysctl(mib, 2, &boot, &length, NULL, 0) != 0) {
    return 0;
  }
  const double seconds = difftime(time(NULL), boot.tv_sec);
  return seconds > 0.0 && seconds < (double)UINTMAX_MAX ? (uintmax_t)seconds
                                                        : 0;
}

static Capacity read_memory(void) {
#  if defined(__OpenBSD__) || defined(__NetBSD__)
#    ifdef __NetBSD__
  struct uvmexp_sysctl memory = {0};
  int mib[] = {CTL_VM, VM_UVMEXP2};
#    else
  struct uvmexp memory = {0};
  int mib[] = {CTL_VM, VM_UVMEXP};
#    endif /* __NetBSD__ */
  size_t length = sizeof(memory);
  const long page_size = sysconf(_SC_PAGESIZE);
  if (page_size > 0 && sysctl(mib, 2, &memory, &length, NULL, 0) == 0) {
    const uintmax_t pages = (uintmax_t)memory.npages;
    const uintmax_t used = (uintmax_t)memory.active +
                           (uintmax_t)memory.inactive + (uintmax_t)memory.wired;
    if (pages <= UINTMAX_MAX / (uintmax_t)page_size && used <= pages) {
      return (Capacity){.used = used * (uintmax_t)page_size,
                        .total = pages * (uintmax_t)page_size};
    }
  }
#  else
  uint64_t total = 0;
  unsigned int free_pages = 0;
  unsigned int inactive_pages = 0;
  size_t length = sizeof(total);
  const long page_size = sysconf(_SC_PAGESIZE);
  if (page_size > 0 &&
      sysctlbyname("hw.physmem", &total, &length, NULL, 0) == 0) {
    size_t free_length = sizeof(free_pages);
    size_t inactive_length = sizeof(inactive_pages);
    if (sysctlbyname(
            "vm.stats.vm.v_free_count", &free_pages, &free_length, NULL, 0) ==
            0 &&
        sysctlbyname("vm.stats.vm.v_inactive_count",
                     &inactive_pages,
                     &inactive_length,
                     NULL,
                     0) == 0) {
      const uintmax_t spare = (uintmax_t)free_pages + inactive_pages;
      const uintmax_t size = (uintmax_t)page_size;
      if (spare <= total / size) {
        return (Capacity){.total = total, .used = total - spare * size};
      }
    }
  }
#  endif /* defined(__OpenBSD__) || defined(__NetBSD__) */
  return (Capacity){0};
}

static void append_cpu_model(StringBuffer *value) {
  char model[PROBE_LINE_SIZE] = {0};
  size_t length = sizeof(model);
  int mib[] = {CTL_HW, HW_MODEL};
  if (sysctl(mib, 2, model, &length, NULL, 0) == 0) {
    model[sizeof(model) - 1U] = '\0';
    string_append(value, model);
  }
}
#else
static uintmax_t read_uptime(void) {
  return 0;
}

static Capacity read_memory(void) {
  return (Capacity){0};
}

static void append_cpu_model(StringBuffer *value) {
  (void)value;
}
#endif /* __linux__ */

static void append_bytes(StringBuffer *value, uintmax_t bytes) {
  static const char *const units[] = {
      "B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB"};
  if (bytes < KIBIBYTE) {
    string_append_format(value, "%" PRIuMAX " B", bytes);
    return;
  }
  const double step = KIBIBYTE;
  double amount = (double)bytes;
  size_t unit = 0;
  while (amount >= step && unit + 1U < sizeof(units) / sizeof(units[0])) {
    amount /= step;
    ++unit;
  }
  string_append_format(value, "%.2f %s", amount, units[unit]);
}

static void append_capacity(StringBuffer *value, Capacity data) {
  if (data.total) {
    const double percent_scale = 100.0;
    append_bytes(value, data.used);
    string_append(value, " / ");
    append_bytes(value, data.total);
    string_append_format(value,
                         " (%.0f%%)",
                         percent_scale *
                             ((double)data.used / (double)data.total));
  }
}

#ifdef __linux__
static void decode_mount_point(char *path) {
  char *decoded = path;
  while (*path) {
    enum { OCTAL_BASE = 8, OCTAL_DIGITS = 3, ESCAPE_LENGTH = 4 };
    if (path[0] == '\\' && strspn(path + 1, "01234567") >= OCTAL_DIGITS) {
      const int byte = ((path[1] - '0') * OCTAL_BASE * OCTAL_BASE) +
                       ((path[2] - '0') * OCTAL_BASE) + (path[3] - '0');
      if (byte > 0 && byte <= UCHAR_MAX) {
        *decoded++ = (char)byte;
        path += ESCAPE_LENGTH;
        continue;
      }
    }
    *decoded++ = *path++;
  }
  *decoded = '\0';
}

#endif /* __linux__ */

static void append_filesystem_type(StringBuffer *value, const char *path) {
#ifdef __linux__
  char resolved[PATH_MAX];
  if (!realpath(path, resolved)) {
    return;
  }
  FILE *mounts = fopen("/proc/self/mounts", "r");
  if (!mounts) {
    return;
  }
  StringBuffer *type = string_new("");
  size_t longest = 0;
  char record[PROBE_LINE_SIZE];
  while (!feof(mounts) && !ferror(mounts) &&
         fgets(record, sizeof(record), mounts)) {
    if (!feof(mounts) && !ferror(mounts) && !strchr(record, '\n')) {
      int byte = 0;
      do {
        byte = fgetc(mounts);
      } while (byte != '\n' && byte != EOF);
    }
    char *cursor = NULL;
    const char *spaces = " \t\r\n";
    if (!strtok_r(record, spaces, &cursor)) {
      continue;
    }
    char *mountpoint = strtok_r(NULL, spaces, &cursor);
    const char *current_type = strtok_r(NULL, spaces, &cursor);
    if (!mountpoint || !current_type) {
      continue;
    }
    decode_mount_point(mountpoint);
    const size_t length = strlen(mountpoint);
    if (length >= longest && string_has_prefix(resolved, mountpoint) &&
        (length == 1U || resolved[length] == '/' || resolved[length] == '\0')) {
      longest = length;
      (void)string_resize(type, 0);
      string_append(type, current_type);
    }
  }
  (void)fclose(mounts);
  if (type->len) {
    string_append_format(value, " - %s", type->str);
  }
  (void)string_release(type, true);
#elif defined(__NetBSD__)
  struct statvfs mounted = {0};
  if (statvfs(path, &mounted) == 0 && mounted.f_fstypename[0]) {
    string_append_format(value, " - %s", mounted.f_fstypename);
  }
#elif defined(__OpenBSD__) || defined(__FreeBSD__) || defined(__DragonFly__)
  struct statfs mounted = {0};
  if (statfs(path, &mounted) == 0 && mounted.f_fstypename[0]) {
    string_append_format(value, " - %s", mounted.f_fstypename);
  }
#else
  (void)value;
  (void)path;
#endif /* __linux__ */
}

static void append_disk(StringBuffer *value, const char *path) {
  const char *directory = path ? path : "/";
  struct statvfs disk = {0};
  if (statvfs(directory, &disk) != 0) {
    return;
  }
  const uintmax_t size = disk.f_frsize;
  const uintmax_t blocks = disk.f_blocks;
  const uintmax_t free_blocks = disk.f_bfree;
  if (!size || !blocks || blocks > UINTMAX_MAX / size || free_blocks > blocks) {
    return;
  }
  append_capacity(value,
                  (Capacity){.total = blocks * size,
                             .used = (blocks - free_blocks) * size});
  append_filesystem_type(value, directory);
  if (disk.f_flag & ST_RDONLY) {
    string_append(value, " [Read-only]");
  }
}

static void
append_duration_unit(StringBuffer *value, uintmax_t amount, const char *unit) {
  if (amount > 0) {
    if (value->len > 0) {
      string_append(value, ", ");
    }
    string_append_format(
        value, "%" PRIuMAX " %s%s", amount, unit, amount == 1U ? "" : "s");
  }
}

static void append_uptime(StringBuffer *value) {
  const uintmax_t seconds = read_uptime();
  if (seconds < SECONDS_PER_MINUTE) {
    append_duration_unit(value, seconds, "sec");
    return;
  }
  const uintmax_t minutes =
      (seconds / SECONDS_PER_MINUTE) +
      (seconds % SECONDS_PER_MINUTE >= SECONDS_PER_MINUTE / 2 ? 1U : 0U);
  const uintmax_t hours = minutes / MINUTES_PER_HOUR;
  append_duration_unit(value, hours / HOURS_PER_DAY, "day");
  append_duration_unit(value, hours % HOURS_PER_DAY, "hour");
  append_duration_unit(value, minutes % MINUTES_PER_HOUR, "min");
}

static void append_cpu_frequency(StringBuffer *value) {
  StringBuffer *frequency = string_new("");
  if (append_system_file_line(
          frequency, "/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq")) {
    enum { MEGAHERTZ_PER_GIGAHERTZ = 1000 };
    const double kilohertz_per_gigahertz =
        (double)MEGAHERTZ_PER_GIGAHERTZ * (double)MEGAHERTZ_PER_GIGAHERTZ;
    const uintmax_t kilohertz = strtoumax(frequency->str, NULL, DECIMAL_BASE);
    if (kilohertz > 0 && kilohertz < UINT32_MAX) {
      string_append_format(
          value, " @ %.2f GHz", (double)kilohertz / kilohertz_per_gigahertz);
    }
  }
  (void)string_release(frequency, true);
}

static void append_cpu(StringBuffer *value, const struct utsname *identity) {
  append_cpu_model(value);
  const char *suffix = strstr(value->str, " with Radeon Graphics");
  if (suffix) {
    (void)string_resize(value, (size_t)(suffix - value->str));
  }
  if (!value->len) {
    string_append(value, identity->machine);
  }
#ifdef _SC_NPROCESSORS_ONLN
  const long cores = sysconf(_SC_NPROCESSORS_ONLN);
  if (cores > 0) {
    string_append_format(value, " (%ld)", cores);
  }
#endif /* _SC_NPROCESSORS_ONLN */
  append_cpu_frequency(value);
}

void append_system_id(StringBuffer *value) {
  if (!append_system_property(value,
                              (SystemProperty){.file = "/etc/os-release",
                                               .key = "ID",
                                               .delimiter = '='})) {
    (void)append_system_property(value,
                                 (SystemProperty){.file = "/usr/lib/os-release",
                                                  .key = "ID",
                                                  .delimiter = '='});
  }
}

static void append_host(StringBuffer *value) {
  if (!append_system_file_line(value, "/sys/class/dmi/id/product_name")) {
    return;
  }
  StringBuffer *version = string_new("");
  if (append_system_file_line(version, "/sys/class/dmi/id/product_version") &&
      strcmp(version->str, value->str) != 0) {
    string_append_format(value, " (%s)", version->str);
  }
  (void)string_release(version, true);
}

static Capacity read_swap(void) {
  StringBuffer *total_line = string_new("");
  StringBuffer *free_line = string_new("");
  const bool available =
      append_system_property(total_line,
                             (SystemProperty){.file = "/proc/meminfo",
                                              .key = "SwapTotal",
                                              .delimiter = ':'}) &&
      append_system_property(free_line,
                             (SystemProperty){.file = "/proc/meminfo",
                                              .key = "SwapFree",
                                              .delimiter = ':'});
  const uintmax_t total =
      available ? strtoumax(total_line->str, NULL, DECIMAL_BASE) : 0;
  const uintmax_t free_space =
      available ? strtoumax(free_line->str, NULL, DECIMAL_BASE) : 0;
  (void)string_release(total_line, true);
  (void)string_release(free_line, true);
  if (free_space > total || total > UINTMAX_MAX / KIBIBYTE) {
    return (Capacity){0};
  }
  return (Capacity){.total = total * KIBIBYTE,
                    .used = (total - free_space) * KIBIBYTE};
}

static void append_locale(StringBuffer *value) {
  const char *const keys[] = {"LC_ALL", "LC_CTYPE", "LANG"};
  for (size_t index = 0; index < sizeof(keys) / sizeof(keys[0]); ++index) {
    const char *setting = getenv(keys[index]);
    if (setting && *setting) {
      string_append(value, setting);
      return;
    }
  }
}

void append_system_title(StringBuffer *value) {
  struct utsname identity = {0};
  (void)uname(&identity);
  const char *user = getenv("USER");
  string_append_format(value, "%s@%s", user ? user : "user", identity.nodename);
}

static void append_system_value(StringBuffer *value,
                                SystemField field,
                                const char *path,
                                StringBuffer *name) {
  struct utsname identity = {0};
  (void)uname(&identity);
  switch (field) {
    case SYSTEM_TITLE:
      append_system_title(value);
      break;
    case SYSTEM_OS:
      if (!append_system_property(value,
                                  (SystemProperty){.file = "/etc/os-release",
                                                   .key = "PRETTY_NAME",
                                                   .delimiter = '='}) &&
          !append_system_property(
              value,
              (SystemProperty){.file = "/usr/lib/os-release",
                               .key = "PRETTY_NAME",
                               .delimiter = '='})) {
        string_append_format(
            value, "%s %s", identity.sysname, identity.release);
      }
      if (identity.machine[0]) {
        string_append_format(value, " %s", identity.machine);
      }
      break;
    case SYSTEM_HOST:
      append_host(value);
      break;
    case SYSTEM_KERNEL:
      string_append_format(value, "%s %s", identity.sysname, identity.release);
      break;
    case SYSTEM_UPTIME:
      append_uptime(value);
      break;
    case SYSTEM_CPU:
      append_cpu(value, &identity);
      break;
    case SYSTEM_MEMORY:
      append_capacity(value, read_memory());
      break;
    case SYSTEM_SWAP:
      append_capacity(value, read_swap());
      break;
    case SYSTEM_DISK:
      append_disk(value, path);
      if (name) {
        string_append(name, path ? path : "/");
      }
      break;
    case SYSTEM_PACKAGES:
      append_package_inventory(value);
      break;
    case SYSTEM_SHELL: {
      const char *shell = getenv("SHELL");
      if (shell) {
        const char *basename = strrchr(shell, '/');
        string_append(value, basename ? basename + 1 : shell);
      }
      break;
    }
    case SYSTEM_LOCALE:
      append_locale(value);
      break;
    case SYSTEM_LOCAL_IP:
      read_local_address(&(DeviceReading){.value = value, .name = name});
      break;
    case SYSTEM_TERMINAL:
      append_terminal_name(value);
      break;
    case SYSTEM_TERMINAL_FONT:
      append_terminal_font(value);
      break;
    case SYSTEM_DE:
      append_desktop_environment(value);
      break;
    case SYSTEM_WM:
      append_window_manager(value);
      break;
    case SYSTEM_WM_THEME:
      append_window_manager_theme(value);
      break;
    case SYSTEM_THEME:
      append_desktop_style(value, DESKTOP_THEME);
      break;
    case SYSTEM_ICONS:
      append_desktop_style(value, DESKTOP_ICONS);
      break;
    case SYSTEM_FONT:
      append_desktop_style(value, DESKTOP_FONT);
      break;
    case SYSTEM_CURSOR:
      append_desktop_cursor(value);
      break;
    case SYSTEM_BIOS:
      append_firmware(&(DeviceReading){.value = value, .name = name});
      break;
    case SYSTEM_BOARD:
      append_baseboard(value);
      break;
    case SYSTEM_INITSYSTEM:
      append_init_system(value);
      break;
    case SYSTEM_LOADAVG:
      append_load_average(value);
      break;
    case SYSTEM_PROCESSES:
      append_process_count(value);
      break;
    case SYSTEM_DATETIME:
      append_local_datetime(value);
      break;
    case SYSTEM_TERMINALSIZE:
      append_terminal_size(value);
      break;
    case SYSTEM_EDITOR:
      append_editor(value);
      break;
    case SYSTEM_DNS:
      append_dns_servers(value, path);
      break;
    case SYSTEM_CUSTOM:
      if (path) {
        string_append(value, path);
      }
      break;
    case SYSTEM_CPU_USAGE:
      append_cpu_usage(value);
      break;
    case SYSTEM_CHASSIS:
      append_chassis(value);
      break;
    case SYSTEM_TPM:
      append_security_processor(value);
      break;
    case SYSTEM_BRIGHTNESS:
    case SYSTEM_GPU:
    case SYSTEM_DISPLAY:
    case SYSTEM_BATTERY:
    case SYSTEM_POWER_ADAPTER:
    default:
      break;
  }
}

DynamicArray *read_system_values(SystemField field, const char *path) {
  DynamicArray *readings = array_new(sizeof(DeviceReading));
  if (field == SYSTEM_GPU) {
    read_graphics_cards(readings);
  } else if (field == SYSTEM_DISPLAY) {
    read_displays(readings);
  } else if (field == SYSTEM_BATTERY) {
    read_batteries(readings);
  } else if (field == SYSTEM_POWER_ADAPTER) {
    read_power_adapters(readings);
  } else if (field == SYSTEM_BRIGHTNESS) {
    read_backlights(readings);
  } else {
    const DeviceReading reading = {.value = string_new(""),
                                   .name = string_new("")};
    append_system_value(reading.value, field, path, reading.name);
    array_append(readings, &reading, 1);
  }
  return readings;
}
