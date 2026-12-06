#include "hit.h"

#include "../../src/modules/round.h"
#include "hit_spark.h"
#include "modules/collision.h"
#include "ryu_boxes.h"

/* Tiers used when ChangeDamage is 0. Pause matches HIT_PAUSE_LIGHT for all three. */
enum { LIGHT_DAMAGE = 50, MEDIUM_DAMAGE = 100, STRONG_DAMAGE = 150, LIGHT_PAUSE = 15 };

static int ko;
static int winner;
static int perfect;
static u8 ko_sound_wait;
static u16 ko_sound_tier;
static SoundPCMChannel ko_sound_channel;

static SoundPCMChannel hit_channel(const Fighter *attacker) {
    return attacker->channel == SOUND_PCM_CH1 ? SOUND_PCM_CH3 : SOUND_PCM_CH4;
}

/* The hit sample is played from the draw, which is after rest(HitPauseKO). */
static void play_or_hold_hit(const Fighter *attacker, u16 tier, int fatal) {
    if (fatal) {
        ko_sound_tier = tier;
        ko_sound_channel = hit_channel(attacker);
        ko_sound_wait = 1;
        return;
    }
    fighter_play_hit(tier, hit_channel(attacker));
}

/* The desktop multiplies by 2 because a type 1 sprite is drawn doubled.
   This ROM draws the source pixels 1:1, so the ini box sits on the feet. */
static ChBox box_world(s16 px, s16 py, s8 lado, const ChBox *local) {
    ChBox world;
    world.x1 = px + (lado * local->x1);
    world.x2 = px + (lado * local->x2);
    world.y1 = py + local->y1;
    world.y2 = py + local->y2;
    return world;
}

bool hit_debug_box(const Fighter *fighter, HitDebugBox kind, ChBox *box) {
    if (kind == HIT_DEBUG_PROJECTILE) {
        if (fighter->ball_on != 2) {
            return FALSE;
        }
        const RyuBox *pose = ryu_box(701, (u8)fighter->ball_frame);
        if (!pose || !pose->hit_on) {
            return FALSE;
        }
        ChBox local = { pose->hx1, pose->hy1, pose->hx2, pose->hy2 };
        *box = box_world(fighter->ball_x, fighter->ball_y, fighter->ball_lado, &local);
    } else {
        const RyuBox *pose = fighter_box(fighter, fighter->state, (u8)fighter->frame);
        bool hurt = kind == HIT_DEBUG_HURT;
        if (!pose || (hurt ? !pose->hurt_on : !pose->hit_on || !fighter->attack_live)) {
            return FALSE;
        }
        ChBox local = hurt ? (ChBox){pose->ux1, pose->uy1, pose->ux2, pose->uy2}
                           : (ChBox){pose->hx1, pose->hy1, pose->hx2, pose->hy2};
        *box = box_world(fighter->x, (s16)(fighter->y_tenth / 10), fighter->lado, &local);
    }
    chbox_order_x(box, kind != HIT_DEBUG_HURT);
    return TRUE;
}

static void fill_box(ChBox *box, int present, int mark, s16 x1, s16 y1, s16 x2, s16 y2) {
    if (!present) {
        box->x1 = mark;
        box->y1 = mark;
        box->x2 = mark;
        box->y2 = mark;
        return;
    }
    box->x1 = x1;
    box->y1 = y1;
    box->x2 = x2;
    box->y2 = y2;
}

static int strike(Fighter *attacker, int attacker_id, Fighter *defender, int defender_id) {
    const RyuBox *local;
    ChBox hit_local;
    ChBox hurt_local;
    ChBox hit;
    ChBox hurt;
    int hit_count;
    int hi;
    s16 feet_y;

    local = fighter_box(attacker, attacker->state, (u8)attacker->frame);
    if (!attacker->attack_live || !local || !local->hit_on) {
        return 0;
    }
    fill_box(&hit_local,
             local && local->hit_on,
             chbox_mark(attacker_id),
             local ? local->hx1 : 0,
             local ? local->hy1 : 0,
             local ? local->hx2 : 0,
             local ? local->hy2 : 0);
    local = fighter_box(defender, defender->state, (u8)defender->frame);
    fill_box(&hurt_local,
             local && local->hurt_on,
             chbox_mark(defender_id),
             local ? local->ux1 : 0,
             local ? local->uy1 : 0,
             local ? local->ux2 : 0,
             local ? local->uy2 : 0);

    hit_count = chbox_count_present(&hit_local, 1, chbox_mark(attacker_id));
    feet_y = (s16)(defender->y_tenth / 10);
    for (hi = 0; hi < hit_count; hi++) {
        if (!chbox_usable(&hit_local, CHBOX_MARK_P2)) {
            continue;
        }
        hit = box_world(attacker->x, (s16)(attacker->y_tenth / 10), attacker->lado, &hit_local);
        chbox_order_x(&hit, 1);
        if (!chbox_usable(&hurt_local, CHBOX_MARK_P1)) {
            continue;
        }
        hurt = box_world(defender->x, feet_y, defender->lado, &hurt_local);
        chbox_order_x(&hurt, 1);
        if (chbox_overlap(&hurt, &hit)) {
            return 1;
        }
    }
    return 0;
}

