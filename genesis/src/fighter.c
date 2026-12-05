#include "fighter.h"

#include "ryu_moves.h"

/* Feet stay on this row. Speeds from char.ini: pixels, or tenths of a pixel. */
#define FLOOR_Y 168
#define FLOOR_TENTH (FLOOR_Y * 10)
#define MARGIN_X 30
#define SCREEN_W 320

static Sprite *sprite;
static const RyuMove *move;
static u16 state;
static u16 frame;
static u16 timer;
static u16 previous;
static s16 x;
static s16 y_tenth;
static s16 hspeed;
static s16 v_tenth;
static u16 gravity;
static s8 lado;

static const u16 next_state[][2] = {
        {101, 100},
        {603, 310},
        {604, 300},
        {605, 320},
        {606, 100},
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

static void place(void) {
    SPR_setHFlip(sprite, lado < 0);
    SPR_setPosition(sprite,
                    x - (s16)move->anchor_x,
                    (s16)(y_tenth / 10) - (s16)move->anchor_y);
}

static void enter(u16 id) {
    move = find_move(id);
    state = id;
    frame = 0;
    timer = 0;
    hspeed = move->hspeed;
    v_tenth = move->vspeed_tenth;
    gravity = move->gravity_tenth;
    if (lado < 0) {
        hspeed = (s16)(-hspeed);
    }
    SPR_setDefinition(sprite, move->sprite);
    SPR_setAnimAndFrame(sprite, 0, 0);
    place();
}

static void read_controls(u16 joy) {
    u16 pressed = joy & (u16)~previous;
    u16 released = previous & (u16)~joy;
    previous = joy;

    if ((state == 100 || state == 410 || state == 420 || state == 101) && (pressed & BUTTON_A)) {
        enter(101);
    }
    if (state == 100 && lado == 1 && (joy & BUTTON_LEFT)) {
        enter(410);
    }
    if (state == 100 && lado == -1 && (joy & BUTTON_RIGHT)) {
        enter(410);
    }
    if (state == 100 && lado == 1 && (joy & BUTTON_RIGHT)) {
        enter(420);
    }
    if (state == 100 && lado == -1 && (joy & BUTTON_LEFT)) {
        enter(420);
    }
    if (state == 410 && lado == 1 && (joy & BUTTON_UP) && (joy & BUTTON_LEFT) && !(joy & BUTTON_RIGHT)) {
        enter(603);
    }
    if (state == 410 && lado == -1 && (joy & BUTTON_UP) && (joy & BUTTON_RIGHT) && !(joy & BUTTON_LEFT)) {
        enter(603);
    }
    if (state == 100 && (joy & BUTTON_UP) && !(joy & BUTTON_LEFT) && !(joy & BUTTON_RIGHT)) {
        enter(604);
    }
    if (state == 420 && lado == -1 && (joy & BUTTON_UP) && (joy & BUTTON_LEFT) && !(joy & BUTTON_RIGHT)) {
        enter(605);
    }
    if (state == 420 && lado == 1 && (joy & BUTTON_UP) && (joy & BUTTON_RIGHT) && !(joy & BUTTON_LEFT)) {
        enter(605);
    }
    if ((state == 300 || state == 310 || state == 320) && y_tenth >= FLOOR_TENTH && v_tenth >= 0) {
        enter(606);
    }
    if (state == 410 && lado == 1 && (released & BUTTON_LEFT)) {
        enter(100);
    }
    if (state == 410 && lado == -1 && (released & BUTTON_RIGHT)) {
        enter(100);
    }
    if (state == 420 && lado == 1 && (released & BUTTON_RIGHT)) {
        enter(100);
    }
    if (state == 420 && lado == -1 && (released & BUTTON_LEFT)) {
        enter(100);
    }
}

static void physics(void) {
    if (hspeed != 0) {
        x = (s16)(x + hspeed);
        if (x < MARGIN_X) {
            x = MARGIN_X;
        }
        if (x > SCREEN_W - MARGIN_X) {
            x = (s16)(SCREEN_W - MARGIN_X);
        }
    }
    if (v_tenth != 0) {
        y_tenth = (s16)(y_tenth + v_tenth);
        if (y_tenth >= FLOOR_TENTH) {
            y_tenth = FLOOR_TENTH;
            hspeed = 0;
            v_tenth = 0;
            gravity = 0;
        }
    }
    if (gravity != 0) {
        v_tenth = (s16)(v_tenth + (s16)gravity);
    }
    if (state == 100) {
        hspeed = 0;
        v_tenth = 0;
    }
}

static void step_anim(void) {
    u16 dest;
    timer = 0;
    frame++;
    if (frame < move->frames) {
        SPR_setFrame(sprite, frame);
        return;
    }
    dest = state_after(state);
    if (dest != state) {
        enter(dest);
        return;
    }
    frame = 0;
    SPR_setFrame(sprite, 0);
}

void fighter_init(Sprite *ryu) {
    sprite = ryu;
    x = 160;
    y_tenth = FLOOR_TENTH;
    lado = 1;
    previous = 0;
    move = find_move(100);
    state = 100;
    frame = 0;
    timer = 0;
    hspeed = 0;
    v_tenth = 0;
    gravity = 0;
    SPR_setDefinition(sprite, move->sprite);
    SPR_setAnimAndFrame(sprite, 0, 0);
    place();
}

void fighter_update(u16 joy) {
    read_controls(joy);
    physics();
    if (timer >= move->time[frame]) {
        step_anim();
    }
    place();
    timer++;
}

u16 fighter_state(void) {
    return state;
}
