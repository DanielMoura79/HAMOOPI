#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "lua_config.h"

#include <lauxlib.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

static void instruction_limit(lua_State *lua, lua_Debug *debug) {
    (void)debug;
    luaL_error(lua, "configuration instruction limit exceeded");
}

static int valid_table(lua_State *lua, int index, int sections) {
    index = lua_absindex(lua, index);
    if (!lua_istable(lua, index)) {
        return 0;
    }
    lua_pushnil(lua);
    while (lua_next(lua, index)) {
        int kind = lua_type(lua, -1);
        const char *key = lua_type(lua, -2) == LUA_TSTRING ? lua_tostring(lua, -2) : NULL;
        if (!key || strlen(key) != lua_rawlen(lua, -2) ||
            (sections ? !valid_table(lua, -1, 0) :
             kind != LUA_TSTRING && kind != LUA_TNUMBER && kind != LUA_TBOOLEAN) ||
            (kind == LUA_TNUMBER && !isfinite(lua_tonumber(lua, -1)))) {
            lua_settop(lua, index);
            return 0;
        }
        lua_pop(lua, 1);
    }
    return 1;
}

static lua_State *open_table(const char *path, int create, int sections_only) {
    lua_State *lua = luaL_newstate();
    if (!lua) {
        return NULL;
    }
    int status = luaL_loadfilex(lua, path, "t");
    if (status != LUA_OK) {
        int missing = status == LUA_ERRFILE && errno == ENOENT;
        if (missing && create) {
            lua_pop(lua, 1);
            lua_newtable(lua);
            return lua;
        }
        if (!missing) {
            fprintf(stderr, "%s\n", lua_tostring(lua, -1));
        }
        lua_close(lua);
        return NULL;
    }
    lua_newtable(lua);
    lua_setupvalue(lua, -2, 1);
    lua_sethook(lua, instruction_limit, LUA_MASKCOUNT, 2000000);
    if (lua_pcall(lua, 0, 1, 0) != LUA_OK || !lua_istable(lua, 1) ||
        (sections_only && !valid_table(lua, 1, 1))) {
        const char *error = lua_tostring(lua, -1);
        fprintf(stderr, "%s: %s\n", path, error ? error : "expected a table of configuration sections");
        lua_close(lua);
        return NULL;
    }
    lua_sethook(lua, NULL, 0, 0);
    return lua;
}

lua_State *lua_config_open(const char *path, int create) {
    return open_table(path, create, 1);
}

lua_State *lua_config_open_table(const char *path) {
    return open_table(path, 0, 0);
}

static int same_name(const char *a, const char *b) {
    while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
        a++;
        b++;
    }
    return *a == *b;
}

/* Leaves the existing key on the stack, or the requested spelling for a new key. */
static void push_key(lua_State *lua, int table, const char *name) {
    table = lua_absindex(lua, table);
    lua_getfield(lua, table, name);
    int found = !lua_isnil(lua, -1);
    lua_pop(lua, 1);
    if (!found) {
        lua_pushnil(lua);
        while (lua_next(lua, table)) {
            lua_pop(lua, 1);
            if (same_name(lua_tostring(lua, -1), name)) {
                return;
            }
        }
    }
    lua_pushstring(lua, name);
}

int lua_config_get(lua_State *lua, const char *section, const char *key, char *value, size_t size) {
    if (!lua) {
        return 0;
    }
    push_key(lua, 1, section);
    lua_rawget(lua, 1);
    const char *text = NULL;
    if (lua_istable(lua, -1)) {
        push_key(lua, -1, key);
        lua_rawget(lua, -2);
        text = lua_isboolean(lua, -1) ? (lua_toboolean(lua, -1) ? "1" : "0") : lua_tostring(lua, -1);
        if (text) {
            snprintf(value, size, "%s", text);
        }
    }
    lua_settop(lua, 1);
    return text != NULL;
}

int lua_config_get_int(lua_State *lua, const char *section, const char *key, int fallback) {
    char value[64];
    if (!lua_config_get(lua, section, key, value, sizeof(value)) || !value[0]) {
        return fallback;
    }
    long parsed = strtol(value, NULL, value[1] == 'x' || value[1] == 'X' ? 16 : 10);
    return parsed > INT_MAX ? INT_MAX : parsed < INT_MIN ? INT_MIN : (int)parsed;
}