static int bodies_touch(Fighter *p1, Fighter *p2) {
    const RyuBox *box_a;
    const RyuBox *box_b;
    ChBox local_a;
    ChBox local_b;
    ChBox world_a;
    ChBox world_b;

    if (ko) {
        return 0;
    }
    box_a = fighter_box(p1, p1->state, (u8)p1->frame);
    box_b = fighter_box(p2, p2->state, (u8)p2->frame);
    fill_box(&local_a,
             box_a && box_a->hurt_on,
             CHBOX_MARK_P1,
             box_a ? box_a->ux1 : 0,
             box_a ? box_a->uy1 : 0,
             box_a ? box_a->ux2 : 0,
             box_a ? box_a->uy2 : 0);
    fill_box(&local_b,
             box_b && box_b->hurt_on,
             CHBOX_MARK_P2,
             box_b ? box_b->ux1 : 0,
             box_b ? box_b->uy1 : 0,
             box_b ? box_b->ux2 : 0,
             box_b ? box_b->uy2 : 0);
    if (!chbox_usable(&local_a, CHBOX_MARK_P1) || !chbox_usable(&local_b, CHBOX_MARK_P2)) {
        return 0;
    }
    world_a = box_world(p1->x, (s16)(p1->y_tenth / 10), p1->lado, &local_a);
    world_b = box_world(p2->x, (s16)(p2->y_tenth / 10), p2->lado, &local_b);
    chbox_order_x(&world_a, 0);
    chbox_order_x(&world_b, 0);
    return chbox_overlap(&world_a, &world_b);
}

static void award(Fighter *p1, Fighter *p2) {
    int wins_a = 0;
    int wins_b = 0;
    if (ko || !round_is_ko(p1->energy, p2->energy)) {
        return;
    }
    ko = 1;
    winner = round_point_winner(p1->energy, p2->energy);
    if (winner == 1) {
        wins_a = 1;
    }
    if (winner == 2) {
        wins_b = 1;
    }
    if (round_match_is_over(1, 1, wins_a, wins_b) && winner == 1) {
        perfect = round_point_is_perfect(p1->energy);
    }
    if (round_match_is_over(1, 1, wins_a, wins_b) && winner == 2) {
        perfect = round_point_is_perfect(p2->energy);
    }
}

/* Desktop draws the spark at the doubled hit point, then the screen divides by 2. */
static void spawn_at(s16 px, s16 py, s8 lado, const RyuBox *box, u16 tier) {
    s16 hit_x;
    s16 hit_y;
    if (!box || !box->hit_on) {
        return;
    }
    hit_x = (s16)(px + (lado * box->hx2));
    hit_y = (s16)(((s32)py * 2 + box->hy1 + box->hy2) / 2);
    hit_spark_spawn(hit_x, hit_y, tier);
}

static void apply_strike(Fighter *attacker, Fighter *defender) {
    static const s16 tatsu_damage[] = {15, 30, 50};
    u16 tier = fighter_attack_tier(attacker->state);
    s16 damage = LIGHT_DAMAGE;
    s16 knock = 1;
    int down = defender->state == 550 || defender->state == 551 || defender->state == 552;
    int falling = attacker->state == 206 || attacker->state == 720;
    /* 550/551/552 have no momento, so a normal does not connect. 206 and 720 are HitType Fall. */
    if (attacker->state == 710 || attacker->state == 720) {
        tier = attacker->special_tier;
    }
    if (!attacker->attack_live || ko || (down && !falling)) {
        return;
    }
    if (tier == 2) {
        damage = MEDIUM_DAMAGE;
        knock = 2;
    }
    if (tier == 3) {
        damage = STRONG_DAMAGE;
        knock = 2;
    }
    if (attacker->state == 710) {
        damage = tatsu_damage[tier - 1];
    }
    defender->energy = (s16)(defender->energy - damage);
    if (defender->energy < 0) {
        defender->energy = 0;
    }
    attacker->attack_live = 0;
    attacker->hitpause = LIGHT_PAUSE;
    defender->hitpause = LIGHT_PAUSE;
    attacker->shaking = 0;
    defender->shaking = 1;
    /* A KO holds the previous picture. The pose and the sample wait for hit_finish_ko. */
    play_or_hold_hit(attacker, tier, defender->energy == 0);
    spawn_at(attacker->x, (s16)(attacker->y_tenth / 10), attacker->lado,
             fighter_box(attacker, attacker->state, (u8)attacker->frame), tier);
    if (defender->energy != 0 && falling) {
        fighter_fall(defender);
    }
    if (defender->energy != 0 && !falling) {
        fighter_hurt(defender, tier, attacker->state);
    }
    defender->knock_hspeed = (s16)(knock * attacker->lado);
    defender->knock_armed = 1;
}

