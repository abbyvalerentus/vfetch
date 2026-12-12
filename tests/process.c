/* SPDX-License-Identifier: Unlicense */

#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <lauxlib.h>
#include <limits.h>
#include <lua.h>
#include <lualib.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <utime.h>
#ifdef __linux__
#  include <pty.h>
#elif defined(__FreeBSD__)
#  include <libutil.h>
#else
#  include <util.h>
#endif /* __linux__ */

static int system_error(lua_State *lua) {
  return luaL_error(lua, "%s", strerror(errno));
}

static int checked_int(lua_State *lua, int index) {
  const lua_Integer value = luaL_checkinteger(lua, index);
  luaL_argcheck(lua,
                value >= INT_MIN && value <= INT_MAX,
                index,
                "outside the range of int");
  return (int)value;
}

enum {
  CHILD_SETUP_FAILED = 126,
  CHILD_EXEC_FAILED = 127,
  ENVIRONMENT_BYTES = 32768
};

static bool apply_environment(lua_State *lua, char *buffer) {
  size_t remaining = ENVIRONMENT_BYTES;
  lua_pushnil(lua);
  while (lua_next(lua, 2) != 0) {
    const char *key = luaL_checkstring(lua, -2);
    const char *value = luaL_checkstring(lua, -1);
    const size_t key_size = strlen(key);
    const size_t value_size = strlen(value);
    if (key_size >= remaining || value_size >= remaining - key_size) {
      return false;
    }
    const size_t length = key_size + value_size + sizeof("=");
    if (length > remaining) {
      return false;
    }
    memcpy(buffer, key, key_size);
    buffer[key_size] = '=';
    memcpy(buffer + key_size + 1U, value, value_size + 1U);
    if (putenv(buffer) != 0) {
      return false;
    }
    buffer += length;
    remaining -= length;
    lua_pop(lua, 1);
  }
  return true;
}

enum { MAX_COMMAND_ARGUMENTS = 128, COMMAND_BYTES = 65536 };

typedef struct {
  char bytes[COMMAND_BYTES];
  char *argv[MAX_COMMAND_ARGUMENTS + 1];
} CommandArguments;

static bool read_arguments(lua_State *lua, CommandArguments *command) {
  luaL_checktype(lua, 1, LUA_TTABLE);
  const size_t count = lua_rawlen(lua, 1);
  if (count == 0 || count > MAX_COMMAND_ARGUMENTS) {
    return false;
  }
  char *buffer = command->bytes;
  size_t remaining = sizeof(command->bytes);
  for (lua_Integer index = 0; index < (lua_Integer)count; ++index) {
    lua_rawgeti(lua, 1, index + 1);
    size_t length = 0;
    const char *value = luaL_checklstring(lua, -1, &length);
    if (length >= remaining) {
      return false;
    }
    memcpy(buffer, value, length + 1U);
    lua_pop(lua, 1);
    command->argv[index] = buffer;
    buffer += length + 1U;
    remaining -= length + 1U;
  }
  return true;
}

static int spawn(lua_State *lua) {
  luaL_checktype(lua, 2, LUA_TTABLE);
  const int input = checked_int(lua, 3);
  const int output = checked_int(lua, 4);
  const int diagnostics = checked_int(lua, 5);
  CommandArguments command = {0};
  if (!read_arguments(lua, &command)) {
    return luaL_error(lua, "command argument count or length is out of range");
  }

  const pid_t child = fork();
  if (child == 0) {
    static char environment[ENVIRONMENT_BYTES];
    if (!apply_environment(lua, environment)) {
      _exit(CHILD_SETUP_FAILED);
    }
    if (command.argv[0] && dup2(input, STDIN_FILENO) >= 0 &&
        dup2(output, STDOUT_FILENO) >= 0 &&
        dup2(diagnostics, STDERR_FILENO) >= 0) {
      (void)execvp(command.argv[0], command.argv);
    }
    (void)close(STDIN_FILENO);
    (void)close(STDOUT_FILENO);
    (void)close(STDERR_FILENO);
    _exit(CHILD_EXEC_FAILED);
  }
  if (child < 0) {
    return system_error(lua);
  }
  lua_pushinteger(lua, child);
  return 1;
}

static int wait_child(lua_State *lua) {
  int status = 0;
  const pid_t child = checked_int(lua, 1);
  const int options = lua_toboolean(lua, 2) ? WNOHANG : 0;
  pid_t result = -1;
  do {
    result = waitpid(child, &status, options);
  } while (result < 0 && errno == EINTR);
  if (result < 0) {
    return system_error(lua);
  }
  if (result == 0) {
    lua_pushnil(lua);
  } else {
    enum { SIGNAL_STATUS = 128 };
    lua_pushinteger(lua,
                    WIFSIGNALED(status) ? SIGNAL_STATUS + WTERMSIG(status)
                                        : WEXITSTATUS(status));
  }
  return 1;
}

