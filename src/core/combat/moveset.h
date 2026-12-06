#ifndef HAMOOPI_COMBAT_MOVESET_H
#define HAMOOPI_COMBAT_MOVESET_H

#include "fight_events.h"

typedef struct {
    FightU16 state;
    FightU8 frames;
    FightS16 hspeed;
    FightS16 vspeed_tenth;
    FightU16 gravity_tenth;
    const FightU8 *time;
} FightMove;

typedef struct {
    FightU16 state;
    FightU8 frame;
    FightU8 hit_on;
    FightU8 hurt_on;
    FightS16 hx1;
    FightS16 hy1;
    FightS16 hx2;
    FightS16 hy2;
    FightS16 ux1;
    FightS16 uy1;
    FightS16 ux2;
    FightS16 uy2;
} FightBox;

typedef struct FightMoveset {
    const FightMove *moves;
    FightU16 move_count;
    const FightBox *boxes;
    FightU16 box_count;
    const struct FightMoveset *projectiles;
    FightS16 fireball_offset_x;
    FightS16 fireball_offset_y;
    FightU8 fireball_tier_timing;
    FightSound uppercut_sound;
} FightMoveset;

#endif
