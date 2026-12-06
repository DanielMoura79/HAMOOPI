#include "rom_roster.h"
#include "rom_normal_hits.h"
#include "../../core/combat/fight_limits.h"

#define FIGHTER_NAME(name, kind, mini, portrait, hud) name,
const char *const console_fighter_names[CONSOLE_FIGHTER_COUNT] = { CATALOG_FIGHTERS(FIGHTER_NAME) };
#undef FIGHTER_NAME

#define STAGE_NAME(name, art, x, y, snes_x, snes_y) name,
const char *const console_stage_names[CONSOLE_STAGE_COUNT] = { CATALOG_STAGES(STAGE_NAME) };
#undef STAGE_NAME

#define STAGE_ARENA(floor, left, right, p1, p2) { STAGE_W, floor, left, right, {p1, p2} },
const FightArena console_stage_arenas[CONSOLE_STAGE_COUNT] = { CATALOG_STAGE_ARENAS(STAGE_ARENA) };
#undef STAGE_ARENA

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

void console_fighter_moveset(FightU8 slot, FightMoveset *moveset) {
    *moveset = *console_moveset(console_fighter_kind(slot));
    moveset->normal_hits = &catalog_normal_hits[slot];
}
