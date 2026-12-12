/* SPDX-License-Identifier: Unlicense */

#include "platform.h"
#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>
#include <fcntl.h>
#ifdef __GLIBC__
#  include <features.h>
#endif /* __GLIBC__ */
#ifndef O_NOFOLLOW
#  include <libgen.h>
#endif /* O_NOFOLLOW */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "support.h"

static int configure_descriptor(int descriptor) {
  if (descriptor < 0) {
    return -1;
  }
  if (descriptor <= STDERR_FILENO) {
    const int copy = fcntl(descriptor, F_DUPFD, STDERR_FILENO + 1);
    const int error = errno;
    (void)close(descriptor);
    errno = error;
    descriptor = copy;
  }
  if (descriptor >= 0 && fcntl(descriptor, F_SETFD, FD_CLOEXEC) != 0) {
    const int error = errno;
    (void)close(descriptor);
    errno = error;
    return -1;
  }
  return descriptor;
}

int open_close_on_exec(const char *path, int flags, mode_t mode) {
#ifdef O_CLOEXEC
  flags |= O_CLOEXEC;
#endif /* O_CLOEXEC */
  const int descriptor = configure_descriptor(open(path, flags, mode));
  return descriptor;
}

int pipe_close_on_exec(int channel[2]) {
  if (pipe(channel) != 0) {
    return -1;
  }
  channel[0] = configure_descriptor(channel[0]);
  channel[1] = configure_descriptor(channel[1]);
  if (channel[0] >= 0 && channel[1] >= 0) {
    return 0;
  }
  const int error = errno;
  if (channel[0] >= 0) {
    (void)close(channel[0]);
  }
  if (channel[1] >= 0) {
    (void)close(channel[1]);
  }
  errno = error;
  return -1;
}

long modification_nanoseconds(const struct stat *info) {
#ifdef st_mtimespec
  return info->st_mtimespec.tv_nsec;
#elif defined(st_mtime)
  return info->st_mtim.tv_nsec;
#elif defined(__GLIBC__) || defined(__OpenBSD__) || defined(__NetBSD__) ||     \
    defined(__APPLE__)
  return (long)info->st_mtimensec;
#else
  (void)info;
  return 0L;
#endif /* st_mtimespec */
}

