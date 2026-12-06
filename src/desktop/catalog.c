#include "catalog.h"

#include <SDL3/SDL.h>
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <string.h>

#include "../backend/sdl/platform.h"
#include "../config/match_catalog.h"
#include "constants.h"

typedef struct {
    char folder[25];
    char name[50];
} CatalogEntry;

static CatalogEntry characters[MAX_CHARACTERS];
static CatalogEntry stages[MAX_STAGES];
static MatchSettings defaults;
static int loaded;

static int load_script(lua_State *lua, const char *path, int data_only) {
    size_t length;
    void *script = platform_load_asset_file(path, &length);
    if (!script) {
        lua_pushfstring(lua, "%s: %s", path, SDL_GetError());
        return 0;
    }
    int status = luaL_loadbufferx(lua, script, length, path, "t");
    SDL_free(script);
    if (status != LUA_OK) {
        return 0;
    }
    if (data_only) {
        lua_newtable(lua);
        lua_setupvalue(lua, -2, 1);
    }
    return lua_pcall(lua, 0, 1, 0) == LUA_OK;
}

static void read_entries(lua_State *lua, const char *field, CatalogEntry *entries) {
    lua_getfield(lua, -1, field);
    for (int i = 0; i < (int)lua_rawlen(lua, -1); i++) {
        lua_rawgeti(lua, -1, i + 1);
        lua_getfield(lua, -1, "folder");
        strcpy(entries[i].folder, lua_tostring(lua, -1));
        lua_pop(lua, 1);
        lua_getfield(lua, -1, "name");
        strcpy(entries[i].name, lua_tostring(lua, -1));
        lua_pop(lua, 2);
    }
    lua_pop(lua, 1);
}

static void catalog_instruction_limit(lua_State *lua, lua_Debug *debug) {
    (void)debug;
    luaL_error(lua, "catalog instruction limit exceeded");
}

int desktop_catalog_load(void) {
    if (loaded) {
        return 1;
    }
    lua_State *lua = luaL_newstate();
    if (!lua) {
        return 0;
    }
    luaL_requiref(lua, LUA_GNAME, luaopen_base, 1);
    luaL_requiref(lua, LUA_STRLIBNAME, luaopen_string, 1);
    luaL_requiref(lua, LUA_MATHLIBNAME, luaopen_math, 1);
    lua_settop(lua, 0);
    lua_sethook(lua, catalog_instruction_limit, LUA_MASKCOUNT, 1000000);
    int ok = load_script(lua, "data/catalog_schema.lua", 0) &&
             load_script(lua, "data/catalog.lua", 1);
    if (ok) {
        lua_pushboolean(lua, 0);
        ok = lua_pcall(lua, 2, 1, 0) == LUA_OK;
    }
    if (!ok) {
        const char *error = lua_tostring(lua, -1);
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Lua catalog: %s", error ? error : "unknown error");
        lua_close(lua);
        return 0;
    }

    read_entries(lua, "characters", characters);
    read_entries(lua, "stages", stages);
    ok = lua_catalog_match_defaults(lua, &defaults);
    lua_close(lua);
    loaded = ok;
    return ok;
}

const char *desktop_catalog_folder(int stage, int slot) {
    return stage ? stages[slot - 1].folder : characters[slot - 1].folder;
}

const char *desktop_catalog_name(int stage, const char *folder) {
    const CatalogEntry *entries = stage ? stages : characters;
    int count = stage ? MAX_STAGES : MAX_CHARACTERS;
    for (int i = 0; loaded && i < count && entries[i].folder[0]; i++) {
        if (strcmp(folder, entries[i].folder) == 0) {
            return entries[i].name;
        }
    }
    return NULL;
}

FightArena desktop_stage_arena(const char *folder, int width, int height) {
    width = SDL_clamp(width, 160, 32767);
    int floor_limit = SDL_clamp(height - 1, 0, 3000);
    int left_edge = FIGHT_STAGE_MARGIN;
    int right_edge = width - FIGHT_STAGE_MARGIN;
    FightArena arena = {width, SDL_clamp(height - 20, 0, floor_limit), left_edge, right_edge,
                        {SDL_max(width / 2 - 80, left_edge), SDL_min(width / 2 + 80, right_edge)}};
    if (!folder[0]) {
        return arena;
    }

    char path[80];
    SDL_snprintf(path, sizeof(path), "data/backgrounds/%s/config.lua", folder);
    platform_set_config_file(path);
    int floor = platform_get_config_int("ARENA", "floor_y", arena.floor_y);
    int left = platform_get_config_int("ARENA", "left_x", arena.left_x);
    int right = platform_get_config_int("ARENA", "right_x", arena.right_x);
    int p1 = platform_get_config_int("ARENA", "p1_x", arena.spawn_x[0]);
    int p2 = platform_get_config_int("ARENA", "p2_x", arena.spawn_x[1]);
    if (floor < 0 || floor > floor_limit || left < 0 || left >= right || right > width ||
        p1 < left || p1 >= p2 || p2 > right) {
        SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s: invalid ARENA bounds, floor or spawn positions", path);
        return arena;
    }
    return (FightArena){width, floor, left, right, {p1, p2}};
}

const MatchSettings *desktop_catalog_match_defaults(void) {
    return loaded ? &defaults : &match_settings_defaults;
}
