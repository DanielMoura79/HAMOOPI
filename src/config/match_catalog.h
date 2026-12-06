#ifndef HAMOOPI_MATCH_CATALOG_H
#define HAMOOPI_MATCH_CATALOG_H

#include "../core/combat/match_settings.h"
#include <lua.h>

/* Read the match defaults from a catalog table at the top of the stack. */
int lua_catalog_match_defaults(lua_State *lua, MatchSettings *settings);

#endif