static int signal_child(lua_State *lua) {
  const pid_t child = checked_int(lua, 1);
  const int signum = checked_int(lua, 2);
  return kill(child, signum) == 0 ? 0 : system_error(lua);
}

static int open_descriptor(lua_State *lua) {
  const char *path = luaL_checkstring(lua, 1);
  const bool create = lua_toboolean(lua, 2) != 0;
  const int descriptor = open(path,
                              create ? O_WRONLY | O_CREAT | O_TRUNC : O_RDONLY,
                              S_IRUSR | S_IWUSR);
  if (descriptor < 0) {
    return system_error(lua);
  }
  if (fcntl(descriptor, F_SETFD, FD_CLOEXEC) < 0) {
    (void)close(descriptor);
    return system_error(lua);
  }
  lua_pushinteger(lua, descriptor);
  return 1;
}

static int close_descriptor(lua_State *lua) {
  return close(checked_int(lua, 1)) == 0 ? 0 : system_error(lua);
}

static int write_descriptor(lua_State *lua) {
  const int descriptor = checked_int(lua, 1);
  size_t size = 0;
  const char *data = luaL_checklstring(lua, 2, &size);
  const ssize_t count = write(descriptor, data, size);
  if (count < 0 || (size_t)count != size) {
    return system_error(lua);
  }
  return 0;
}

static int read_terminal(lua_State *lua) {
  struct pollfd descriptor = {.fd = checked_int(lua, 1), .events = POLLIN};
  const int timeout = checked_int(lua, 2);
  const int ready = poll(&descriptor, 1, timeout);
  if (ready < 0 && errno != EINTR) {
    return system_error(lua);
  }
  if (ready <= 0) {
    lua_pushnil(lua);
    return 1;
  }
  enum { READ_BUFFER = 65536 };
  char buffer[READ_BUFFER];
  const ssize_t count = read(descriptor.fd, buffer, sizeof(buffer));
  if (count < 0 && errno != EIO && errno != EINTR) {
    return system_error(lua);
  }
  lua_pushlstring(lua, buffer, count > 0 ? (size_t)count : 0U);
  return 1;
}

static int new_terminal(lua_State *lua) {
  int master = -1;
  int slave = -1;
  if (openpty(&master, &slave, NULL, NULL, NULL) != 0) {
    return system_error(lua);
  }
  if (fcntl(master, F_SETFD, FD_CLOEXEC) < 0 ||
      fcntl(slave, F_SETFD, FD_CLOEXEC) < 0) {
    (void)close(master);
    (void)close(slave);
    return system_error(lua);
  }
  lua_pushinteger(lua, master);
  lua_pushinteger(lua, slave);
  return 2;
}

static int terminal_size(lua_State *lua) {
  enum { DESCRIPTOR_ARG = 1, ROWS_ARG, COLUMNS_ARG, XPIXELS_ARG, YPIXELS_ARG };
  struct winsize size = {0};
  size.ws_row = (unsigned short)checked_int(lua, ROWS_ARG);
  size.ws_col = (unsigned short)checked_int(lua, COLUMNS_ARG);
  size.ws_xpixel = (unsigned short)checked_int(lua, XPIXELS_ARG);
  size.ws_ypixel = (unsigned short)checked_int(lua, YPIXELS_ARG);
  return ioctl(checked_int(lua, DESCRIPTOR_ARG), TIOCSWINSZ, &size) == 0
             ? 0
             : system_error(lua);
}

static int terminal_attributes(lua_State *lua) {
  struct termios attributes = {0};
  if (tcgetattr(checked_int(lua, 1), &attributes) != 0) {
    return system_error(lua);
  }
  lua_pushlstring(lua, (const char *)&attributes, sizeof(attributes));
  return 1;
}

static int monotonic(lua_State *lua) {
  struct timespec now = {0};
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
    return system_error(lua);
  }
  const double nanoseconds = 1.0e9;
  lua_pushnumber(lua, (double)now.tv_sec + ((double)now.tv_nsec / nanoseconds));
  return 1;
}

static int sleep_milliseconds(lua_State *lua) {
  (void)poll(NULL, 0, checked_int(lua, 1));
  return 0;
}

static int working_directory(lua_State *lua) {
  char path[PATH_MAX];
  if (!getcwd(path, sizeof(path))) {
    return system_error(lua);
  }
  lua_pushstring(lua, path);
  return 1;
}

static int make_directory(lua_State *lua) {
  const char *path = luaL_checkstring(lua, 1);
  const int result = mkdir(path, S_IRWXU);
  return result == 0 || errno == EEXIST ? 0 : system_error(lua);
}

