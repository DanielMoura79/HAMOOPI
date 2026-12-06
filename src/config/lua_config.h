#ifndef HAMOOPI_LUA_CONFIG_H
#define HAMOOPI_LUA_CONFIG_H

#include <lua.h>
#include <stddef.h>

/* A successful open leaves the configuration table at stack index 1. */
lua_State *lua_config_open(const char *path, int create);
lua_State *lua_config_open_table(const char *path);
int lua_config_get(lua_State *lua, const char *section, const char *key, char *value, size_t size);
int lua_config_get_int(lua_State *lua, const char *section, const char *key, int fallback);
void lua_config_set_int(lua_State *lua, const char *section, const char *key, int value);
void lua_config_set_string(lua_State *lua, const char *section, const char *key, const char *value);
int lua_config_save(lua_State *lua, const char *path);

#endif
