#include "fighter.h"

#ifndef HAMOOPI_SNES
#include "shadow_moves.h"
#include "tpl_shadow_moves.h"
#endif
#include "tpl_moves.h"
#include "tpl_boxes.h"
#include "stage.h"
#include "../../src/modules/special_input.h"

/* Same full bar as MAX_ENERGY in src/core/constants.h. */
enum { FULL_ENERGY = 1000 };

/* Feet stay on this row. Speeds from char.ini: pixels, or tenths of a pixel.
 * Desktop AlturaPiso is the stage height minus 20. Background1 is 260 rows
 * and the crop starts at row 36, so that floor is screen y 204. */
#define FLOOR_Y 204
#define FLOOR_TENTH (FLOOR_Y * 10)
#define MARGIN_X 30

static s16 camera_x;
/* play.c starts ShakeDist at 1 and flips it every pause frame. */
static s8 shake_sign = 1;

static s16 shake_px(const Fighter *fighter) {
    if (fighter->shaking && fighter->hitpause > 0) {
        return shake_sign;
    }
    return 0;
}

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
        {511, 100}, {512, 100}, {513, 100},
        {504, 200}, {505, 200}, {506, 200},
        {552, 100},
        {606, 100},
        {607, 100},
        {608, 200},
        {700, 100},
        {710, 100},
        {720, 100},
};

void sprite_set_definition(Sprite *sprite, const SpriteDefinition *def) {
    if (SPR_setDefinition(sprite, def)) {
        return;
    }
    SPR_defragVRAM();
    SPR_setDefinition(sprite, def);
}

const RyuMove *fighter_move(u8 kind, u16 id) {
    const RyuMove *table = kind == 0 ? tpl_moves : ryu_moves;
    u16 count = kind == 0 ? tpl_move_count : ryu_move_count;
    u16 i;
    for (i = 0; i < count; i++) {
        if (table[i].state == id) {
            return &table[i];
        }
    }
    return &table[0];
}

static const RyuBox *find_pose(const Fighter *fighter, u16 state, u8 frame) {
    if (fighter->kind == 0) {
        return tpl_box(state, frame);
    }
    return ryu_box(state, frame);
}

const RyuBox *fighter_box(const Fighter *fighter, u16 state, u8 frame) {
    if (state == fighter->state && frame == fighter->frame) {
        return fighter->pose;
    }
    return find_pose(fighter, state, frame);
}

