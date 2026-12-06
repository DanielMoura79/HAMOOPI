#include "rom_roster.h"

#define FIGHTER_NAME(name, kind, mini, portrait, hud) name,
const char *const console_fighter_names[CONSOLE_FIGHTER_COUNT] = { CATALOG_FIGHTERS(FIGHTER_NAME) };
#undef FIGHTER_NAME

#define STAGE_NAME(name, art, x, y, snes_x, snes_y) name,
const char *const console_stage_names[CONSOLE_STAGE_COUNT] = { CATALOG_STAGES(STAGE_NAME) };
#undef STAGE_NAME

const MatchSettings console_match_defaults = {{ CATALOG_MATCH_VALUES }};

FightU8 console_fighter_kind(FightU8 slot) {
#define FIGHTER_KIND(name, kind, mini, portrait, hud) kind,
    static const FightU8 kinds[CONSOLE_FIGHTER_COUNT] = { CATALOG_FIGHTERS(FIGHTER_KIND) };
#undef FIGHTER_KIND
    return kinds[slot];
}

const FightMoveset *console_moveset(FightU8 kind) {
    return kind == 0 ? &tpl_moveset : &ryu_moveset;
}
