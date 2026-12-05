#include "fighter.h"

#include "stage.h"

/* Same full bar as MAX_ENERGY in src/core/constants.h. */
enum { FULL_ENERGY = 1000 };

/* Feet stay on this row. Speeds from char.ini: pixels, or tenths of a pixel. */
#define FLOOR_Y 168
#define FLOOR_TENTH (FLOOR_Y * 10)
#define MARGIN_X 30
#define SCREEN_W 320

static const u16 next_state[][2] = {
        {101, 100}, {102, 100}, {103, 100}, {104, 100}, {105, 100}, {106, 100},
        {151, 100}, {152, 100}, {154, 100}, {155, 100}, {156, 100},
        {201, 200}, {202, 200}, {203, 200}, {204, 200}, {205, 200}, {206, 200},
        {601, 200},
        {602, 100},
        {603, 310},
        {604, 300},
        {605, 320},
        {501, 100}, {502, 100}, {503, 100},
        {504, 200}, {505, 200}, {506, 200},
        {552, 100},
        {606, 100},
        {607, 100},
        {608, 200},
};

static const RyuMove *find_move(u16 id) {
    u16 i;
    for (i = 0; i < ryu_move_count; i++) {
        if (ryu_moves[i].state == id) {
            return &ryu_moves[i];
        }
    }
    return &ryu_moves[0];
}

static u16 state_after(u16 id) {
    u16 i;
    u16 count = sizeof next_state / sizeof next_state[0];
    for (i = 0; i < count; i++) {
        if (next_state[i][0] == id) {
            return next_state[i][1];
        }
    }
    return id;
}

static void place(Fighter *fighter) {
    /* 607 and 608 play facing the old way. Lado is already the new side. */
    int flip = (fighter->state == 607 || fighter->state == 608) ? fighter->lado > 0 : fighter->lado < 0;
    s16 pivot = (s16)fighter->move->anchor_x;
    if (flip) {
        pivot = (s16)fighter->move->cell_w - pivot;
    }
    SPR_setHFlip(fighter->sprite, flip);
    SPR_setPosition(fighter->sprite,
                    fighter->x - pivot,
                    (s16)(fighter->y_tenth / 10) - (s16)fighter->move->anchor_y);
}

static void enter(Fighter *fighter, u16 id) {
    fighter->move = find_move(id);
    fighter->state = id;
    fighter->frame = 0;
    fighter->timer = 0;
    fighter->hspeed = fighter->move->hspeed;
    fighter->v_tenth = fighter->move->vspeed_tenth;
    fighter->gravity = fighter->move->gravity_tenth;
    /* char.ini leaves these without speeds. player_state fills them. */
    if (id == 507 && fighter->v_tenth == 0 && fighter->gravity == 0) {
        fighter->v_tenth = -80;
        fighter->gravity = 5;
        fighter->hspeed = -4;
    }
    if (id == 550 && fighter->v_tenth == 0 && fighter->gravity == 0) {
        fighter->v_tenth = -80;
        fighter->gravity = 5;
        fighter->hspeed = -1;
    }
    if (id == 551 && fighter->v_tenth == 0 && fighter->gravity == 0) {
        fighter->v_tenth = -10;
        fighter->gravity = 3;
        fighter->hspeed = -1;
    }
    if (id == 570) {
        fighter->v_tenth = -60;
        fighter->gravity = 3;
        fighter->hspeed = -2;
    }
    if (fighter->lado < 0) {
        fighter->hspeed = (s16)(-fighter->hspeed);
    }
    SPR_setDefinition(fighter->sprite, fighter->move->sprite);
    SPR_setAnimAndFrame(fighter->sprite, 0, 0);
    place(fighter);
    if (fighter_attack_tier(id) == 1) {
        SND_PCM4_startPlay(punch, sizeof(punch), fighter->channel, FALSE);
    }
    if (fighter_attack_tier(id) == 2) {
        SND_PCM4_startPlay(attack2, sizeof(attack2), fighter->channel, FALSE);
    }
    if (fighter_attack_tier(id) == 3) {
        SND_PCM4_startPlay(attack3, sizeof(attack3), fighter->channel, FALSE);
    }
}

u16 fighter_attack_tier(u16 state) {
    if (state == 101 || state == 104 || state == 151 || state == 154 || state == 201 || state == 204) {
        return 1;
    }
    if (state == 102 || state == 105 || state == 152 || state == 155 || state == 202 || state == 205) {
        return 2;
    }
    if (state == 103 || state == 106 || state == 156 || state == 203 || state == 206) {
        return 3;
    }
    return 0;
}

