#ifndef HAMOOPI_COMBAT_MOVESET_H
#define HAMOOPI_COMBAT_MOVESET_H

#include "fight_events.h"
#include "chbox.h"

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

enum {
    MOVE_SET_HSPEED = 1, MOVE_SET_VSPEED = 2, MOVE_SET_GRAVITY = 4,
    MOVE_SET_VISIBLE = 8, MOVE_SET_HIT_TYPE = 16, MOVE_SET_HIT_STACK = 32
};

typedef struct {
    int flags;
    int hspeed, vspeed_tenth, gravity_tenth;
    int dx, dy_tenth;
    int energy, special, next_state;
    int visible, fall, single;
    const ChBox *hits, *hurts;
} FightFrameSettings;

typedef struct {
    const FightFrameSettings *frames;
    const FightU8 *variant_time[3];
    int damage, variant_damage[3], hit_pause;
    int energy, special, next_state;
    int visible, fall, single;
} FightMoveSettings;

typedef struct {
    const int *steps;
    int count;
    int state;
} FightCommand;

typedef struct {
    const FightMoveSettings *moves;
    const FightCommand *commands;
    int command_count, hit_boxes, hurt_boxes;
    int projectile_release, projectile_speed, projectile_vspeed;
} FightProfile;

typedef struct {
    FightU16 state;
    FightMoveSettings settings;
} FightSpecialMove;

typedef struct {
    const FightSpecialMove *moves;
    const FightCommand *commands;
    FightU8 move_count, command_count, projectile_release;
    FightS16 projectile_speed, projectile_vspeed;
} FightSpecialRules;

typedef struct {
    FightU16 state, damage, hit_pause;
} FightNormalHit;

typedef struct {
    const FightNormalHit *hits;
    FightU16 count;
} FightNormalHits;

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
    const FightProfile *profile;
    const FightSpecialRules *specials;
    const FightNormalHits *normal_hits;
} FightMoveset;

#endif
