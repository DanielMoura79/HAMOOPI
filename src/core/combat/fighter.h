#ifndef FIGHTER_H
#define FIGHTER_H

#include "fight_types.h"
#include "fight_limits.h"
#include "fight_motion.h"
#include "moveset.h"

typedef struct Fighter {
    FightU8 player;
    const FightMoveset *moveset;
    const FightMove *move;
    FightU16 state;
    FightU16 frame;
    FightU16 timer;
    FightU16 previous;
    FightU16 hitpause;
    /* Set on the fighter who was hit. The pause also sits on the attacker. */
    FightU8 hit_received;
    FightS16 x;
    FightS16 y_tenth;
    FightS16 hspeed;
    FightS16 v_tenth;
    FightS16 energy;
    FightS16 red_energy;
    FightS16 red_sleep;
    FightS16 special;
    FightU16 gravity;
    FightU8 attack_live;
    FightU8 knock_armed;
    FightS8 lado;
    FightS16 knock_hspeed;
    /* Newest input is slot 1. Ages are the frames since the previous slot. */
    FightS16 dir_slot[17];
    FightS16 bt_slot[17];
    FightU16 age_slot[17];
    FightU16 since_slot;
    FightU8 ball_on;
    FightS16 ball_x;
    FightS16 ball_y;
    FightS16 ball_hspeed;
    FightS8 ball_lado;
    FightU16 ball_frame;
    FightU16 ball_timer;
    FightU16 ball_tier;
    FightU8 special_tier;
    const FightBox *pose;
    FightS16 stage_width, floor_tenth, max_gap;
    FightU16 held_input;
    FightU8 visible, fall_on_hit, single_hit;
    FightS16 left_edge, right_edge;
} Fighter;

void fighter_init(Fighter *fighter, FightU8 player, const FightMoveset *moveset, FightS16 x, FightS8 lado);
void fighter_init_on_stage(Fighter *fighter, FightU8 player, const FightMoveset *moveset, FightS16 x,
                          FightS8 lado, const FightArena *arena, FightS16 max_gap);
const FightMove *fighter_find_move(const FightMoveset *moveset, FightU16 id);
const FightMove *fighter_move(const FightMoveset *moveset, FightU16 id);
const FightMoveSettings *fighter_move_settings(const Fighter *fighter);
const FightMoveSettings *fighter_state_settings(const Fighter *fighter, FightU16 state);
const FightFrameSettings *fighter_frame_settings(const Fighter *fighter, FightU16 state, FightU16 frame);
const FightBox *fighter_box(const Fighter *fighter, FightU16 state, FightU8 frame);
const FightBox *fighter_projectile_box(const Fighter *fighter);
FightU16 fighter_frame_duration(const Fighter *fighter, FightU16 frame);
void fighter_adjust_gauges(Fighter *fighter, int energy, int special);
void fighter_update(Fighter *fighter, FightU16 joy, FightS16 mid, FightS16 other_x, FightU16 other_state, FightS16 other_energy, int round_over);
void fighter_step_pair(Fighter *a, Fighter *b, FightU16 input_a, FightU16 input_b, int round_over);
/* Zoom is off. play.c cancels the step once the fighters are more than 250 apart. */
void fighter_limit_gap(Fighter *fighter, FightS16 other_x);
/* 0 is not an attack. 1, 2 and 3 are light, medium and strong. */
FightU16 fighter_attack_tier(FightU16 state);
void fighter_hurt(Fighter *fighter, FightU16 tier, FightU16 attacker_state);
void fighter_fall(Fighter *fighter);
int fighter_try_guard(Fighter *fighter, FightU16 attack_state);
void fighter_ko(Fighter *fighter);
void fighter_separate(Fighter *p1, Fighter *p2);

#endif
