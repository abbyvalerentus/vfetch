/* SPDX-License-Identifier: Unlicense AND MIT */

#include "package_inventory.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "support.h"

#ifdef __linux__
#  include <sys/wait.h>
#  include <errno.h>
#  include <fcntl.h>
#  include <libavutil/time.h>
#  include <poll.h>
#  include <signal.h>
#  include <unistd.h>
#  include "platform.h"
#endif /* __linux__ */

typedef struct {
  const char *manager;
  const char *database;
  const char *record;
} PackageDatabase;

static uintmax_t count_records(PackageDatabase database) {
  FILE *stream = fopen(database.database, "r");
  if (!stream) {
    return 0;
  }
  enum { RECORD_SIZE = 4096 };
  char line[RECORD_SIZE];
  uintmax_t packages = 0;
  while (fgets(line, sizeof(line), stream)) {
    if (string_has_prefix(line, database.record)) {
      ++packages;
    }
  }
  (void)fclose(stream);
  return packages;
}

static uintmax_t count_directories(PackageDatabase database) {
  DIR *directory = opendir(database.database);
  if (!directory) {
    return 0;
  }
  const struct dirent *entry = NULL;
  uintmax_t packages = 0;
  while ((entry = readdir(directory))) {
    if (entry->d_name[0] == '.') {
      continue;
    }
    char *path = format_text(
        "%s/%s/%s", database.database, entry->d_name, database.record);
    struct stat info = {0};
    if (stat(path, &info) == 0) {
      ++packages;
    }
    free(path);
  }
  (void)closedir(directory);
  return packages;
}

static void
append_count(StringBuffer *out, const char *manager, uintmax_t count) {
  if (count) {
    if (out->len) {
      string_append(out, ", ");
    }
    string_append_format(out, "%" PRIuMAX " (%s)", count, manager);
  }
}

#ifdef __linux__
/* Closure membership and package-name filtering follow upstream 2.72.0. */
static bool versioned_path(const char *path) {
  const char *slash = strrchr(path, '/');
  const char *name = slash ? slash + 1 : path;
  const char *suffix = strrchr(name, '-');
  const char *const ignored[] = {"-doc", "-man", "-info", "-dev", "-bin"};
  if (string_has_prefix(name, "nixos-system-") || !suffix) {
    return false;
  }
  for (size_t index = 0; index < sizeof(ignored) / sizeof(ignored[0]);
       ++index) {
    if (strcmp(suffix, ignored[index]) == 0) {
      return false;
    }
  }
  for (const char *dot = strchr(name, '.'); dot; dot = strchr(dot + 1, '.')) {
    if (dot > name && dot[-1] >= '0' && dot[-1] <= '9' && dot[1] >= '0' &&
        dot[1] <= '9') {
      struct stat info = {0};
      return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
    }
  }
  return false;
}

typedef struct {
  StringBuffer *path;
  uintmax_t packages;
} ClosureCount;

static void
count_closure_bytes(ClosureCount *count, const char *bytes, size_t length) {
  enum { MAX_STORE_PATH = 4096 };
  for (size_t index = 0; index < length; ++index) {
    if (bytes[index] == '\n') {
      if (versioned_path(count->path->str)) {
        ++count->packages;
      }
      (void)string_resize(count->path, 0);
    } else if (count->path->len < MAX_STORE_PATH) {
      string_append_char(count->path, bytes[index]);
    }
  }
}

static bool
read_closure(int descriptor, ClosureCount *count, int64_t deadline) {
  struct pollfd ready = {.fd = descriptor, .events = POLLIN};
  enum { POLL_MILLISECONDS = 50, READ_BUFFER_SIZE = 4096 };
  char bytes[READ_BUFFER_SIZE];
  while (av_gettime_relative() < deadline) {
    int available = poll(&ready, 1, POLL_MILLISECONDS);
    if (available < 0 && errno != EINTR) {
      return false;
    }
    if (available > 0) {
      const ssize_t length = read(descriptor, bytes, sizeof(bytes));
      if (length < 0 && errno == EINTR) {
        continue;
      }
      if (length <= 0) {
        return length == 0 && count->path->len == 0;
      }
      count_closure_bytes(count, bytes, (size_t)length);
    }
  }
  return false;
}

