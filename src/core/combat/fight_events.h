#ifndef HAMOOPI_FIGHT_EVENTS_H
#define HAMOOPI_FIGHT_EVENTS_H

#include "fight_types.h"

typedef enum {
    FIGHT_SOUND_PUNCH,
    FIGHT_SOUND_ATTACK2,
    FIGHT_SOUND_ATTACK3,
    FIGHT_SOUND_HIT1,
    FIGHT_SOUND_HIT2,
    FIGHT_SOUND_HIT3,
    FIGHT_SOUND_HADOU,
    FIGHT_SOUND_SHORYU,
    FIGHT_SOUND_TATSU,
    FIGHT_SOUND_TPL_SHORYU,
    FIGHT_SOUND_COUNT
} FightSound;

/* The host consumes these events in simulation order. Player indices are 0 and 1. */
void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact);
void fight_emit_impact(FightS16 x, FightS16 y, FightU16 tier);

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded);

#endif
