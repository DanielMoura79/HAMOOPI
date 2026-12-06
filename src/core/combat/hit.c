#include "hit.h"

#include "round.h"
#include "fight_events.h"
#include "fight_state.h"

static int ko;
static int winner;
static int perfect;
static FightU8 ko_sound_wait;
static FightU16 ko_sound_tier;
static FightU8 ko_sound_player;

static void play_hit(FightU8 player, FightU16 tier) {
    FightSound sample = tier == 2 ? FIGHT_SOUND_HIT2 :
                        tier == 3 ? FIGHT_SOUND_HIT3 : FIGHT_SOUND_HIT1;
    fight_emit_sound(player, sample, 1);
}

/* The hit sample waits until the end of the KO freeze. */
static void play_or_hold_hit(const Fighter *attacker, FightU16 tier, int fatal) {
    if (fatal) {
        ko_sound_tier = tier;
        ko_sound_player = attacker->player;
        ko_sound_wait = 1;
        return;
    }
    play_hit(attacker->player, tier);
}

/* The desktop multiplies by 2 because a type 1 sprite is drawn doubled.
   This ROM draws the source pixels 1:1, so the configured box sits on the feet. */
static ChBox box_world(FightS16 px, FightS16 py, FightS8 lado, const ChBox *local) {
    ChBoxOrigin origin = {px, py, lado, 1, 0};
    return chbox_transform(local, origin);
}

int hit_world_box(const Fighter *fighter, FightBoxKind kind, ChBox *box) {
    if (kind == FIGHT_BOX_PROJECTILE) {
        if (fighter->ball_on != 2) {
            return 0;
        }
        const FightBox *pose = fighter_projectile_box(fighter);
        if (!pose || !pose->hit_on) {
            return 0;
        }
        ChBox local = { pose->hx1, pose->hy1, pose->hx2, pose->hy2 };
        *box = box_world(fighter->ball_x, fighter->ball_y, fighter->ball_lado, &local);
    } else {
        const FightBox *pose = fighter_box(fighter, fighter->state, (FightU8)fighter->frame);
        int hurt = kind == FIGHT_BOX_HURT;
        if (!pose || (hurt ? !pose->hurt_on : !pose->hit_on || !fighter->attack_live)) {
            return 0;
        }
        ChBox local = hurt ? (ChBox){pose->ux1, pose->uy1, pose->ux2, pose->uy2}
                           : (ChBox){pose->hx1, pose->hy1, pose->hx2, pose->hy2};
        *box = box_world(fighter->x, (FightS16)(fighter->y_tenth / 10), fighter->lado, &local);
    }
    chbox_order_x(box, kind != FIGHT_BOX_HURT);
    return 1;
}