static int ball_touch(Fighter *attacker, Fighter *defender, int defender_id) {
    const RyuBox *local;
    ChBox hit_local;
    ChBox hurt_local;
    ChBox hit;
    ChBox hurt;
    s16 feet_y;
    if (attacker->ball_on != 2 || defender->energy <= 0 || defender->state == 570) {
        return 0;
    }
    if (defender->state == 550 || defender->state == 551 || defender->state == 552) {
        return 0;
    }
    local = ryu_box(701, (u8)attacker->ball_frame);
    fill_box(&hit_local,
             local && local->hit_on,
             CHBOX_MARK_P2,
             local ? local->hx1 : 0,
             local ? local->hy1 : 0,
             local ? local->hx2 : 0,
             local ? local->hy2 : 0);
    local = fighter_box(defender, defender->state, (u8)defender->frame);
    fill_box(&hurt_local,
             local && local->hurt_on,
             chbox_mark(defender_id),
             local ? local->ux1 : 0,
             local ? local->uy1 : 0,
             local ? local->ux2 : 0,
             local ? local->uy2 : 0);
    if (!chbox_usable(&hit_local, CHBOX_MARK_P2) || !chbox_usable(&hurt_local, CHBOX_MARK_P1)) {
        return 0;
    }
    hit = box_world(attacker->ball_x, attacker->ball_y, attacker->ball_lado, &hit_local);
    chbox_order_x(&hit, 1);
    feet_y = (s16)(defender->y_tenth / 10);
    hurt = box_world(defender->x, feet_y, defender->lado, &hurt_local);
    chbox_order_x(&hurt, 1);
    return chbox_overlap(&hurt, &hit);
}

static void apply_ball(Fighter *attacker, Fighter *defender) {
    u16 tier = attacker->ball_tier;
    s16 damage = LIGHT_DAMAGE;
    s16 knock = 1;
    if (ko || defender->energy <= 0) {
        return;
    }
    if (tier == 2) {
        damage = MEDIUM_DAMAGE;
        knock = 2;
    }
    if (tier == 3) {
        damage = STRONG_DAMAGE;
        knock = 2;
    }
    defender->energy = (s16)(defender->energy - damage);
    if (defender->energy < 0) {
        defender->energy = 0;
    }
    attacker->ball_on = 0;
    attacker->hitpause = LIGHT_PAUSE;
    defender->hitpause = LIGHT_PAUSE;
    attacker->shaking = 0;
    defender->shaking = 1;
    play_or_hold_hit(attacker, tier, defender->energy == 0);
    spawn_at(attacker->ball_x, attacker->ball_y, attacker->ball_lado,
             ryu_box(701, (u8)attacker->ball_frame), tier);
    if (defender->energy != 0) {
        fighter_hurt(defender, tier, 0);
    }
    defender->knock_hspeed = (s16)(knock * attacker->ball_lado);
    defender->knock_armed = 1;
}

void hit_resolve(Fighter *p1, Fighter *p2) {
    int p1_hits = strike(p1, 1, p2, 2);
    int p2_hits = strike(p2, 2, p1, 1);
    int p1_ball = ball_touch(p1, p2, 2);
    int p2_ball = ball_touch(p2, p1, 1);
    if (p1_hits) {
        apply_strike(p1, p2);
    }
    if (p2_hits) {
        apply_strike(p2, p1);
    }
    if (p1_ball) {
        apply_ball(p1, p2);
    }
    if (p2_ball) {
        apply_ball(p2, p1);
    }
    award(p1, p2);
    if (bodies_touch(p1, p2)) {
        fighter_separate(p1, p2);
    }
}

void hit_finish_ko(Fighter *p1, Fighter *p2) {
    if (ko_sound_wait) {
        fighter_play_hit(ko_sound_tier, ko_sound_channel);
        ko_sound_wait = 0;
    }
    if (p1->energy <= 0 && p1->state != 570) {
        fighter_ko(p1);
    }
    if (p2->energy <= 0 && p2->state != 570) {
        fighter_ko(p2);
    }
}

void hit_clear(void) {
    ko = 0;
    winner = 0;
    perfect = 0;
    ko_sound_wait = 0;
}

int hit_ko(void) {
    return ko;
}

int hit_winner(void) {
    return winner;
}

int hit_perfect(void) {
    return perfect;
}
