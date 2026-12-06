#include "match_catalog.h"

static int read_setting(lua_State *lua, MatchSettings *settings, MatchSetting field) {
    lua_Integer value = lua_tointeger(lua, -1);
    int ok = lua_isinteger(lua, -1) && value >= 0 && value <= 1000 &&
             match_setting_clamp(field, (int)value) == value;
    lua_pop(lua, 1);
    if (ok) {
        settings->values[field] = (int)value;
    }
    return ok;
}

static int read_gauge(lua_State *lua, MatchSettings *settings, const char *key,
                      MatchSetting first, MatchSetting second) {
    int ok = 0;
    lua_getfield(lua, -1, key);
    if (lua_istable(lua, -1)) {
        lua_rawgeti(lua, -1, 1);
        ok = read_setting(lua, settings, first);
        lua_rawgeti(lua, -1, 2);
        ok = read_setting(lua, settings, second) && ok;
    }
    lua_pop(lua, 1);
    return ok;
}

int lua_catalog_match_defaults(lua_State *lua, MatchSettings *settings) {
    MatchSettings loaded;
    int ok = 0;
    lua_getfield(lua, -1, "match");
    if (lua_istable(lua, -1)) {
        lua_getfield(lua, -1, "rounds");
        ok = read_setting(lua, &loaded, SETTING_ROUNDS);
        lua_getfield(lua, -1, "time");
        ok = read_setting(lua, &loaded, SETTING_TIME) && ok;
        ok = read_gauge(lua, &loaded, "health", SETTING_P1_ENERGY, SETTING_P2_ENERGY) && ok;
        ok = read_gauge(lua, &loaded, "special", SETTING_P1_SPECIAL, SETTING_P2_SPECIAL) && ok;
    }
    lua_pop(lua, 1);
    if (ok) {
        *settings = loaded;
    }
    return ok;
}