static const RyuMove *find_move(const Fighter *fighter, u16 id) {
    return fighter_move(fighter->kind, id);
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

static void place_ball(Fighter *fighter);

static void place(Fighter *fighter) {
    /* 607 and 608 play facing the old way. Lado is already the new side. */
    int flip = (fighter->state == 607 || fighter->state == 608) ? fighter->lado > 0 : fighter->lado < 0;
    s16 pivot = (s16)fighter->move->anchor_x;
    if (flip) {
        pivot = (s16)fighter->move->cell_w - pivot;
    }
    SPR_setHFlip(fighter->sprite, flip);
    SPR_setPosition(fighter->sprite,
                    fighter->x - pivot - camera_x + shake_px(fighter),
                    (s16)(fighter->y_tenth / 10) - (s16)fighter->move->anchor_y);
}

void fighter_shake_prepare(Fighter *a, Fighter *b) {
    if (a->hitpause > 0 || b->hitpause > 0) {
        shake_sign = (s8)(-shake_sign);
    }
}

void fighter_set_camera(s16 cam) {
    camera_x = cam;
}

s16 fighter_camera(void) {
    return camera_x;
}

void fighter_place(Fighter *fighter) {
    place(fighter);
    place_ball(fighter);
}

#ifndef HAMOOPI_SNES
/* The squashed frame sits on the floor. A jump lifts it by ConstanteY/6. */
void fighter_shadow_place(Fighter *fighter, int bitmap_flip) {
    const ShadowMove *sh = fighter->kind == 0 ? tpl_shadow_move(fighter->state) : shadow_move(fighter->state);
    int pos_flip;
    s16 pivot;
    s16 visual;
    s16 lift;
    if (!fighter->shadow || !sh || fighter->frame >= sh->frames) {
        if (fighter->shadow) {
            SPR_setVisibility(fighter->shadow, HIDDEN);
        }
        return;
    }
    if (fighter->shadow_state != fighter->state) {
        sprite_set_definition(fighter->shadow, sh->sprite);
        fighter->shadow_state = fighter->state;
        fighter->shadow_frame = 0xFFFF;
    }
    if (fighter->shadow_frame != fighter->frame) {
        SPR_setAnimAndFrame(fighter->shadow, 0, fighter->frame);
        fighter->shadow_frame = fighter->frame;
    }
    visual = sh->visual_h[fighter->frame];
    /* 607 and 608 flip the body. The shadow follows lado, as play.c does. */
    pos_flip = fighter->lado < 0;
    pivot = (s16)sh->anchor_x;
    if (pos_flip) {
        pivot = (s16)sh->cell_w - pivot;
    }
    lift = (s16)(fighter->constante_tenth / 60);
    SPR_setVisibility(fighter->shadow, VISIBLE);
    SPR_setHFlip(fighter->shadow, bitmap_flip);
    SPR_setPosition(fighter->shadow,
                    fighter->x - pivot - camera_x + shake_px(fighter),
                    (s16)(FLOOR_Y - visual + lift));
}
#endif

static void enter(Fighter *fighter, u16 id) {
    fighter->move = find_move(fighter, id);
    fighter->state = id;
    fighter->frame = 0;
    fighter->pose = find_pose(fighter, id, 0);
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
    sprite_set_definition(fighter->sprite, fighter->move->sprite);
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
    if (state == 101 || state == 104 || state == 151 || state == 154 || state == 201 || state == 204
        || state == 301 || state == 304 || state == 321 || state == 324) {
        return 1;
    }
    if (state == 102 || state == 105 || state == 152 || state == 155 || state == 202 || state == 205
        || state == 302 || state == 305 || state == 322 || state == 325) {
        return 2;
    }
    if (state == 103 || state == 106 || state == 156 || state == 203 || state == 206
        || state == 303 || state == 306 || state == 323 || state == 326) {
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

static int numpad_dir(u16 joy) {
    int down = (joy & BUTTON_DOWN) != 0;
    int up = (joy & BUTTON_UP) != 0;
    int left = (joy & BUTTON_LEFT) != 0;
    int right = (joy & BUTTON_RIGHT) != 0;
    if (down && right) {
        return 3;
    }
    if (down && left) {
        return 1;
    }
    if (up && right) {
        return 9;
    }
    if (up && left) {
        return 7;
    }
    if (down) {
        return 2;
    }
    if (up) {
        return 8;
    }
    if (left) {
        return 4;
    }
    if (right) {
        return 6;
    }
    return 0;
}

static int pressed_button(u16 pressed) {
    if (pressed & BUTTON_A) {
        return 1;
    }
    if (pressed & BUTTON_B) {
        return 2;
    }
    if (pressed & BUTTON_C) {
        return 3;
    }
    if (pressed & BUTTON_X) {
        return 4;
    }
    if (pressed & BUTTON_Y) {
        return 5;
    }
    if (pressed & BUTTON_Z) {
        return 6;
    }
    return 0;
}

static void push_slot(Fighter *fighter, int dir, int button) {
    int i;
    for (i = 16; i >= 2; i--) {
        fighter->dir_slot[i] = fighter->dir_slot[i - 1];
        fighter->bt_slot[i] = fighter->bt_slot[i - 1];
        fighter->age_slot[i] = fighter->age_slot[i - 1];
    }
    fighter->dir_slot[1] = (s16)dir;
    fighter->bt_slot[1] = (s16)button;
    fighter->age_slot[1] = fighter->since_slot;
    if (fighter->age_slot[1] > 999) {
        fighter->age_slot[1] = 999;
    }
    fighter->since_slot = 0;
}

/* Record the direction first when the last direction and the attack arrive together. */
static void note_input(Fighter *fighter, u16 joy, u16 pressed) {
    int button = pressed_button(pressed);
    int direction = numpad_dir(joy);
    if (direction != 0 && direction != numpad_dir(fighter->previous)) {
        push_slot(fighter, direction, 0);
    }
    if (button) {
        push_slot(fighter, direction, button);
    }
}

static int grounded_special(const Fighter *fighter) {
    u16 state = fighter->state;
    return state == 100 || state == 200 || state == 410 || state == 420 || state == 601 || state == 602
        || state == 603 || state == 604 || state == 605 || state == 606 || state == 607
        || state == 101 || state == 102 || state == 103 || state == 104 || state == 105 || state == 106
        || state == 151 || state == 152 || state == 154 || state == 155 || state == 156;
}

static int button_tier(const Fighter *fighter) {
    s16 button = fighter->bt_slot[1];
    return button <= 3 ? button : button - 3;
}

/* Newest slot first. Facing left mirrors each direction. The whole motion fits in 105 frames. */
static int motion_ready(const Fighter *fighter, const int *pattern, int count) {
    int step;
    u16 elapsed = 0;
    if (!grounded_special(fighter)) {
        return 0;
    }
    for (step = 0; step < count; step++) {
        int want = pattern[step];
        if (fighter->lado < 0) {
            want = special_input_mirror_step(want);
        }
        if (!special_input_step_matches(fighter->dir_slot[step + 1], fighter->bt_slot[step + 1], want)) {
            return 0;
        }
        /* The oldest input's age includes time before the motion started. */
        if (step + 1 < count) {
            elapsed = (u16)(elapsed + fighter->age_slot[step + 1]);
        }
    }
    if (elapsed > 105) {
        return 0;
    }
    return button_tier(fighter);
}

/* Arm the projectile during the windup. Its position comes from the release pose. */
static void arm_ball(Fighter *fighter, u16 tier) {
    fighter->ball_on = 1;
    fighter->ball_hspeed = 4;
    fighter->ball_frame = 0;
    fighter->ball_timer = 0;
    fighter->ball_tier = tier;
    SND_PCM4_startPlay(hadou, sizeof(hadou), fighter->channel, FALSE);
}

static void read_special(Fighter *fighter, u16 pressed) {
    static const int hadouken[] = {-7, 6, 3, 2};
    static const int tatsumaki[] = {-8, 4, 1, 2};
    static const int shoryuken[] = {-7, 3, 2, 6};
    static const int shoryuken_extended[] = {-7, 6, 3, 2, 6};
    int tier;

    if (pressed & (BUTTON_A | BUTTON_B | BUTTON_C)) {
        tier = motion_ready(fighter, shoryuken, 4);
        if (!tier) {
            tier = motion_ready(fighter, shoryuken_extended, 5);
        }
        if (tier) {
            fighter->special_tier = (u8)tier;
            enter(fighter, 720);
            fighter->attack_live = 1;
            if (fighter->kind == 0) {
                SND_PCM4_startPlay(tpl_shoryu, sizeof(tpl_shoryu), fighter->channel, FALSE);
            } else {
                SND_PCM4_startPlay(shoryu, sizeof(shoryu), fighter->channel, FALSE);
            }
            return;
        }
        tier = motion_ready(fighter, hadouken, 4);
        if (tier) {
            fighter->special_tier = (u8)tier;
            enter(fighter, 700);
            arm_ball(fighter, (u16)tier);
        }
    } else if (pressed & (BUTTON_X | BUTTON_Y | BUTTON_Z)) {
        tier = motion_ready(fighter, tatsumaki, 4);
        if (tier) {
            fighter->special_tier = (u8)tier;
            enter(fighter, 710);
            fighter->attack_live = 1;
            SND_PCM4_startPlay(tatsu, sizeof(tatsu), fighter->channel, FALSE);
        }
    }
}

static void place_ball(Fighter *fighter) {
    const RyuMove *shot;
    int flip;
    s16 pivot;
    if (fighter->ball_on != 2) {
        SPR_setVisibility(fighter->ball, HIDDEN);
        return;
    }
    shot = fighter_move(1, 701);
    flip = fighter->ball_lado < 0;
    pivot = (s16)shot->anchor_x;
    if (flip) {
        pivot = (s16)shot->cell_w - pivot;
    }
    SPR_setVisibility(fighter->ball, VISIBLE);
    SPR_setHFlip(fighter->ball, flip);
    SPR_setFrame(fighter->ball, fighter->ball_frame);
    SPR_setPosition(fighter->ball, fighter->ball_x - pivot - camera_x, fighter->ball_y - (s16)shot->anchor_y);
}

static void projectile(Fighter *fighter) {
    if (fighter->ball_on == 2) {
        const RyuMove *shot = fighter_move(1, 701);
        fighter->ball_x = (s16)(fighter->ball_x + (fighter->ball_hspeed * fighter->ball_lado));
        if (fighter->ball_x < -300 || fighter->ball_x > STAGE_W + 300) {
            fighter->ball_on = 0;
            return;
        }
        if (++fighter->ball_timer >= shot->time[fighter->ball_frame]) {
            fighter->ball_timer = 0;
            fighter->ball_frame++;
            if (fighter->ball_frame >= shot->frames) {
                fighter->ball_frame = 0;
            }
        }
    } else if (fighter->ball_on == 1) {
        if (fighter->state != 700) {
            fighter->ball_on = 0;
        } else if (fighter->frame == 3) {
            /* Ryu's extended hands sit at the center of the first fireball. */
            s16 offset_x = fighter->kind == 0 ? 107 : 80;
            s16 offset_y = fighter->kind == 0 ? -63 : -59;
            fighter->ball_lado = fighter->lado;
            fighter->ball_x = (s16)(fighter->x + offset_x * fighter->ball_lado);
            fighter->ball_y = (s16)(fighter->y_tenth / 10 + offset_y);
            fighter->ball_on = 2;
        }
    }
}

static int air_attack(u16 state) {
    return (state >= 301 && state <= 306) || (state >= 321 && state <= 326);
}

/* The jump speeds are already facing the right way. enter() would replace them. */
static void enter_air(Fighter *fighter, u16 id) {
    s16 hspeed = fighter->hspeed;
    s16 v_tenth = fighter->v_tenth;
    u16 gravity = fighter->gravity;
    enter(fighter, id);
    fighter->hspeed = hspeed;
    fighter->v_tenth = v_tenth;
    fighter->gravity = gravity;
    fighter->attack_live = 1;
}

static void read_controls(Fighter *fighter, u16 joy, u16 pressed, u16 released, s16 mid, s16 other_x) {
    s16 gap = (s16)(fighter->x - other_x);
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
    if ((fighter->state == 300 || fighter->state == 310 || fighter->state == 320 || fighter->state == 507
         || air_attack(fighter->state))
        && fighter->y_tenth >= FLOOR_TENTH && fighter->v_tenth >= 0) {
        enter(fighter, 606);
    }
    if (fighter->state == 300 && (pressed & BUTTON_A)) {
        enter_air(fighter, 301);
    }
    if (fighter->state == 300 && (pressed & BUTTON_B)) {
        enter_air(fighter, 302);
    }
    if (fighter->state == 300 && (pressed & BUTTON_C)) {
        enter_air(fighter, 303);
    }
    if (fighter->state == 300 && (pressed & BUTTON_X)) {
        enter_air(fighter, 304);
    }
    if (fighter->state == 300 && (pressed & BUTTON_Y)) {
        enter_air(fighter, 305);
    }
    if (fighter->state == 300 && (pressed & BUTTON_Z)) {
        enter_air(fighter, 306);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & BUTTON_A)) {
        enter_air(fighter, 321);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & BUTTON_B)) {
        enter_air(fighter, 322);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & BUTTON_C)) {
        enter_air(fighter, 323);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & BUTTON_X)) {
        enter_air(fighter, 324);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & BUTTON_Y)) {
        enter_air(fighter, 325);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & BUTTON_Z)) {
        enter_air(fighter, 326);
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
static int airborne_special(const Fighter *fighter) {
    return (fighter->state == 710 || fighter->state == 720) && fighter->y_tenth < FLOOR_TENTH;
}

static int time_loss_blocked(const Fighter *fighter) {
    u16 state = fighter->state;
    return state == 616 || state == 570 || state == 571 || state == 572
        || state == 550 || state == 551 || state == 552
        || state == 300 || state == 310 || state == 320 || air_attack(state) || airborne_special(fighter);
}

static void round_end(Fighter *fighter, u16 other_state, s16 other_energy, int round_over) {
    if (!round_over) {
        return;
    }
    if (fighter->state == 100 && fighter->energy >= other_energy && other_posed(other_state)) {
        enter(fighter, 611);
    }
    if (!time_loss_blocked(fighter) && fighter->energy > 0 && fighter->energy <= other_energy) {
        enter(fighter, 616);
    }
}

static void physics(Fighter *fighter) {
    if (fighter->hspeed != 0) {
        fighter->x = (s16)(fighter->x + fighter->hspeed);
        if (fighter->x < MARGIN_X) {
            fighter->x = MARGIN_X;
        }
        if (fighter->x > STAGE_W - MARGIN_X) {
            fighter->x = (s16)(STAGE_W - MARGIN_X);
        }
    }
    if (fighter->v_tenth != 0) {
        /* play.c adds Vspeed - Gravity while the body is in the air. */
        fighter->constante_tenth = (s16)(fighter->constante_tenth + fighter->v_tenth - (s16)fighter->gravity);
        fighter->y_tenth = (s16)(fighter->y_tenth + fighter->v_tenth);
        if (fighter->y_tenth >= FLOOR_TENTH) {
            fighter->y_tenth = FLOOR_TENTH;
            fighter->hspeed = 0;
            fighter->v_tenth = 0;
            fighter->gravity = 0;
            fighter->constante_tenth = 0;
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

/* play.c with zoom off: if the gap is past 250, add Hspeed * -1. */
void fighter_limit_gap(Fighter *fighter, s16 other_x) {
    s16 gap = (s16)(fighter->x - other_x);
    if (gap < 0) {
        gap = (s16)(-gap);
    }
    if (gap > 250) {
        fighter->x = (s16)(fighter->x - fighter->hspeed);
    }
}

/* special.ini sets the rising speeds on frames 2, 3 and 4. Pixels become tenths. */
static void shoryu_speed(Fighter *fighter) {
    if (fighter->frame == 2) {
        fighter->v_tenth = -60;
        fighter->hspeed = 5;
        if (fighter->lado < 0) {
            fighter->hspeed = -5;
        }
    }
    if (fighter->frame == 3) {
        fighter->v_tenth = -10;
        fighter->hspeed = 0;
    }
    if (fighter->frame == 4) {
        fighter->v_tenth = 60;
    }
}

/* CharTemplate special.ini lifts the fighter, carries the spin, then descends. */
static void tatsu_speed(Fighter *fighter) {
    switch (fighter->frame) {
    case 1:
        fighter->v_tenth = -50;
        break;
    case 2:
        fighter->hspeed = (s16)(4 * fighter->lado);
        fighter->v_tenth = 0;
        break;
    case 18:
        fighter->v_tenth = 60;
        break;
    }
}

static void step_anim(Fighter *fighter) {
    u16 dest;
    /* 720 and the light air attacks are HitStack Single. */
    if (fighter->state != 720 && fighter->state != 301 && fighter->state != 321
        && fighter->state != 304 && fighter->state != 324) {
        fighter->attack_live = 1;
    }
    fighter->timer = 0;
    fighter->frame++;
    if (fighter->frame < fighter->move->frames) {
        fighter->pose = find_pose(fighter, fighter->state, (u8)fighter->frame);
        SPR_setFrame(fighter->sprite, fighter->frame);
        if (fighter->state == 720) {
            shoryu_speed(fighter);
        } else if (fighter->state == 710) {
            tatsu_speed(fighter);
        }
        return;
    }
    dest = state_after(fighter->state);
    if (dest != fighter->state) {
        enter(fighter, dest);
        return;
    }
    fighter->frame = 0;
    fighter->pose = find_pose(fighter, fighter->state, 0);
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

void fighter_init(Fighter *fighter, Sprite *sprite, Sprite *ball, Sprite *shadow, s16 x, s8 lado, SoundPCMChannel channel) {
    int slot;
    fighter->sprite = sprite;
    fighter->ball = ball;
    fighter->shadow = shadow;
    fighter->shadow_state = 0;
    fighter->shadow_frame = 0xFFFF;
    fighter->constante_tenth = 0;
    fighter->x = x;
    fighter->y_tenth = FLOOR_TENTH;
    fighter->lado = lado;
    fighter->channel = channel;
    fighter->previous = 0;
    fighter->hitpause = 0;
    fighter->shaking = 0;
    fighter->since_slot = 0;
    fighter->ball_on = 0;
    fighter->ball_x = 0;
    fighter->ball_y = 0;
    fighter->ball_hspeed = 0;
    fighter->ball_lado = lado;
    fighter->ball_frame = 0;
    fighter->ball_timer = 0;
    fighter->ball_tier = 0;
    fighter->special_tier = 0;
    for (slot = 0; slot <= 16; slot++) {
        fighter->dir_slot[slot] = 0;
        fighter->bt_slot[slot] = 0;
        fighter->age_slot[slot] = 0;
    }
    fighter->energy = FULL_ENERGY;
    fighter->red_energy = FULL_ENERGY;
    fighter->special = FULL_ENERGY;
    fighter->red_sleep = 60;
    fighter->attack_live = 1;
    fighter->knock_armed = 0;
    fighter->knock_hspeed = 0;
    fighter->move = find_move(fighter, 100);
    fighter->state = 100;
    fighter->frame = 0;
    fighter->pose = find_pose(fighter, 100, 0);
    fighter->timer = 0;
    fighter->hspeed = 0;
    fighter->v_tenth = 0;
    fighter->gravity = 0;
    sprite_set_definition(fighter->sprite, fighter->move->sprite);
    SPR_setAnimAndFrame(fighter->sprite, 0, 0);
    sprite_set_definition(fighter->ball, fighter_move(1, 701)->sprite);
    SPR_setAnimAndFrame(fighter->ball, 0, 0);
    place(fighter);
    place_ball(fighter);
}

static int low_strike(u16 state) {
    return state == 200 || state == 601 || state == 608 || (state >= 201 && state <= 206);
}

void fighter_hurt(Fighter *fighter, u16 tier, u16 attacker_state) {
    int low = fighter->state == 200 || fighter->state == 601 || fighter->state == 608
        || (fighter->state >= 201 && fighter->state <= 206)
        || (fighter->state >= 504 && fighter->state <= 506);
    int hurting = fighter->state == 501 || fighter->state == 502 || fighter->state == 503
        || fighter->state == 511 || fighter->state == 512 || fighter->state == 513;
    int overhead = air_attack(attacker_state) || low_strike(attacker_state)
        || attacker_state == 300 || attacker_state == 310 || attacker_state == 320;
    /* A hit in the jump, including an air attack, tumbles. A second hit knocks down. */
    if (fighter->state == 300 || fighter->state == 310 || fighter->state == 320 || air_attack(fighter->state)
        || airborne_special(fighter)) {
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
    /* A crouching or jumping strike on a standing fighter uses 511, 512 and 513. */
    if (overhead && !hurting) {
        if (tier == 2) {
            enter(fighter, 512);
            return;
        }
        if (tier == 3) {
            enter(fighter, 513);
            return;
        }
        enter(fighter, 511);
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
        if (p2->x >= STAGE_W - MARGIN_X) {
            p1->x = (s16)(p1->x - 1);
            p2->x = (s16)(STAGE_W - MARGIN_X);
        }
    }
    if (p1->x > p2->x) {
        p1->x = (s16)(p1->x + 1);
        p2->x = (s16)(p2->x - 1);
        if (p2->x <= MARGIN_X) {
            p2->x = MARGIN_X;
            p1->x = (s16)(p1->x + 1);
        }
        if (p1->x >= STAGE_W - MARGIN_X) {
            p2->x = (s16)(p2->x - 1);
            p1->x = (s16)(STAGE_W - MARGIN_X);
        }
    }
}

u16 fighter_frame_duration(const Fighter *fighter, u16 frame) {
    static const u8 shoryu_time[3][6] = {
        {6, 6, 6, 6, 6, 6},
        {7, 7, 10, 7, 7, 10},
        {7, 8, 15, 8, 8, 15},
    };

    if (fighter->state == 720 && frame < 6 && fighter->special_tier >= 1 && fighter->special_tier <= 3) {
        return shoryu_time[fighter->special_tier - 1][frame];
    }
    if (fighter->state == 700 && fighter->kind != 0 && fighter->special_tier >= 1 && fighter->special_tier <= 3) {
        /* RyuSSF2T char.ini uses 4, 5 and 6 ticks per pose for V1, V2 and V3. */
        return (u16)(3 + fighter->special_tier);
    }
    if (fighter->state == 710) {
        return frame < 2 ? 6 : (u16)(5 + fighter->special_tier);
    }
    /* 255 holds the frame until a transition changes the state. */
    return fighter->move->time[frame];
}

void fighter_update(Fighter *fighter, u16 joy, s16 mid, s16 other_x, u16 other_state, s16 other_energy, int round_over) {
    u16 pressed = joy & (u16)~fighter->previous;
    u16 released = fighter->previous & (u16)~joy;
    if (fighter->since_slot < 999) {
        fighter->since_slot++;
    }
    note_input(fighter, joy, pressed);
    fighter->previous = joy;
    read_special(fighter, pressed);
    follow_red(fighter);
    if (fighter->hitpause > 0) {
        fighter->hitpause--;
        if (fighter->hitpause == 0) {
            fighter->shaking = 0;
        }
        /* Light knock is (int)1.8, which is 1, times the attacker's facing. */
        if (fighter->hitpause == 1 && fighter->knock_armed) {
            fighter->hspeed = fighter->knock_hspeed;
            fighter->knock_armed = 0;
        }
        round_end(fighter, other_state, other_energy, round_over);
        projectile(fighter);
        place(fighter);
        return;
    }
    read_controls(fighter, joy, pressed, released, mid, other_x);
    round_end(fighter, other_state, other_energy, round_over);
    physics(fighter);
    u16 duration = fighter_frame_duration(fighter, fighter->frame);
    if (duration < 255 && fighter->timer >= duration) {
        step_anim(fighter);
    }
    projectile(fighter);
    place(fighter);
    fighter->timer++;
}
