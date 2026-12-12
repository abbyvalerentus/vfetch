/* SPDX-License-Identifier: Unlicense */

#ifndef SRC_PLATFORM_H
#define SRC_PLATFORM_H

#include <sys/stat.h> /* IWYU pragma: keep */
#include <sys/types.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  char *bytes;
  size_t length;
} FileMapping;

long modification_nanoseconds(const struct stat *info);
int open_close_on_exec(const char *path, int flags, mode_t mode);
int pipe_close_on_exec(int channel[2]);
int open_cache_lock(const char *path);
FileMapping *map_file(const char *path);
FileMapping *map_descriptor(int descriptor);
void unmap_file(FileMapping *mapping);

typedef struct {
  const char *base;
  const char *component;
} PathParts;

char *path_join(PathParts parts);
char *path_basename(const char *path);
char *absolute_path(const char *path);
char *cache_root(void);
char *user_config_root(void);
int create_directories(const char *path, mode_t mode);
int temporary_file(char *path);
void sleep_us(uint64_t microseconds);
char **command_argv(const char *command);

#endif /* SRC_PLATFORM_H */
