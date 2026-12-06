#ifndef HAMOOPI_IMPACT_ANIMATION_H
#define HAMOOPI_IMPACT_ANIMATION_H

#include "../core/combat/fight_types.h"

enum { IMPACT_SLOTS = 2 };

typedef struct {
    FightS16 x;
    FightS16 y;
    FightU8 tier;
    FightU8 frame;
    FightU8 timer;
    FightU8 active;
    FightU8 fresh;
} ImpactAnimation;

void impact_clear(ImpactAnimation *slots);
void impact_spawn(ImpactAnimation *slots, FightS16 x, FightS16 y, FightU16 tier);
void impact_tick(ImpactAnimation *impact);

#endif