#ifndef O_NOFOLLOW
static bool has_private_parent(const char *path) {
  struct stat info = {0};
  char *copy = duplicate_string(path);
  const int status = lstat(dirname(copy), &info);
  const int error = errno;
  free(copy);
  if (status != 0) {
    errno = error;
    return false;
  }
  if (!S_ISDIR(info.st_mode) || info.st_uid != geteuid() ||
      (info.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
    errno = EACCES;
    return false;
  }
  return true;
}
#endif /* O_NOFOLLOW */

static bool is_cache_lock_file(const char *path, struct stat *info) {
  if (lstat(path, info) != 0) {
    return false;
  }
  if (!S_ISREG(info->st_mode)) {
    errno = S_ISLNK(info->st_mode) ? ELOOP : EINVAL;
    return false;
  }
  return true;
}

static bool lock_file_matches(const char *path, int descriptor) {
  struct stat entry = {0};
  struct stat opened = {0};
  if (!is_cache_lock_file(path, &entry) || fstat(descriptor, &opened) != 0) {
    return false;
  }
  if (entry.st_dev != opened.st_dev || entry.st_ino != opened.st_ino) {
    errno = EAGAIN;
    return false;
  }
  return true;
}
int open_cache_lock(const char *path) {
  int flags = O_RDWR | O_CREAT | O_NONBLOCK;
#ifdef O_NOFOLLOW
  flags |= O_NOFOLLOW;
#else
  /* A legacy open is confined to a cache directory only its owner can edit. */
  if (!has_private_parent(path)) {
    return -1;
  }
#endif /* O_NOFOLLOW */
  struct stat info = {0};
  if (!is_cache_lock_file(path, &info) && errno != ENOENT) {
    return -1;
  }
  const int descriptor = open_close_on_exec(path, flags, S_IRUSR | S_IWUSR);
  if (descriptor >= 0 && !lock_file_matches(path, descriptor)) {
    const int error = errno;
    (void)close(descriptor);
    errno = error;
    return -1;
  }
  return descriptor;
}

FileMapping *map_descriptor(int descriptor) {
  struct stat info = {0};
  if (fstat(descriptor, &info) != 0) {
    return NULL;
  }
  if (info.st_size < 0 || (uintmax_t)info.st_size > SIZE_MAX) {
    errno = EOVERFLOW;
    return NULL;
  }
  const size_t length = (size_t)info.st_size;
  void *bytes = length == 0U
                    ? NULL
                    : mmap(NULL, length, PROT_READ, MAP_PRIVATE, descriptor, 0);
  if (bytes == MAP_FAILED) {
    return NULL;
  }
  FileMapping *mapping = allocate_array(1U, sizeof(*mapping), false);
  *mapping = (FileMapping){.bytes = bytes, .length = length};
  return mapping;
}

FileMapping *map_file(const char *path) {
  const int descriptor = open_close_on_exec(path, O_RDONLY, 0);
  if (descriptor < 0) {
    return NULL;
  }
  FileMapping *mapping = map_descriptor(descriptor);
  const int error = errno;
  (void)close(descriptor);
  errno = error;
  return mapping;
}

void unmap_file(FileMapping *mapping) {
  if (mapping != NULL) {
    if (mapping->length != 0U) {
      (void)munmap(mapping->bytes, mapping->length);
    }
    free(mapping);
  }
}

char *path_join(PathParts parts) {
  const char *base = parts.base;
  const char *name = parts.component;
  size_t length = strlen(base);
  while (length > 0U && base[length - 1U] == '/') {
    --length;
  }
  while (*name == '/') {
    ++name;
  }
  if (length == 0U && *base == '\0') {
    return duplicate_string(name);
  }
  StringBuffer *joined = string_new(NULL);
  (void)string_append_len(joined, base, length);
  (void)string_append_char(joined, '/');
  (void)string_append(joined, name);
  return string_release(joined, false);
}

char *path_basename(const char *path) {
  const char *start = strrchr(path, '/');
  return duplicate_string(start == NULL ? path : start + 1);
}

static char *current_directory(void) {
  enum { INITIAL_DIRECTORY_CAPACITY = 256U };
  size_t length = INITIAL_DIRECTORY_CAPACITY;
  while (length <= SIZE_MAX / 2U) {
    char *buffer = allocate_array(length, 1U, false);
    if (getcwd(buffer, length) != NULL) {
      return buffer;
    }
    const int error = errno;
    free(buffer);
    if (error != ERANGE) {
      errno = error;
      return NULL;
    }
    length *= 2U;
  }
  errno = ENAMETOOLONG;
  return NULL;
}

static void
append_component(StringBuffer *absolute, const char *start, size_t length) {
  if (length == 0U || (length == 1U && start[0] == '.')) {
    return;
  }
  if (length == 2U && start[0] == '.' && start[1] == '.') {
    const char *last = strrchr(absolute->str, '/');
    if (last > absolute->str) {
      (void)string_resize(absolute, (size_t)(last - absolute->str));
    } else {
      (void)string_resize(absolute, 1U);
    }
    return;
  }
  if (absolute->len > 1U) {
    (void)string_append_char(absolute, '/');
  }
  (void)string_append_len(absolute, start, length);
}

char *absolute_path(const char *path) {
  char *joined = NULL;
  if (*path != '/') {
    char *directory = current_directory();
    if (directory == NULL) {
      return NULL;
    }
    joined = path_join((PathParts){.base = directory, .component = path});
    free(directory);
    path = joined;
  }
  StringBuffer *absolute = string_new("/");
  const char *start = path + 1;
  for (const char *cursor = start;; ++cursor) {
    if (*cursor == '/' || *cursor == '\0') {
      append_component(absolute, start, (size_t)(cursor - start));
      if (*cursor == '\0') {
        break;
      }
      start = cursor + 1;
    }
  }
  free(joined);
  return string_release(absolute, false);
}

char *user_config_root(void) {
  const char *base = getenv("XDG_CONFIG_HOME");
  if (base && base[0] == '/') {
    return duplicate_string(base);
  }
  const char *home = getenv("HOME");
  return home && home[0] == '/'
             ? path_join((PathParts){.base = home, .component = ".config"})
             : NULL;
}

char *cache_root(void) {
  const char *cache = getenv("XDG_CACHE_HOME");
  if (cache != NULL && cache[0] == '/') {
    return path_join((PathParts){.base = cache, .component = "vfetch"});
  }
  const char *home = getenv("HOME");
  return path_join((PathParts){.base = home == NULL ? "." : home,
                               .component = ".cache/vfetch"});
}

static int create_directory(const char *path, mode_t mode) {
  if (mkdir(path, mode) == 0) {
    return 0;
  }
  if (errno != EEXIST) {
    return -1;
  }
  struct stat info = {0};
  if (stat(path, &info) != 0) {
    return -1;
  }
  if (!S_ISDIR(info.st_mode)) {
    errno = ENOTDIR;
    return -1;
  }
  return 0;
}

int create_directories(const char *path, mode_t mode) {
  char *directory = duplicate_string(path);
  int status = 0;
  for (char *cursor = directory; *cursor != '\0'; ++cursor) {
    if (*cursor == '/' && cursor != directory && cursor[-1] != '/') {
      *cursor = '\0';
      status = create_directory(directory, mode);
      *cursor = '/';
      if (status != 0) {
        break;
      }
    }
  }
  if (status == 0) {
    status = create_directory(directory, mode);
  }
  const int error = errno;
  free(directory);
  errno = error;
  return status;
}

static int create_private_file(char *path) {
  const int descriptor = mkstemp(path);
  if (descriptor < 0) {
    return -1;
  }
  struct stat info = {0};
  const int status = fstat(descriptor, &info);
  if (status == 0 && (info.st_mode & (S_IRWXG | S_IRWXO)) == 0) {
    return descriptor;
  }
  const int error = errno;
  (void)close(descriptor);
  if (unlink(path) != 0) {
    return -1;
  }
  if (status != 0) {
    errno = error;
    return -1;
  }
  /* Older mkstemp implementations may create a publicly readable file. */
  return open(path, O_RDWR | O_CREAT | O_EXCL, S_IRUSR | S_IWUSR);
}

int temporary_file(char *path) {
  const int descriptor = create_private_file(path);
  const int configured = configure_descriptor(descriptor);
  const int error = errno;
  if (descriptor >= 0 && configured < 0) {
    (void)unlink(path);
  }
  errno = error;
  return configured;
}

void sleep_us(uint64_t microseconds) {
  enum { MICROSECONDS_IN_SECOND = 1000000, NANOSECONDS_IN_MICROSECOND = 1000 };
  struct timespec remaining = {
      .tv_sec = (time_t)(microseconds / MICROSECONDS_IN_SECOND),
      .tv_nsec = (long)(microseconds % MICROSECONDS_IN_SECOND) *
                 NANOSECONDS_IN_MICROSECOND,
  };
  while (nanosleep(&remaining, &remaining) != 0 && errno == EINTR) {
  }
}

static bool is_separator(char byte) {
  return byte == ' ' || byte == '\t' || byte == '\n' || byte == '\r';
}

static bool
append_word_byte(StringBuffer *word, const char **cursor, char *quote) {
  const char character = **cursor;
  if ((character == '\'' || character == '"') && *quote == '\0') {
    *quote = character;
  } else if (character == *quote) {
    *quote = '\0';
  } else if (character == '\\' && *quote != '\'') {
    const char next = (*cursor)[1];
    if (next == '\0') {
      return false;
    }
    if (*quote == '"' && next != '"' && next != '\\' && next != '$' &&
        next != '`' && next != '\n') {
      (void)string_append_char(word, character);
    } else {
      ++*cursor;
      if (next != '\n') {
        (void)string_append_char(word, next);
      }
    }
  } else {
    (void)string_append_char(word, character);
  }
  ++*cursor;
  return true;
}

char **command_argv(const char *command) {
  char **args =
      (char **)allocate_array(strlen(command) + 1U, sizeof(*args), true);
  size_t count = 0U;
  const char *cursor = command;
  while (*cursor != '\0') {
    if (*cursor == '#') {
      const char *newline = strchr(cursor, '\n');
      if (newline == NULL) {
        break;
      }
      cursor = newline;
    } else if (is_separator(*cursor)) {
      ++cursor;
    } else {
      StringBuffer *word = string_new(NULL);
      char quote = '\0';
      while (*cursor != '\0' && (quote != '\0' || !is_separator(*cursor))) {
        if (!append_word_byte(word, &cursor, &quote)) {
          quote = '\\';
          break;
        }
      }
      if (quote != '\0') {
        (void)string_release(word, true);
        strings_free(args);
        errno = EINVAL;
        return NULL;
      }
      args[count++] = string_release(word, false);
    }
  }
  if (count == 0U) {
    strings_free(args);
    errno = EINVAL;
    return NULL;
  }
  return args;
}