static void fill_box(ChBox *box, int present, int mark, FightS16 x1, FightS16 y1, FightS16 x2, FightS16 y2) {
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

static int configured_contact(const Fighter *a, const Fighter *b, int projectile, ChBox *contact) {
    const FightFrameSettings *attack = fighter_frame_settings(a, projectile ? 701 : a->state,
                                                              projectile ? a->ball_frame : a->frame);
    const FightFrameSettings *target = fighter_frame_settings(b, b->state, b->frame);
    ChBoxGroup hits, hurts;
    int index;
    if (!attack || !target || !attack->hits || !target->hurts) {
        return 0;
    }
    hits = (ChBoxGroup){attack->hits, a->moveset->profile->hit_boxes, chbox_mark(a->player + 1),
                       {projectile ? a->ball_x : a->x, projectile ? a->ball_y : a->y_tenth / 10,
                        projectile ? a->ball_lado : a->lado, 1, 0}};
    hurts = (ChBoxGroup){target->hurts, b->moveset->profile->hurt_boxes, chbox_mark(b->player + 1),
                        {b->x, b->y_tenth / 10, b->lado, 1, 0}};
    index = chbox_first_contact(&hits, &hurts);
    if (index) {
        *contact = chbox_transform(&hits.boxes[index - 1], hits.origin);
    }
    return index != 0;
}

static int strike(Fighter *attacker, int attacker_id, Fighter *defender, int defender_id, ChBox *contact) {
    const FightBox *local;
    ChBox hit_local;
    ChBox hurt_local;
    ChBoxGroup hits, hurts;

    if (attacker->moveset->profile && defender->moveset->profile) {
        return attacker->attack_live && configured_contact(attacker, defender, 0, contact);
    }
    local = fighter_box(attacker, attacker->state, (FightU8)attacker->frame);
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
    local = fighter_box(defender, defender->state, (FightU8)defender->frame);
    fill_box(&hurt_local,
             local && local->hurt_on,
             chbox_mark(defender_id),
             local ? local->ux1 : 0,
             local ? local->uy1 : 0,
             local ? local->ux2 : 0,
             local ? local->uy2 : 0);

    hits = (ChBoxGroup){&hit_local, chbox_count_present(&hit_local, 1, chbox_mark(attacker_id)), CHBOX_MARK_P2,
                       {attacker->x, attacker->y_tenth / 10, attacker->lado, 1, 0}};
    hurts = (ChBoxGroup){&hurt_local, 1, CHBOX_MARK_P1,
                        {defender->x, defender->y_tenth / 10, defender->lado, 1, 0}};
    return chbox_first_contact(&hits, &hurts) != 0;
}

static int bodies_touch(Fighter *p1, Fighter *p2) {
    const FightBox *box_a;
    const FightBox *box_b;
    ChBox local_a;
    ChBox local_b;
    ChBox world_a;
    ChBox world_b;

    if (ko) {
        return 0;
    }
    if (p1->moveset->profile && p2->moveset->profile) {
        const FightFrameSettings *a = fighter_frame_settings(p1, p1->state, p1->frame);
        const FightFrameSettings *b = fighter_frame_settings(p2, p2->state, p2->frame);
        if (!a || !b || !a->hurts || !b->hurts ||
            !chbox_usable(&a->hurts[0], CHBOX_MARK_P1) || !chbox_usable(&b->hurts[0], CHBOX_MARK_P2)) {
            return 0;
        }
        world_a = box_world(p1->x, p1->y_tenth / 10, p1->lado, &a->hurts[0]);
        world_b = box_world(p2->x, p2->y_tenth / 10, p2->lado, &b->hurts[0]);
        chbox_order_x(&world_a, 0);
        chbox_order_x(&world_b, 0);
        return chbox_overlap(&world_a, &world_b);
    }
    box_a = fighter_box(p1, p1->state, (FightU8)p1->frame);
    box_b = fighter_box(p2, p2->state, (FightU8)p2->frame);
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
    world_a = box_world(p1->x, (FightS16)(p1->y_tenth / 10), p1->lado, &local_a);
    world_b = box_world(p2->x, (FightS16)(p2->y_tenth / 10), p2->lado, &local_b);
    chbox_order_x(&world_a, 0);
    chbox_order_x(&world_b, 0);
    return chbox_overlap(&world_a, &world_b);
}

static void award(Fighter *p1, Fighter *p2) {
    RoundOutcome outcome;
    if (ko || !round_is_ko(p1->energy, p2->energy)) {
        return;
    }
    ko = 1;
    outcome = round_outcome(p1->energy, p2->energy);
    winner = outcome.winner;
    perfect = outcome.perfect;
}

/* Desktop draws the spark at the doubled hit point, then the screen divides by 2. */
static void spawn_at(FightS16 px, FightS16 py, FightS8 lado, const FightBox *box, FightU16 tier) {
    FightS16 hit_x;
    FightS16 hit_y;
    if (!box || !box->hit_on) {
        return;
    }
    hit_x = (FightS16)(px + (lado * box->hx2));
    hit_y = (FightS16)(((long long)py * 2 + box->hy1 + box->hy2) / 2);
    fight_emit_impact(hit_x, hit_y, tier);
}

static void spawn_configured_impact(const ChBox *contact, FightU16 tier) {
    fight_emit_impact((FightS16)contact->x2, (FightS16)((contact->y1 + contact->y2) / 2), tier);
}

static const FightNormalHit *normal_hit_settings(const Fighter *attacker) {
    const FightNormalHits *normal_hits = attacker->moveset->normal_hits;
    FightU16 i;
    if (!normal_hits || attacker->state >= 700) {
        return 0;
    }
    for (i = 0; i < normal_hits->count; i++) {
        if (normal_hits->hits[i].state == attacker->state) {
            return &normal_hits->hits[i];
        }
    }
    return 0;
}

static void apply_strike(Fighter *attacker, Fighter *defender, const ChBox *contact) {
    static const FightS16 tatsu_damage[] = {15, 30, 50};
    FightU16 tier = fighter_attack_tier(attacker->state);
    FightS16 damage;
    FightS16 knock;
    int down = defender->state == 550 || defender->state == 551 || defender->state == 552;
    const FightMoveSettings *settings = fighter_move_settings(attacker);
    int falling = settings ? attacker->fall_on_hit : attacker->state == 206 || attacker->state == 720;
    const FightNormalHit *normal = normal_hit_settings(attacker);
    int pause = normal ? normal->hit_pause : settings ? settings->hit_pause : 0;
    int override = normal ? normal->damage : settings ? settings->damage : 0;
    if (pause <= 0) {
        pause = FIGHT_DEFAULT_HIT_PAUSE;
    }
    if (attacker->state >= 700 && (settings || attacker->state == 710 || attacker->state == 720)) {
        tier = attacker->special_tier;
    }
    if (!tier) {
        tier = 1;
    }
    if (!attacker->attack_live || ko || (down && !falling)) {
        return;
    }
    if (settings && attacker->state >= 700 && settings->variant_damage[tier - 1]) {
        override = settings->variant_damage[tier - 1];
    } else if (!settings && attacker->state == 710) {
        override = tatsu_damage[tier - 1];
    }
    knock = tier == 2 || tier == 3 ? 2 : 1;
    if (fighter_try_guard(defender, attacker->state)) {
        attacker->attack_live = 0;
        attacker->hitpause = defender->hitpause = pause;
        play_hit(attacker->player, tier);
        return;
    }
    damage = fight_damage(tier, override);
    defender->energy = (FightS16)(defender->energy - damage);
    if (defender->energy < 0) {
        defender->energy = 0;
    }
    attacker->attack_live = 0;
    attacker->hitpause = pause;
    defender->hitpause = pause;
    attacker->hit_received = 0;
    defender->hit_received = 1;
    /* A KO holds the previous picture. The pose and the sample wait for hit_finish_ko. */
    play_or_hold_hit(attacker, tier, defender->energy == 0);
    if (attacker->moveset->profile && defender->moveset->profile) {
        spawn_configured_impact(contact, tier);
    } else {
        spawn_at(attacker->x, (FightS16)(attacker->y_tenth / 10), attacker->lado,
                 fighter_box(attacker, attacker->state, (FightU8)attacker->frame), tier);
    }
    if (defender->energy != 0 && falling) {
        fighter_fall(defender);
    }
    if (defender->energy != 0 && !falling) {
        fighter_hurt(defender, tier, attacker->state);
    }
    defender->knock_hspeed = (FightS16)(knock * attacker->lado);
    defender->knock_armed = 1;
}

static int ball_touch(Fighter *attacker, Fighter *defender, int defender_id, ChBox *contact) {
    const FightBox *local;
    ChBox hit_local;
    ChBox hurt_local;
    ChBox hit;
    ChBox hurt;
    FightS16 feet_y;
    if (attacker->ball_on != 2 || defender->energy <= 0 || defender->state == 570) {
        return 0;
    }
    if (defender->state == 550 || defender->state == 551 || defender->state == 552) {
        return 0;
    }
    if (attacker->moveset->profile && defender->moveset->profile) {
        return configured_contact(attacker, defender, 1, contact);
    }
    local = fighter_projectile_box(attacker);
    fill_box(&hit_local,
             local && local->hit_on,
             CHBOX_MARK_P2,
             local ? local->hx1 : 0,
             local ? local->hy1 : 0,
             local ? local->hx2 : 0,
             local ? local->hy2 : 0);
    local = fighter_box(defender, defender->state, (FightU8)defender->frame);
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
    feet_y = (FightS16)(defender->y_tenth / 10);
    hurt = box_world(defender->x, feet_y, defender->lado, &hurt_local);
    chbox_order_x(&hurt, 1);
    return chbox_overlap(&hurt, &hit);
}

static void apply_ball(Fighter *attacker, Fighter *defender, const ChBox *contact) {
    FightU16 tier = attacker->ball_tier;
    FightS16 damage;
    FightS16 knock;
    int override = 0, fall = 0, pause = FIGHT_DEFAULT_HIT_PAUSE;
    if (ko || defender->energy <= 0) {
        return;
    }
    knock = tier == 2 || tier == 3 ? 2 : 1;
    const FightMoveSettings *settings = fighter_state_settings(attacker, 701);
    if (settings) {
        override = tier >= 1 && tier <= 3 ? settings->variant_damage[tier - 1] : 0;
        if (!override) {
            override = settings->damage;
        }
        fall = settings->fall;
        if (settings->hit_pause > 0) {
            pause = settings->hit_pause;
        }
    }
    int blocked = fighter_try_guard(defender, 700);
    damage = blocked ? 0 : fight_damage(tier, override);
    defender->energy = (FightS16)(defender->energy - damage);
    if (defender->energy < 0) {
        defender->energy = 0;
    }
    attacker->ball_on = attacker->moveset->profile && fighter_find_move(attacker->moveset, 702) ? 3 : 0;
    if (attacker->ball_on == 3) {
        attacker->ball_frame = 0;
        attacker->ball_timer = 0;
    }
    attacker->hitpause = pause;
    defender->hitpause = pause;
    attacker->hit_received = 0;
    defender->hit_received = !blocked;
    play_or_hold_hit(attacker, tier, defender->energy == 0);
    if (attacker->moveset->profile && defender->moveset->profile) {
        if (!blocked) {
            spawn_configured_impact(contact, tier);
        }
    } else {
        spawn_at(attacker->ball_x, attacker->ball_y, attacker->ball_lado,
                 fighter_projectile_box(attacker), tier);
    }
    if (blocked) {
        return;
    }
    if (defender->energy != 0) {
        if (fall) {
            fighter_fall(defender);
        } else {
            fighter_hurt(defender, tier, 0);
        }
    }
    defender->knock_hspeed = (FightS16)(knock * attacker->ball_lado);
    defender->knock_armed = 1;
}

void hit_resolve(Fighter *p1, Fighter *p2) {
    ChBox p1_contact, p2_contact, p1_ball_contact, p2_ball_contact;
    int p1_hits = strike(p1, 1, p2, 2, &p1_contact);
    int p2_hits = strike(p2, 2, p1, 1, &p2_contact);
    int p1_ball = ball_touch(p1, p2, 2, &p1_ball_contact);
    int p2_ball = ball_touch(p2, p1, 1, &p2_ball_contact);
    if (p1_hits) {
        apply_strike(p1, p2, &p1_contact);
    }
    if (p2_hits) {
        apply_strike(p2, p1, &p2_contact);
    }
    if (p1_ball) {
        apply_ball(p1, p2, &p1_ball_contact);
    }
    if (p2_ball) {
        apply_ball(p2, p1, &p2_ball_contact);
    }
    award(p1, p2);
    if (bodies_touch(p1, p2)) {
        fighter_separate(p1, p2);
    }
}

void hit_finish_ko(Fighter *p1, Fighter *p2) {
    if (ko_sound_wait) {
        play_hit(ko_sound_player, ko_sound_tier);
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
