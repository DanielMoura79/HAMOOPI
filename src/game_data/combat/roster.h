#ifndef HAMOOPI_CONSOLE_ROSTER_H
#define HAMOOPI_CONSOLE_ROSTER_H

#include "../../core/combat/moveset.h"

extern const FightMoveset ryu_moveset;
extern const FightMoveset tpl_moveset;

const FightMoveset *console_moveset(FightU8 kind);

#endif