static void set_value(lua_State *lua, const char *section, const char *key) {
    push_key(lua, 1, section);
    lua_pushvalue(lua, -1);
    lua_rawget(lua, 1);
    if (lua_isnil(lua, -1)) {
        lua_pop(lua, 1);
        lua_newtable(lua);
        lua_pushvalue(lua, -2);
        lua_pushvalue(lua, -2);
        lua_rawset(lua, 1);
    }
    push_key(lua, -1, key);
    lua_pushvalue(lua, 2);
    lua_rawset(lua, -3);
    lua_settop(lua, 1);
}

void lua_config_set_int(lua_State *lua, const char *section, const char *key, int value) {
    lua_pushinteger(lua, value);
    set_value(lua, section, key);
}

void lua_config_set_string(lua_State *lua, const char *section, const char *key, const char *value) {
    lua_pushstring(lua, value);
    set_value(lua, section, key);
}

static void quote(FILE *file, const char *value, size_t length) {
    fputc('"', file);
    for (size_t i = 0; i < length; i++) {
        unsigned char c = value[i];
        if (c == '"' || c == '\\') {
            fputc('\\', file);
        }
        if (c < 32 || c == 127) {
            fprintf(file, "\\%03u", c);
        } else {
            fputc(c, file);
        }
    }
    fputc('"', file);
}

static int compare_keys(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static int write_table(FILE *file, lua_State *lua, int index, int depth) {
    index = lua_absindex(lua, index);
    size_t count = 0;
    lua_pushnil(lua);
    while (lua_next(lua, index)) {
        count++;
        lua_pop(lua, 1);
    }
    const char **keys = malloc((count ? count : 1) * sizeof(*keys));
    if (!keys) {
        return 0;
    }
    size_t i = 0;
    lua_pushnil(lua);
    while (lua_next(lua, index)) {
        keys[i++] = lua_tostring(lua, -2);
        lua_pop(lua, 1);
    }
    qsort(keys, count, sizeof(*keys), compare_keys);
    fputs("{\n", file);
    int ok = 1;
    for (i = 0; i < count && ok; i++) {
        fprintf(file, "%*s[", (depth + 1) * 4, "");
        quote(file, keys[i], strlen(keys[i]));
        fputs("] = ", file);
        lua_getfield(lua, index, keys[i]);
        if (lua_istable(lua, -1)) {
            ok = write_table(file, lua, -1, depth + 1);
        } else if (lua_type(lua, -1) == LUA_TSTRING) {
            size_t length;
            const char *text = lua_tolstring(lua, -1, &length);
            quote(file, text, length);
        } else if (lua_isboolean(lua, -1)) {
            fputs(lua_toboolean(lua, -1) ? "true" : "false", file);
        } else {
            fputs(lua_tostring(lua, -1), file);
        }
        lua_pop(lua, 1);
        fputs(",\n", file);
    }
    fprintf(file, "%*s}", depth * 4, "");
    free(keys);
    return ok && !ferror(file);
}

int lua_config_save(lua_State *lua, const char *path) {
    static const char suffix[] = ".hamoopi.XXXXXX";
    size_t length = strlen(path) + sizeof(suffix);
    char *temp = malloc(length);
    if (!temp) {
        return 0;
    }
    snprintf(temp, length, "%s%s", path, suffix);
#ifdef _WIN32
    FILE *file = _mktemp_s(temp, length) == 0 ? fopen(temp, "wbx") : NULL;
#else
    int fd = mkstemp(temp);
    FILE *file = fd < 0 ? NULL : fdopen(fd, "wb");
    if (fd >= 0 && !file) {
        close(fd);
        remove(temp);
    }
#endif
    if (!file) {
        free(temp);
        return 0;
    }
    fputs("return ", file);
    int ok = write_table(file, lua, 1, 0);
    fputc('\n', file);
    if (fclose(file) != 0) {
        ok = 0;
    }
#ifdef _WIN32
    ok = ok && MoveFileExA(temp, path, MOVEFILE_REPLACE_EXISTING);
#else
    struct stat existing;
    if (ok && stat(path, &existing) == 0) {
        ok = chmod(temp, existing.st_mode & 0777) == 0;
    }
    ok = ok && rename(temp, path) == 0;
#endif
    if (!ok) {
        remove(temp);
    }
    free(temp);
    return ok;
}
