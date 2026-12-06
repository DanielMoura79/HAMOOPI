#ifndef HAMOOPI_CONSOLE_ROSTER_H
#define HAMOOPI_CONSOLE_ROSTER_H

#include "../../core/combat/moveset.h"

extern const FightMoveset ryu_moveset;
extern const FightMoveset tpl_moveset;

enum { CONSOLE_FIGHTER_COUNT = 3, CONSOLE_STAGE_COUNT = 3 };
extern const char *const console_fighter_names[CONSOLE_FIGHTER_COUNT];
extern const char *const console_stage_names[CONSOLE_STAGE_COUNT];

FightU8 console_fighter_kind(FightU8 slot);
const FightMoveset *console_moveset(FightU8 kind);

#endif
