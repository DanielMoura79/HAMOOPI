#ifndef FIGHTER_H
#define FIGHTER_H

#include <genesis.h>

#ifndef SCREEN_W
#define SCREEN_W 320
#endif
#define STAGE_W 512

#include "ryu_moves.h"
#include "ryu_boxes.h"

typedef struct Fighter {
    Sprite *sprite;
    Sprite *shadow;
    /* 0 is CharTemplate. 1 is the packed RyuSSF2T moveset. */
    u8 kind;
    const RyuMove *move;
    u16 state;
    u16 frame;
    u16 timer;
    u16 previous;
    u16 hitpause;
    /* Set on the fighter who was hit. The pause also sits on the attacker. */
    u8 shaking;
    s16 x;
    s16 y_tenth;
    s16 hspeed;
    s16 v_tenth;
    /* Desktop ConstanteY, in tenths. The shadow rises by this / 60. */
    s16 constante_tenth;
    s16 energy;
    s16 red_energy;
    s16 red_sleep;
    s16 special;
    u16 gravity;
    u8 attack_live;
    u8 knock_armed;
    s8 lado;
    s16 knock_hspeed;
    SoundPCMChannel channel;
    /* Newest input is slot 1. Ages are the frames since the previous slot. */
    s16 dir_slot[17];
    s16 bt_slot[17];
    u16 age_slot[17];
    u16 since_slot;
    Sprite *ball;
    u8 ball_on;
    s16 ball_x;
    s16 ball_y;
    s16 ball_hspeed;
    s8 ball_lado;
    u16 ball_frame;
    u16 ball_timer;
    u16 ball_tier;
    u8 special_tier;
    u16 shadow_state;
    u16 shadow_frame;
    const RyuBox *pose;
} Fighter;

void fighter_init(Fighter *fighter, Sprite *sprite, Sprite *ball, Sprite *shadow, s16 x, s8 lado, SoundPCMChannel channel);
const RyuMove *fighter_move(u8 kind, u16 id);
const RyuBox *fighter_box(const Fighter *fighter, u16 state, u8 frame);
u16 fighter_frame_duration(const Fighter *fighter, u16 frame);
void fighter_update(Fighter *fighter, u16 joy, s16 mid, s16 other_x, u16 other_state, s16 other_energy, int round_over);
/* Zoom is off. play.c cancels the step once the fighters are more than 250 apart. */
void fighter_limit_gap(Fighter *fighter, s16 other_x);
void fighter_set_camera(s16 cam);
s16 fighter_camera(void);
/* Flip the shared ±1 shake once when either pause is still running. */
void fighter_shake_prepare(Fighter *a, Fighter *b);
void fighter_place(Fighter *fighter);
/* bitmap_flip mirrors the shadow art. The anchor still follows this fighter's lado. */
void fighter_shadow_place(Fighter *fighter, int bitmap_flip);
/* 0 is not an attack. 1, 2 and 3 are light, medium and strong. */
u16 fighter_attack_tier(u16 state);
void fighter_play_hit(u16 tier, SoundPCMChannel channel);
/* Retries after a defrag. A failed swap frees the old tiles first, so the next pose can show another sprite's tiles. */
void sprite_set_definition(Sprite *sprite, const SpriteDefinition *def);
void fighter_hurt(Fighter *fighter, u16 tier, u16 attacker_state);
void fighter_fall(Fighter *fighter);
void fighter_ko(Fighter *fighter);
void fighter_separate(Fighter *p1, Fighter *p2);

#endif
