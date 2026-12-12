/* SPDX-License-Identifier: Unlicense */

#include "error.h"
#include "support.h"
#include "system_report.h"

#ifdef ENABLE_LUA
#  include <lauxlib.h>
#  include <lua.h>
#  include <lualib.h>
#  include <stdbool.h>
#  include <stdlib.h>
#  include <string.h>

/* Lua fixes the allocator callback signature. */
/* NOLINTNEXTLINE(bugprone-easily-swappable-parameters) */
static void *lua_allocate(void *data, void *block, size_t old, size_t size) {
  enum { MEMORY_LIMIT = 1024 * 1024 };
  size_t *used = data;
  const size_t remaining = *used - (block ? old : 0U);
  if (size == 0) {
    free(block);
    *used = remaining;
    return NULL;
  }
  if (size > MEMORY_LIMIT - remaining) {
    return NULL;
  }
  void *allocated = realloc(block, size);
  if (allocated) {
    *used = remaining + size;
  }
  return allocated;
}

static void format_limit(lua_State *state, lua_Debug *debug) {
  (void)debug;
  (void)luaL_error(state, "instruction limit exceeded");
}

static void initialize_format_libraries(lua_State *state) {
  const char *const unavailable[] = {
      "dofile", "loadfile", "load", "print", "warn", "pcall", "xpcall"};
  luaL_requiref(state, "_G", luaopen_base, 1);
  luaL_requiref(state, LUA_STRLIBNAME, luaopen_string, 1);
  luaL_requiref(state, LUA_TABLIBNAME, luaopen_table, 1);
  luaL_requiref(state, LUA_MATHLIBNAME, luaopen_math, 1);
  lua_pop(state, 4);
  for (size_t index = 0; index < sizeof(unavailable) / sizeof(unavailable[0]);
       ++index) {
    lua_pushnil(state);
    lua_setglobal(state, unavailable[index]);
  }
}

static void set_format_fields(lua_State *state, const TextRow *row) {
  lua_pushstring(state, row->module);
  lua_setglobal(state, "module");
  lua_pushstring(state, row->label);
  lua_setglobal(state, "label");
  lua_pushstring(state, row->value);
  lua_setglobal(state, "value");
}

static bool read_format_result(lua_State *state, StringBuffer *formatted) {
  if (lua_isnil(state, -1)) {
    return true;
  }
  enum { MAX_FORMATTED_ROW = 4096 };
  size_t length = 0;
  const char *text = lua_type(state, -1) == LUA_TSTRING
                         ? lua_tolstring(state, -1, &length)
                         : NULL;
  if (!text || length > MAX_FORMATTED_ROW || memchr(text, '\0', length)) {
    string_append(formatted, "expected a string of at most 4096 bytes or nil");
    return false;
  }
  string_append_len(formatted, text, length);
  return true;
}
#endif /* ENABLE_LUA */

AppResult apply_lua_format(const char *script,
                           const TextRow *row,
                           StringBuffer *formatted) {
#ifdef ENABLE_LUA
  enum { FORMAT_INSTRUCTION_LIMIT = 100000 };
  size_t used = 0;
  lua_State *state = lua_newstate(lua_allocate, &used);
  if (!state) {
    string_append(formatted, "could not initialize Lua");
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  initialize_format_libraries(state);
  set_format_fields(state, row);
  lua_sethook(state, format_limit, LUA_MASKCOUNT, FORMAT_INSTRUCTION_LIMIT);
  const int loaded =
      luaL_loadbufferx(state, script, strlen(script), "text format", "t");
  bool success = false;
  if (loaded != LUA_OK || lua_pcall(state, 0, 1, 0) != LUA_OK) {
    const char *reason = lua_tostring(state, -1);
    string_append(formatted, reason ? reason : "the script raised an error");
  } else {
    success = read_format_result(state, formatted);
  }
  lua_close(state);
  return success ? APP_SUCCESS : APP_ERROR_INVALID_ARGUMENT;
#else
  (void)script;
  (void)row;
  string_append(formatted, "Lua support requires building with LUA_PKG");
  return APP_ERROR_INVALID_ARGUMENT;
#endif /* ENABLE_LUA */
}