static bool wait_for_query(pid_t child, bool complete, int64_t deadline) {
  enum { WAIT_US = 5000 };
  int status = 0;
  while (complete && av_gettime_relative() < deadline) {
    const pid_t waited = waitpid(child, &status, WNOHANG);
    if (waited == child) {
      return WIFEXITED(status) && WEXITSTATUS(status) == 0;
    }
    if (waited < 0 && errno != EINTR) {
      return false;
    }
    sleep_us(WAIT_US);
  }
  (void)kill(child, SIGKILL);
  while (waitpid(child, NULL, 0) < 0 && errno == EINTR) {
  }
  return false;
}

static uintmax_t count_nix_profile(PackageDatabase database) {
  struct stat profile = {0};
  if (stat(database.database, &profile) != 0 || !S_ISDIR(profile.st_mode)) {
    return 0;
  }
  const int sink = open_close_on_exec("/dev/null", O_WRONLY, 0);
  if (sink < 0) {
    return 0;
  }
  int channel[2] = {-1, -1};
  if (pipe_close_on_exec(channel) != 0) {
    (void)close(sink);
    return 0;
  }
  const pid_t child = fork();
  if (child == 0) {
    if (dup2(sink, STDERR_FILENO) >= 0 &&
        dup2(channel[1], STDOUT_FILENO) >= 0) {
      (void)execl(database.record,
                  database.record,
                  "--query",
                  "--requisites",
                  database.database,
                  (char *)NULL);
    }
    _exit(EXIT_FAILURE);
  }
  (void)close(sink);
  (void)close(channel[1]);
  const int64_t deadline = av_gettime_relative() + INT64_C(2000000);
  ClosureCount count = {.path = string_new(""), .packages = 0};
  const bool complete = child > 0 && read_closure(channel[0], &count, deadline);
  (void)close(channel[0]);
  (void)string_release(count.path, true);
  return child > 0 && wait_for_query(child, complete, deadline) ? count.packages
                                                                : 0;
}

static void append_nix_packages(StringBuffer *out) {
  const char *executable = "/run/current-system/sw/bin/nix-store";
  if (access(executable, X_OK) != 0) {
    executable = "/nix/var/nix/profiles/default/bin/nix-store";
  }
  if (access(executable, X_OK) != 0) {
    return;
  }
  static const char *const profile = "/run/current-system";
  const PackageDatabase system = {
      .manager = "nix-system", .database = profile, .record = executable};
  append_count(out, system.manager, count_nix_profile(system));
  const char *user = getenv("USER");
  if (user && *user && !strchr(user, '/') && strcmp(user, ".") != 0 &&
      strcmp(user, "..") != 0) {
    char *path = format_text("/etc/profiles/per-user/%s", user);
    const PackageDatabase account = {
        .manager = "nix-user", .database = path, .record = executable};
    append_count(out, account.manager, count_nix_profile(account));
    free(path);
  }
}
#endif /* __linux__ */

void append_package_inventory(StringBuffer *out) {
  static const PackageDatabase lists[] = {
      {"dpkg", "/var/lib/dpkg/status", "Status: install ok installed"},
      {"apk", "/lib/apk/db/installed", "P:"},
  };
  static const PackageDatabase directories[] = {
      {"pacman", "/var/lib/pacman/local", "desc"},
      {"pkg", "/var/db/pkg", "+CONTENTS"},
      {"pkgsrc", "/usr/pkg/pkgdb", "+CONTENTS"},
      {"flatpak", "/var/lib/flatpak/app", ""},
  };
  for (size_t index = 0; index < sizeof(lists) / sizeof(lists[0]); ++index) {
    append_count(out, lists[index].manager, count_records(lists[index]));
  }
  for (size_t index = 0; index < sizeof(directories) / sizeof(directories[0]);
       ++index) {
    append_count(
        out, directories[index].manager, count_directories(directories[index]));
  }
#ifdef __linux__
  append_nix_packages(out);
#endif /* __linux__ */
}