static int temporary_directory(lua_State *lua) {
  const char *base = luaL_checkstring(lua, 1);
  const char suffix[] = "/suite.XXXXXX";
  const size_t length = strlen(base);
  const size_t size = length + sizeof(suffix);
  char *path = malloc(size);
  if (!path) {
    return system_error(lua);
  }
  memcpy(path, base, length);
  memcpy(path + length, suffix, sizeof(suffix));
  const int descriptor = mkstemp(path);
  if (descriptor < 0) {
    free(path);
    return system_error(lua);
  }
  (void)close(descriptor);
  if (unlink(path) != 0 || mkdir(path, S_IRWXU) != 0) {
    free(path);
    return system_error(lua);
  }
  lua_pushstring(lua, path);
  free(path);
  return 1;
}

static int list_directory(lua_State *lua) {
  DIR *stream = opendir(luaL_checkstring(lua, 1));
  if (!stream) {
    return system_error(lua);
  }
  lua_newtable(lua);
  lua_Integer index = 1;
  const struct dirent *entry = NULL;
  while ((entry = readdir(stream))) {
    if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
      lua_pushstring(lua, entry->d_name);
      lua_rawseti(lua, -2, index++);
    }
  }
  (void)closedir(stream);
  return 1;
}

static int stat_path(lua_State *lua) {
  struct stat info = {0};
  const char *path = luaL_checkstring(lua, 1);
  const int result =
      lua_toboolean(lua, 2) ? stat(path, &info) : lstat(path, &info);
  if (result != 0) {
    lua_pushnil(lua);
    return 1;
  }
  lua_createtable(lua, 0, 4);
  lua_pushboolean(lua, S_ISDIR(info.st_mode));
  lua_setfield(lua, -2, "directory");
  lua_pushinteger(lua, (lua_Integer)info.st_ino);
  lua_setfield(lua, -2, "inode");
  lua_pushinteger(lua, (lua_Integer)info.st_mtime);
  lua_setfield(lua, -2, "mtime");
  lua_pushinteger(lua, (lua_Integer)info.st_size);
  lua_setfield(lua, -2, "size");
  return 1;
}

static int set_times(lua_State *lua) {
  const time_t time = (time_t)luaL_checkinteger(lua, 2);
  const struct utimbuf both = {.actime = time, .modtime = time};
  return utime(luaL_checkstring(lua, 1), &both) == 0 ? 0 : system_error(lua);
}

static int link_path(lua_State *lua) {
  const char *target = luaL_checkstring(lua, 1);
  const char *path = luaL_checkstring(lua, 2);
  return symlink(target, path) == 0 ? 0 : system_error(lua);
}

static void register_process_library(lua_State *lua) {
  static const luaL_Reg functions[] = {
      {"spawn", spawn},
      {"wait", wait_child},
      {"kill", signal_child},
      {"open", open_descriptor},
      {"close", close_descriptor},
      {"write", write_descriptor},
      {"read_terminal", read_terminal},
      {"openpty", new_terminal},
      {"terminal_size", terminal_size},
      {"terminal_attributes", terminal_attributes},
      {"monotonic", monotonic},
      {"sleep", sleep_milliseconds},
      {"cwd", working_directory},
      {"mkdir", make_directory},
      {"mkdtemp", temporary_directory},
      {"list", list_directory},
      {"stat", stat_path},
      {"utime", set_times},
      {"symlink", link_path},
      {NULL, NULL},
  };
  luaL_newlib(lua, functions);
  lua_pushinteger(lua, SIGINT);
  lua_setfield(lua, -2, "SIGINT");
  lua_pushinteger(lua, SIGTERM);
  lua_setfield(lua, -2, "SIGTERM");
  lua_pushinteger(lua, SIGKILL);
  lua_setfield(lua, -2, "SIGKILL");
  lua_pushinteger(lua, SIGWINCH);
  lua_setfield(lua, -2, "SIGWINCH");
  lua_setglobal(lua, "process");
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    (void)fputs("Expected a Lua test script.\n", stderr);
    return EXIT_FAILURE;
  }
  lua_State *lua = luaL_newstate();
  if (!lua) {
    return EXIT_FAILURE;
  }
  luaL_openlibs(lua);
  register_process_library(lua);
  lua_createtable(lua, argc - 2, 0);
  lua_pushstring(lua, argv[0]);
  lua_rawseti(lua, -2, -1);
  for (int index = 1; index < argc; ++index) {
    lua_pushstring(lua, argv[index]);
    lua_rawseti(lua, -2, index - 1);
  }
  lua_setglobal(lua, "arg");
  int status = luaL_loadfile(lua, argv[1]);
  if (status == LUA_OK) {
    status = lua_pcall(lua, 0, 0, 0);
  }
  if (status != LUA_OK) {
    const char *error = lua_tostring(lua, -1);
    (void)fprintf(stderr, "%s\n", error ? error : "Lua test failed");
  }
  lua_close(lua);
  return status == LUA_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