void fighter_play_hit(u16 tier, SoundPCMChannel channel) {
    if (tier == 2) {
        SND_PCM4_startPlay(hit2, sizeof(hit2), channel, FALSE);
        return;
    }
    if (tier == 3) {
        SND_PCM4_startPlay(hit3, sizeof(hit3), channel, FALSE);
        return;
    }
    SND_PCM4_startPlay(hit1, sizeof(hit1), channel, FALSE);
}

static int standing_ready(const Fighter *fighter) {
    return fighter->state == 100 || fighter->state == 410 || fighter->state == 420 || fighter->state == 602;
}

static int crouching_ready(const Fighter *fighter) {
    return fighter->state == 200 || fighter->state == 601;
}

static void read_controls(Fighter *fighter, u16 joy, s16 mid, s16 other_x) {
    u16 pressed = joy & (u16)~fighter->previous;
    u16 released = fighter->previous & (u16)~joy;
    s16 gap = (s16)(fighter->x - other_x);
    fighter->previous = joy;
    if (gap < 0) {
        gap = (s16)(-gap);
    }

    /* Farther than 60 uses the long normal. Closer uses the short one. 153 adds a 16th color. */
    if ((standing_ready(fighter) || fighter->state == 101) && (pressed & BUTTON_A) && gap >= 60) {
        enter(fighter, 101);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_A) && gap < 60) {
        enter(fighter, 151);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_B) && gap >= 60) {
        enter(fighter, 102);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_B) && gap < 60) {
        enter(fighter, 152);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_C)) {
        enter(fighter, 103);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_X) && gap >= 60) {
        enter(fighter, 104);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_X) && gap < 60) {
        enter(fighter, 154);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_Y) && gap >= 60) {
        enter(fighter, 105);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_Y) && gap < 60) {
        enter(fighter, 155);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_Z) && gap >= 60) {
        enter(fighter, 106);
    }
    if (standing_ready(fighter) && (pressed & BUTTON_Z) && gap < 60) {
        enter(fighter, 156);
    }
    if (crouching_ready(fighter) && (pressed & BUTTON_A)) {
        enter(fighter, 201);
    }
    if (crouching_ready(fighter) && (pressed & BUTTON_B)) {
        enter(fighter, 202);
    }
    if (crouching_ready(fighter) && (pressed & BUTTON_C)) {
        enter(fighter, 203);
    }
    if (crouching_ready(fighter) && (pressed & BUTTON_X)) {
        enter(fighter, 204);
    }
    if (crouching_ready(fighter) && (pressed & BUTTON_Y)) {
        enter(fighter, 205);
    }
    if (crouching_ready(fighter) && (pressed & BUTTON_Z)) {
        enter(fighter, 206);
    }
    if (fighter->state == 100 && fighter->lado == 1 && (joy & BUTTON_LEFT)) {
        enter(fighter, 410);
    }
    if (fighter->state == 100 && fighter->lado == -1 && (joy & BUTTON_RIGHT)) {
        enter(fighter, 410);
    }
    if (fighter->state == 100 && fighter->lado == 1 && (joy & BUTTON_RIGHT)) {
        enter(fighter, 420);
    }
    if (fighter->state == 100 && fighter->lado == -1 && (joy & BUTTON_LEFT)) {
        enter(fighter, 420);
    }
    if ((fighter->state == 100 || fighter->state == 410 || fighter->state == 420) && (joy & BUTTON_DOWN)) {
        enter(fighter, 601);
    }
    if (fighter->state == 410 && fighter->lado == 1 && (joy & BUTTON_UP) && (joy & BUTTON_LEFT)
        && !(joy & BUTTON_RIGHT)) {
        enter(fighter, 603);
    }
    if (fighter->state == 410 && fighter->lado == -1 && (joy & BUTTON_UP) && (joy & BUTTON_RIGHT)
        && !(joy & BUTTON_LEFT)) {
        enter(fighter, 603);
    }
    if (fighter->state == 100 && (joy & BUTTON_UP) && !(joy & BUTTON_LEFT) && !(joy & BUTTON_RIGHT)) {
        enter(fighter, 604);
    }
    if (fighter->state == 420 && fighter->lado == -1 && (joy & BUTTON_UP) && (joy & BUTTON_LEFT)
        && !(joy & BUTTON_RIGHT)) {
        enter(fighter, 605);
    }
    if (fighter->state == 420 && fighter->lado == 1 && (joy & BUTTON_UP) && (joy & BUTTON_RIGHT)
        && !(joy & BUTTON_LEFT)) {
        enter(fighter, 605);
    }
    if ((fighter->state == 300 || fighter->state == 310 || fighter->state == 320 || fighter->state == 507)
        && fighter->y_tenth >= FLOOR_TENTH && fighter->v_tenth >= 0) {
        enter(fighter, 606);
    }
    if (fighter->state == 606 && (joy & BUTTON_DOWN)) {
        if ((fighter->lado == 1 && fighter->x > mid) || (fighter->lado == -1 && fighter->x < mid)) {
            fighter->lado = (s8)(-fighter->lado);
            enter(fighter, 608);
        } else {
            enter(fighter, 601);
        }
    }
    if (fighter->state == 550 && fighter->y_tenth >= FLOOR_TENTH && fighter->v_tenth >= 0) {
        enter(fighter, 551);
    }
    if (fighter->state == 551 && fighter->y_tenth >= FLOOR_TENTH && fighter->v_tenth >= 0) {
        enter(fighter, 552);
    }
    if (fighter->state == 410 && fighter->lado == 1 && (released & BUTTON_LEFT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 410 && fighter->lado == -1 && (released & BUTTON_RIGHT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 420 && fighter->lado == 1 && (released & BUTTON_RIGHT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 420 && fighter->lado == -1 && (released & BUTTON_LEFT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 200 && !(joy & BUTTON_DOWN)) {
        enter(fighter, 602);
    }
    /* Midpoint of the two fighters. Crossing it while idle or walking forward turns. */
    if ((fighter->state == 100 || fighter->state == 420) && fighter->lado == 1 && fighter->x > mid) {
        fighter->lado = -1;
        enter(fighter, 607);
    }
    if ((fighter->state == 100 || fighter->state == 420) && fighter->lado == -1 && fighter->x < mid) {
        fighter->lado = 1;
        enter(fighter, 607);
    }
    if (fighter->state == 200 && fighter->lado == 1 && fighter->x > mid) {
        fighter->lado = -1;
        enter(fighter, 608);
    }
    if (fighter->state == 200 && fighter->lado == -1 && fighter->x < mid) {
        fighter->lado = 1;
        enter(fighter, 608);
    }
}

/* 611 plays when the other fighter is idle or already in the time-over pose. */
static int other_posed(u16 state) {
    return state == 100 || state == 572 || state == 616 || state == 617 || state == 618;
}

/* 616 is the time-over loss. Air, knockdown and KO stay in those states. */
static int time_loss_blocked(u16 state) {
    return state == 616 || state == 570 || state == 571 || state == 572
        || state == 550 || state == 551 || state == 552
        || state == 300 || state == 310 || state == 320;
}

static void round_end(Fighter *fighter, u16 other_state, s16 other_energy, int round_over) {
    if (!round_over) {
        return;
    }
    if (fighter->state == 100 && fighter->energy >= other_energy && other_posed(other_state)) {
        enter(fighter, 611);
    }
    if (!time_loss_blocked(fighter->state) && fighter->energy > 0 && fighter->energy <= other_energy) {
        enter(fighter, 616);
    }
}

static void physics(Fighter *fighter) {
    if (fighter->hspeed != 0) {
        fighter->x = (s16)(fighter->x + fighter->hspeed);
        if (fighter->x < MARGIN_X) {
            fighter->x = MARGIN_X;
        }
        if (fighter->x > SCREEN_W - MARGIN_X) {
            fighter->x = (s16)(SCREEN_W - MARGIN_X);
        }
    }
    if (fighter->v_tenth != 0) {
        fighter->y_tenth = (s16)(fighter->y_tenth + fighter->v_tenth);
        if (fighter->y_tenth >= FLOOR_TENTH) {
            fighter->y_tenth = FLOOR_TENTH;
            fighter->hspeed = 0;
            fighter->v_tenth = 0;
            fighter->gravity = 0;
        }
    }
    if (fighter->gravity != 0) {
        fighter->v_tenth = (s16)(fighter->v_tenth + (s16)fighter->gravity);
    }
    if (fighter->state == 100) {
        fighter->hspeed = 0;
        fighter->v_tenth = 0;
    }
}

static void step_anim(Fighter *fighter) {
    u16 dest;
    fighter->attack_live = 1;
    fighter->timer = 0;
    fighter->frame++;
    if (fighter->frame < fighter->move->frames) {
        SPR_setFrame(fighter->sprite, fighter->frame);
        return;
    }
    dest = state_after(fighter->state);
    if (dest != fighter->state) {
        enter(fighter, dest);
        return;
    }
    fighter->frame = 0;
    SPR_setFrame(fighter->sprite, 0);
}

static void follow_red(Fighter *fighter) {
    if (fighter->red_energy == fighter->energy) {
        fighter->red_sleep = 60;
    }
    if (fighter->red_energy != fighter->energy) {
        fighter->red_sleep--;
        if (fighter->red_sleep < 0) {
            fighter->red_sleep = 0;
        }
    }
    if (fighter->red_energy != fighter->energy && fighter->red_sleep == 0) {
        fighter->red_energy = (s16)(fighter->red_energy - 5);
    }
}

void fighter_init(Fighter *fighter, Sprite *sprite, s16 x, s8 lado, SoundPCMChannel channel) {
    fighter->sprite = sprite;
    fighter->x = x;
    fighter->y_tenth = FLOOR_TENTH;
    fighter->lado = lado;
    fighter->channel = channel;
    fighter->previous = 0;
    fighter->hitpause = 0;
    fighter->energy = FULL_ENERGY;
    fighter->red_energy = FULL_ENERGY;
    fighter->red_sleep = 60;
    fighter->attack_live = 1;
    fighter->knock_armed = 0;
    fighter->knock_hspeed = 0;
    fighter->move = find_move(100);
    fighter->state = 100;
    fighter->frame = 0;
    fighter->timer = 0;
    fighter->hspeed = 0;
    fighter->v_tenth = 0;
    fighter->gravity = 0;
    SPR_setDefinition(fighter->sprite, fighter->move->sprite);
    SPR_setAnimAndFrame(fighter->sprite, 0, 0);
    place(fighter);
}

void fighter_hurt(Fighter *fighter, u16 tier) {
    int low = fighter->state == 200 || fighter->state == 601 || fighter->state == 608
        || (fighter->state >= 201 && fighter->state <= 206)
        || (fighter->state >= 504 && fighter->state <= 506);
    /* 300/310/320 are the jump states. A hit during 507 knocks them down. */
    if (fighter->state == 300 || fighter->state == 310 || fighter->state == 320) {
        enter(fighter, 507);
        return;
    }
    if (fighter->state == 507) {
        enter(fighter, 550);
        return;
    }
    if (fighter->state == 550 || fighter->state == 551 || fighter->state == 552) {
        return;
    }
    if (low && tier == 2) {
        enter(fighter, 505);
        return;
    }
    if (low && tier == 3) {
        enter(fighter, 506);
        return;
    }
    if (low) {
        enter(fighter, 504);
        return;
    }
    if (tier == 2) {
        enter(fighter, 502);
        return;
    }
    if (tier == 3) {
        enter(fighter, 503);
        return;
    }
    enter(fighter, 501);
}

void fighter_fall(Fighter *fighter) {
    enter(fighter, 550);
}

void fighter_ko(Fighter *fighter) {
    enter(fighter, 570);
}

/* Hurtboxes overlap: each side steps 1. A wall passes that step to the other. */
void fighter_separate(Fighter *p1, Fighter *p2) {
    if (p1->x <= p2->x) {
        p1->x = (s16)(p1->x - 1);
        p2->x = (s16)(p2->x + 1);
        if (p1->x <= MARGIN_X) {
            p1->x = MARGIN_X;
            p2->x = (s16)(p2->x + 1);
        }
        if (p2->x >= SCREEN_W - MARGIN_X) {
            p1->x = (s16)(p1->x - 1);
            p2->x = SCREEN_W - MARGIN_X;
        }
    }
    if (p1->x > p2->x) {
        p1->x = (s16)(p1->x + 1);
        p2->x = (s16)(p2->x - 1);
        if (p2->x <= MARGIN_X) {
            p2->x = MARGIN_X;
            p1->x = (s16)(p1->x + 1);
        }
        if (p1->x >= SCREEN_W - MARGIN_X) {
            p2->x = (s16)(p2->x - 1);
            p1->x = SCREEN_W - MARGIN_X;
        }
    }
}

void fighter_update(Fighter *fighter, u16 joy, s16 mid, s16 other_x, u16 other_state, s16 other_energy, int round_over) {
    follow_red(fighter);
    if (fighter->hitpause > 0) {
        fighter->hitpause--;
        /* Light knock is (int)1.8, which is 1, times the attacker's facing. */
        if (fighter->hitpause == 1 && fighter->knock_armed) {
            fighter->hspeed = fighter->knock_hspeed;
            fighter->knock_armed = 0;
        }
        round_end(fighter, other_state, other_energy, round_over);
        place(fighter);
        return;
    }
    read_controls(fighter, joy, mid, other_x);
    round_end(fighter, other_state, other_energy, round_over);
    physics(fighter);
    /* 255 holds the frame. 611 and 616 end on it, and 200 is a single frame of 255. */
    if (fighter->move->time[fighter->frame] < 255 && fighter->timer >= fighter->move->time[fighter->frame]) {
        step_anim(fighter);
    }
    place(fighter);
    fighter->timer++;
}
