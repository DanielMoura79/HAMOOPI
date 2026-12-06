#ifndef HAMOOPI_ROM_ROSTER_H
#define HAMOOPI_ROM_ROSTER_H

#include "roster.h"
#include "../../core/combat/match_settings.h"
#include "rom_catalog.h"

extern const char *const console_fighter_names[CONSOLE_FIGHTER_COUNT];
extern const char *const console_stage_names[CONSOLE_STAGE_COUNT];
extern const FightArena console_stage_arenas[CONSOLE_STAGE_COUNT];
extern const MatchSettings console_match_defaults;

FightU8 console_fighter_kind(FightU8 slot);
void console_fighter_moveset(FightU8 slot, FightMoveset *moveset);

#endif
