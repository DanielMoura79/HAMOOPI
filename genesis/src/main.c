#include <genesis.h>

#include "bar_sp.h"
#include "hud_bar.h"
#include "input.h"
#include "clock.h"
#include "fight_debug.h"
#include "fighter.h"
#include "hit.h"
#include "life_bar.h"
#include "hit_spark.h"
#include "pips.h"
#include "portrait.h"
#include "ryu_moves.h"
#include "shadow.h"
#include "select.h"
#include "shadow_pal.h"
#include "spark.h"
#include "spark_pal.h"
#include "splash_fight.h"
#include "splash_round.h"
#include "splash_end.h"
#include "splash_win.h"
#include "stage.h"
#include "tpl.h"
#include "../../src/modules/round.h"

#define BAR_PX 120
#define BAR_TILES (BAR_PX / 8)
#define SPECIAL_TILES 7
/* Desktop energy pixels are y 12..25 of the 40-pixel bar. The wing is at y 2,
 * so its slot (local y 5..14) wraps row 1. */
#define LIFE_ROW 1
/* The special frame's hollow sits on this row, at the bottom of the 224-tall screen. */
#define SPECIAL_ROW 26
/* Desktop names are at y 25, under the life bar. Badges are at y 45, under the names. */
#define NAME_ROW 2
#define PIP_Y 28
/* play.c stores 99*60+59. The draw subtracts one frame, and 60 snaps to 0. */
#define CLOCK_START (99 * 60 + 59)
/* SETUP.ini default is 3 rounds. EndRoundT waits 500 frames before the next one. */
#define ROUND_TOTAL 3
#define END_ROUND_WAIT 500
/* play.c locks the pads until timer_rounds reaches 250. ROUND is 30..149, FIGHT is 150..249. */
#define INTRO_END 250
#define INTRO_ROUND 30
#define INTRO_FIGHT 150

static s16 round_time = CLOCK_START;
static int time_up;
static int round_now = 1;
static int wins_a;
static int wins_b;
static int final_timer;
static int match_over;
static u16 intro_frame;
static Sprite *splash;
static Sprite *round_mark;
static u16 round_shown;
static u16 result_shown;
static u16 banner_shown;
/* HitPauseKO is 500 ms. At 60 Hz that is 30 blanks before the KO pose. */
#define KO_HOLD 30
static u16 ko_hold;
static u8 ko_held;
static u8 ko_pose;
static Sprite *clock_tens;
static Sprite *clock_ones;
static Sprite *special_a;
static Sprite *special_b;
/* FadeVelocidade is 10. 255 reaches 0 in 26 steps, and the first veil is about 1/26. */
#define FADE_FRAMES 26
static u16 fade_pal[64];
static const u16 fade_black[64] = { 0 };
/* EndRoundSlowDown, in tenths. 600 is full speed. A KO stores 10, which becomes 15. */
#define SLOW_DONE 600
#define SLOW_ARM 10
#define SLOW_FLOOR 150
static u16 slow_tenths = SLOW_DONE;
static u16 pace_fps = 60;
static u16 pace;

/* Desktop sleeps 1000/Ctrl_FPS ms. Spread those logic frames across the 60 Hz blank. */
static int logic_due(void) {
    if (pace_fps >= 60) {
        pace = 0;
        return 1;
    }
    pace = (u16)(pace + pace_fps);
    if (pace < 60) {
        return 0;
    }
    pace = (u16)(pace - 60);
    return 1;
}

static void slow_tick(int final_now) {
    if (slow_tenths >= SLOW_DONE) {
        return;
    }
    if (slow_tenths == SLOW_ARM) {
        slow_tenths = SLOW_FLOOR;
    }
    if (final_now <= 50) {
        slow_tenths = (u16)(slow_tenths + 2);
    } else {
        slow_tenths = (u16)(slow_tenths + 10);
    }
    if (slow_tenths > SLOW_DONE) {
        slow_tenths = SLOW_DONE;
    }
    pace_fps = (u16)(slow_tenths / 10);
}

/* A KO or the round intro adds the frame back, so the later subtract leaves the clock still. */
static void clock_tick(int hold) {
    if (hold) {
        round_time++;
    } else if (round_time == 60) {
        round_time = 0;
    }
    if (round_time == 0) {
        time_up = 1;
    }
    if (round_time > 0) {
        round_time--;
    }
}

static void center_camera(Fighter *p1, Fighter *p2) {
    fighter_set_camera((STAGE_W - SCREEN_W) / 2);
    VDP_setHorizontalScroll(BG_B, (s16)(-((STAGE_W - SCREEN_W) / 2)));
    fighter_place(p1);
    fighter_place(p2);
}

static u16 start_was;

/* A new round refills energy. The special gauge stays where it was. */
static void begin_round(Fighter *p1, Fighter *p2) {
    s16 special_a = p1->special;
    s16 special_b = p2->special;
    final_timer = 0;
    time_up = 0;
    round_time = CLOCK_START;
    intro_frame = 0;
    slow_tenths = SLOW_DONE;
    pace_fps = 60;
    pace = 0;
    hit_clear();
    hit_spark_clear();
    ko_hold = 0;
    ko_held = 0;
    ko_pose = 0;
    fighter_init(p1, p1->sprite, p1->ball, p1->shadow, (STAGE_W / 2) - 80, 1, p1->channel);
    fighter_init(p2, p2->sprite, p2->ball, p2->shadow, (STAGE_W / 2) + 80, -1, p2->channel);
    p1->special = special_a;
    p2->special = special_b;
    center_camera(p1, p2);
    VDP_clearText(15, 4, 12);
    VDP_clearText(15, 6, 12);
    VDP_clearText(15, 8, 12);
    VDP_clearText(15, 10, 12);
}

/* The first end frame gives the round point. A draw skips ahead after 300 frames. */
static void round_flow(Fighter *p1, Fighter *p2) {
    int ended = hit_ko() || time_up;
    if (match_over || !ended) {
        return;
    }
    final_timer++;
    if (final_timer == 1) {
        int point = round_point_winner(p1->energy, p2->energy);
        if (point == 1) {
            wins_a++;
        }
        if (point == 2) {
            wins_b++;
        }
    }
    /* Time-over leaves both energies above 0, so that ending stays quiet. */
    if (final_timer == 30 && round_is_ko(p1->energy, p2->energy)) {
        SND_PCM4_startPlay(ko, sizeof(ko), SOUND_PCM_CH1, FALSE);
    }
    if (final_timer == 200 && p1->energy != p2->energy &&
        (round_point_is_perfect(p1->energy) || round_point_is_perfect(p2->energy))) {
        SND_PCM4_startPlay(perfect, sizeof(perfect), SOUND_PCM_CH1, FALSE);
    }
    if (p1->energy == p2->energy && final_timer > 300) {
        final_timer = END_ROUND_WAIT;
    }
    if (final_timer < END_ROUND_WAIT) {
        return;
    }
    round_now++;
    if (round_match_is_over(round_now, ROUND_TOTAL, wins_a, wins_b)) {
        match_over = 1;
        return;
    }
    begin_round(p1, p2);
}

/* Start begins another match from this result. The chosen names stay. */
static void draw_match(Fighter *p1, Fighter *p2, u16 joy) {
    u16 now = joy & BUTTON_START;
    int edge = now && !start_was;
    start_was = now;
    if (!match_over) {
        return;
    }
    if (!edge) {
        return;
    }
    wins_a = 0;
    wins_b = 0;
    round_now = 1;
    match_over = 0;
    begin_round(p1, p2);
}

/* ROUND 1-3 and FIGHT are the splash pictures, painted with palette 0. */
static void show_round_mark(void) {
    static const SpriteDefinition *art[3] = {
        &splash_round1, &splash_round2, &splash_round3
    };
    u16 which = 1;
    if (round_now == 2) {
        which = 2;
    }
    if (round_now >= 3) {
        which = 3;
    }
    if (which != round_shown) {
        sprite_set_definition(round_mark, art[which - 1]);
        SPR_setPosition(round_mark, 96, 44);
        round_shown = which;
        result_shown = 0;
        banner_shown = 0;
    }
    SPR_setVisibility(round_mark, VISIBLE);
}

/* Desktop draws the 300x100 result at (170, 190). The same sprite as ROUND holds it. */
static void show_result(int winner) {
    static const SpriteDefinition *art[3] = {
        &splash_p1win, &splash_p2win, &splash_draw
    };
    u16 which = winner == 0 ? 3 : (u16)winner;

    if (result_shown != which) {
        sprite_set_definition(round_mark, art[which - 1]);
        SPR_setPosition(round_mark, 80, 100);
        result_shown = which;
        round_shown = 0;
        banner_shown = 0;
    }
    SPR_setVisibility(round_mark, VISIBLE);
}

/* KO is frames 30..179. PERFECT is frames 200..379. The ROUND sprite holds one at a time. */
static void show_banner(const SpriteDefinition *def, s16 x, s16 y, u16 id) {
    if (banner_shown != id) {
        sprite_set_definition(round_mark, def);
        SPR_setPosition(round_mark, x, y);
        banner_shown = id;
        round_shown = 0;
        result_shown = 0;
    }
    SPR_setVisibility(round_mark, VISIBLE);
}

static void show_finish(Fighter *p1, Fighter *p2) {
    int perfect = p1->energy != p2->energy &&
        (round_point_is_perfect(p1->energy) || round_point_is_perfect(p2->energy));
    if (hit_ko() && final_timer >= 30 && final_timer < 180) {
        /* Desktop draws the 300x100 KO at (170, 120). The 128x56 cell sits on that center. */
        show_banner(&splash_ko, 96, 57, 1);
        return;
    }
    if (time_up && final_timer >= 30 && final_timer < 180) {
        /* Desktop draws the 300x100 TIME OVER at (170, 190). The 160x24 cell sits on that center. */
        show_banner(&splash_time_over, 80, 108, 4);
        return;
    }
    if (final_timer >= 200 && final_timer < 380 && p1->energy == p2->energy) {
        /* Desktop draws the 300x100 DRAW at (170, 190). A draw skips ahead after frame 300. */
        show_banner(&splash_draw, 80, 100, 3);
        return;
    }
    if (final_timer >= 200 && final_timer < 380 && perfect) {
        /* Desktop draws the 300x100 PERFECT at (170, 100). The 160x24 cell sits on that center. */
        show_banner(&splash_perfect, 80, 63, 2);
    }
}

static void announce_tick(void) {
    /* play.c arms the black veil when timer_rounds is 0, then the same frame starts clearing it. */
    if (intro_frame == 0) {
        PAL_fadeIn(0, 63, fade_pal, FADE_FRAMES, TRUE);
    }
    if (intro_frame < INTRO_END) {
        intro_frame++;
    }
    if (intro_frame == INTRO_ROUND && round_now == 1) {
        SND_PCM4_startPlay(round1, sizeof(round1), SOUND_PCM_CH1, FALSE);
    }
    if (intro_frame == INTRO_ROUND && round_now == 2) {
        SND_PCM4_startPlay(round2, sizeof(round2), SOUND_PCM_CH1, FALSE);
    }
    if (intro_frame == INTRO_ROUND && round_now == 3) {
        SND_PCM4_startPlay(round3, sizeof(round3), SOUND_PCM_CH1, FALSE);
    }
    if (intro_frame == INTRO_FIGHT) {
        SND_PCM4_startPlay(fight, sizeof(fight), SOUND_PCM_CH1, FALSE);
    }
}

static void draw_announce(void) {
    if (intro_frame >= INTRO_ROUND && intro_frame < INTRO_FIGHT) {
        SPR_setVisibility(splash, HIDDEN);
        if (intro_frame == INTRO_ROUND) {
            VDP_clearText(16, 12, 8);
        }
        show_round_mark();
        return;
    }
    SPR_setVisibility(round_mark, HIDDEN);
    if (intro_frame >= INTRO_FIGHT && intro_frame < INTRO_END) {
        SPR_setVisibility(splash, VISIBLE);
        return;
    }
    SPR_setVisibility(splash, HIDDEN);
    VDP_clearText(16, 12, 8);
}

/* Best of 3. Desktop draws two 40x40 badges per side at y 45 on the doubled HUD. */
static void show_marks(Sprite **marks) {
    u16 i;
    for (i = 0; i < 4; i++) {
        int got = i < 2 ? wins_a : wins_b;
        int slot = i < 2 ? (int)i : (int)i - 2;
        SPR_setVisibility(marks[i], got > slot ? VISIBLE : HIDDEN);
    }
}

static void draw_clock(void) {
    int shown = round_time / 60;
    int tens = shown / 10;
    int ones;
    if (tens > 9) {
        tens = 9;
    }
    ones = shown - tens * 10;
    SPR_setFrame(clock_tens, (s16)tens);
    SPR_setFrame(clock_ones, (s16)ones);
}

static void draw_time_result(s16 energy_a, s16 energy_b) {
    int winner = round_point_winner(energy_a, energy_b);

    if (winner == 1) {
        VDP_drawText("P1 WIN", 17, 6);
    }
    if (winner == 2) {
        VDP_drawText("P2 WIN", 17, 6);
    }
}

/* Numpad 8, 9, 6, 3, 2, 1, 4, 7 are frames 0 through 7. */
static Sprite *held_dir[2];
static Sprite *held_btn[2][6];
static const u16 attack_btn[6] = {
    BUTTON_A, BUTTON_B, BUTTON_C, BUTTON_X, BUTTON_Y, BUTTON_Z
};

static s16 held_direction(u16 joy) {
    int up = (joy & BUTTON_UP) != 0;
    int down = (joy & BUTTON_DOWN) != 0;
    int left = (joy & BUTTON_LEFT) != 0;
    int right = (joy & BUTTON_RIGHT) != 0;
    if (up && right) {
        return 1;
    }
    if (up && left) {
        return 7;
    }
    if (down && right) {
        return 3;
    }
    if (down && left) {
        return 5;
    }
    if (up) {
        return 0;
    }
    if (right) {
        return 2;
    }
    if (down) {
        return 4;
    }
    if (left) {
        return 6;
    }
    return -1;
}

static void draw_held(u16 joy1, u16 joy2) {
    const u16 joy[2] = {joy1, joy2};
    u16 player;
    u16 button;
    for (player = 0; player < 2; player++) {
        s16 frame = held_direction(joy[player]);
        if (frame < 0) {
            SPR_setVisibility(held_dir[player], HIDDEN);
        } else {
            SPR_setFrame(held_dir[player], frame);
            SPR_setVisibility(held_dir[player], VISIBLE);
        }
        for (button = 0; button < 6; button++) {
            int down = (joy[player] & attack_btn[button]) != 0;
            SPR_setVisibility(held_btn[player][button], down ? VISIBLE : HIDDEN);
        }
    }
}

static u16 meter_width(s16 value, u16 width) {
    if (value <= 0) {
        return 0;
    }
    return value >= 1000 ? width : (u16)(((u32)value * width) / 1000);
}

/* Bars use the same tile patterns on both sides, with P1 flipped toward the clock. */
static u32 fill_mask(u16 width, u16 tile) {
    u16 start = tile * 8;
    if (width <= start) {
        return 0;
    }
    if (width >= start + 8) {
        return 0xFFFFFFFFUL;
    }
    return 0xFFFFFFFFUL << ((start + 8 - width) * 4);
}

static u16 life_front_shown[2] = { 0xFFFF, 0xFFFF };
static u16 life_red_shown[2] = { 0xFFFF, 0xFFFF };

static void draw_bar(const Fighter *fighter, u16 column, u16 first_tile, bool from_left) {
    u16 front = meter_width(fighter->energy, BAR_PX);
    u16 red = meter_width(fighter->red_energy, BAR_PX);
    u16 previous_front = life_front_shown[from_left];
    u16 previous_red = life_red_shown[from_left];
    u16 row[BAR_TILES];

    if (front == previous_front && red == previous_red) {
        return;
    }
    life_front_shown[from_left] = front;
    life_red_shown[from_left] = red;
    for (u16 i = 0; i < BAR_TILES; i++) {
        u32 front_mask = fill_mask(front, i);
        u32 red_mask = fill_mask(red, i) & ~front_mask;
        if (previous_front != 0xFFFF) {
            u32 old_front = fill_mask(previous_front, i);
            u32 old_red = fill_mask(previous_red, i) & ~old_front;
            if (front_mask == old_front && red_mask == old_red) {
                continue;
            }
        }
        const u32 life_color[8] = {
            0x99999999, 0x88888888, 0xBBBBBBBB, 0xBBBBBBBB,
            0x22222222, 0x22222222, life_front[i], 0x11111111
        };
        const u32 damage_color[8] = {
            life_red[i], 0x77777777, 0x33333333, 0x33333333,
            0x33333333, 0x11111111, 0x11111111, 0xEEEEEEEE
        };
        u32 tile[8];
        for (u16 y = 0; y < 8; y++) {
            tile[y] = (life_color[y] & front_mask) |
                      (damage_color[y] & red_mask) |
                      (0xEEEEEEEEUL & ~(front_mask | red_mask));
        }
        VDP_loadTileData(tile, first_tile + i, 1, CPU);
    }

    if (previous_front == 0xFFFF) {
        for (u16 i = 0; i < BAR_TILES; i++) {
            u16 x = from_left ? i : BAR_TILES - 1 - i;
            row[x] = TILE_ATTR_FULL(PAL0, TRUE, FALSE, !from_left, first_tile + i);
        }
        VDP_setTileMapDataRow(BG_A, row, LIFE_ROW, column, BAR_TILES, CPU);
    }
}

static void load_special_tile(u16 index, u32 mask) {
    const u32 colors[8] = {
        0xAAAAAAAA, 0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC,
        0xCCCCCCCC, 0xCCCCCCCC, 0xCCCCCCCC, 0xEEEEEEEE
    };
    u32 tile[8];
    for (u16 y = 0; y < 8; y++) {
        tile[y] = colors[y] & mask;
    }
    VDP_loadTileData(tile, index, 1, CPU);
}

/* Desktop's three stock marks change at 333, 666, and 999. */
static u16 special_stock(s16 value) {
    if (value >= 999) {
        return 3;
    }
    if (value >= 666) {
        return 2;
    }
    if (value >= 333) {
        return 1;
    }
    return 0;
}

static u16 special_shown[2] = { 0xFFFF, 0xFFFF };

static void draw_special(const Fighter *fighter, u16 origin, u16 tile, bool from_left, Sprite *digit) {
    u16 width = meter_width(fighter->special, SPECIAL_TILES * 8);
    u16 whole = width / 8;
    u16 row[SPECIAL_TILES];
    u16 edge = tile + 1 + from_left;
    SPR_setFrame(digit, (s16)special_stock(fighter->special));
    if (width == special_shown[from_left]) {
        return;
    }
    special_shown[from_left] = width;
    if (width % 8) {
        load_special_tile(edge, fill_mask(width, whole));
    }
    for (u16 i = 0; i < SPECIAL_TILES; i++) {
        u16 index = i < whole ? tile : (i == whole && width % 8 ? edge : 0);
        u16 x = from_left ? i : SPECIAL_TILES - 1 - i;
        row[x] = TILE_ATTR_FULL(PAL0, TRUE, FALSE, !from_left, index);
    }
    VDP_setTileMapDataRow(BG_A, row, SPECIAL_ROW, origin, SPECIAL_TILES, CPU);
}

/* char.ini Info Name. Desktop draws it at (48, 25) and right-aligned at x 592. */
static char picked_a[16];
static char picked_b[16];
static u16 picked_slot_a;
static u16 picked_slot_b;
static u16 picked_stage;
static const SpriteDefinition *const hud_portraits[] = { &tpl_face, &portrait_hd, &portrait };

static u8 picked_kind(u16 slot) {
    return slot == 0 ? 0 : 1;
}

static void draw_one_name(const char *name, bool from_right) {
    u16 column = from_right ? 37 - strlen(name) : 3;
    VDP_drawText(name, column, NAME_ROW);
}

static void draw_names(void) {
    draw_one_name(picked_a, 0);
    draw_one_name(picked_b, 1);
}

static void present_fight(const Fighter *p1, const Fighter *p2, bool stepped) {
    fight_debug_draw(p1, p2);
    SPR_update();
    SYS_doVBlankProcess();
    fight_debug_presented(stepped);
}

int main(bool hard) {
    Fighter p1;
    Fighter p2;
    Sprite *s1;
    Sprite *s2;
    Sprite *b1;
    Sprite *b2;
    Sprite *k1;
    Sprite *k2;
    Sprite *h1;
    Sprite *h2;
    Sprite *face2;
    Sprite *frame2;
    Sprite *marks[4];
    static const s16 pip_x[4] = { 2, 23, 297, 276 };
    u16 pip_i;
    const RyuMove *idle_a;
    const RyuMove *idle_b;
    const RyuMove *shot;
    u8 kind_a;
    u8 kind_b;
    u16 bar_base;
    u16 joy1;
    u16 joy2;
    const Image *chosen;

    (void)hard;
    select_run(picked_a, picked_b, &picked_slot_a, &picked_slot_b, &picked_stage);

    SYS_disableInts();
    VDP_init();
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(TRUE);
    VDP_setBackgroundColor(0);
    Z80_loadDriver(Z80_DRIVER_PCM4, TRUE);
    chosen = &stage;
    if (picked_stage == 1) {
        chosen = &stage_bg2;
    }
    if (picked_stage == 2) {
        chosen = &stage_guile;
    }
    VDP_drawImageEx(BG_B, chosen, TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, TRUE, FALSE);
    VDP_setBackgroundColor(16);
    PAL_setColor(1, RGB24_TO_VDPCOLOR(0xC02020));
    PAL_setColor(2, RGB24_TO_VDPCOLOR(0xF0D040));
    PAL_setColor(12, RGB24_TO_VDPCOLOR(0x66CCFF));
    PAL_setColor(SHADOW_COLOR_INDEX, RGB24_TO_VDPCOLOR(SHADOW_RGB));
    /* FIGHT outline. Palette 0 index 14 was free. */
    PAL_setColor(14, RGB24_TO_VDPCOLOR(0x000000));
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFFFFF));
    {
        u16 color_i;
        for (color_i = 0; color_i < SPARK_RGB_COUNT; color_i++) {
            PAL_setColor((u16)(SPARK_COLOR_BASE + color_i), RGB24_TO_VDPCOLOR(spark_rgb[color_i]));
        }
    }
    bar_base = TILE_USER_INDEX + chosen->tileset->numTile;
    load_special_tile(bar_base + 2 * LIFE_TILES, 0xFFFFFFFFUL);
    /* Reserve three shared collision marker tiles above the stage and the meters. */
    SPR_initEx(1130 - FIGHT_DEBUG_TILES);
    fight_debug_init(bar_base + 2 * LIFE_TILES + 3);
    /* Desktop draws the 400x150 splash at (120, 100). The 160x48 cell sits on that center. */
    splash = SPR_addSprite(&splash_fight, 80, 58, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    SPR_setVisibility(splash, HIDDEN);
    /* Desktop draws the 300x210 round splash at (170, 80). The 128x96 cell sits on that center. */
    round_mark = SPR_addSprite(&splash_round1, 96, 44, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    SPR_setVisibility(round_mark, HIDDEN);
    round_shown = 1;
    kind_a = picked_kind(picked_slot_a);
    kind_b = picked_kind(picked_slot_b);
    idle_a = fighter_move(kind_a, 100);
    idle_b = fighter_move(kind_b, 100);
    shot = fighter_move(1, 701);
    /* The Ryu portraits share the fight palette. Template adds portrait colors in its unused entries. */
    PAL_setPalette(PAL2, fighter_move(1, 100)->sprite->palette->data, DMA);
    if (kind_a == 0 || kind_b == 0) {
        PAL_setPalette(PAL3, tpl_face.palette->data, DMA);
        /* The fireball sheet uses the upper half of PAL3, above CharTemplate's colors. */
        PAL_setColors(PAL3 * 16 + 8, shot->sprite->palette->data + 8, 8, DMA);
    } else {
        PAL_setPalette(PAL3, shot->sprite->palette->data, DMA);
    }
    PAL_getColors(0, fade_pal, 64);
    PAL_setColors(0, fade_black, 64, CPU);
    /* Win marks sit on the rings. Added first so both sit in front of the fight. */
    for (pip_i = 0; pip_i < 4; pip_i++) {
        marks[pip_i] = SPR_addSprite(&pip_win, pip_x[pip_i], PIP_Y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        SPR_setVisibility(marks[pip_i], HIDDEN);
    }
    for (pip_i = 0; pip_i < 4; pip_i++) {
        SPR_addSprite(&pip_mold, pip_x[pip_i], PIP_Y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    }
    /* Separate both digits across the 32-pixel gap between the bars. */
    clock_tens = SPR_addSprite(&clock, 144, 2, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    clock_ones = SPR_addSprite(&clock, 160, 2, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    SPR_setAnim(clock_tens, 0);
    SPR_setAnim(clock_ones, 0);
    /* Special stocks sit on the frame knobs. Desktop draws spr_num at (10, 449) and (614, 449). */
    special_a = SPR_addSprite(&clock, 0, 204, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    special_b = SPR_addSprite(&clock, 304, 204, TILE_ATTR(PAL2, TRUE, FALSE, FALSE));
    SPR_setAnim(special_a, 0);
    SPR_setAnim(special_b, 0);
    /* Special bezels align with the fill on tile row 26. */
    SPR_addSprite(&bar_sp, 0, 204, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    frame2 = SPR_addSprite(&bar_sp, 240, 204, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    SPR_setHFlip(frame2, TRUE);
    /* Portraits. Desktop draws them at (5, 5) and (602, 5). */
    SPR_addSprite(hud_portraits[picked_slot_a], 2, 2,
                  TILE_ATTR(kind_a == 0 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
    face2 = SPR_addSprite(hud_portraits[picked_slot_b], 302, 2,
                          TILE_ATTR(kind_b == 0 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
    SPR_setHFlip(face2, TRUE);
    /* Both bezels leave a four-pixel border around their 120-pixel fill. */
    SPR_addSprite(&hud_bar_l, 20, 4, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    SPR_addSprite(&hud_bar_r, 172, 4, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    /* Live pad. Desktop draws these icons in the input history. */
    {
        static const s16 dir_x[2] = { 16, 290 };
        static const s16 btn_x[2][6] = {
            { 32, 48, 64, 80, 96, 112 },
            { 274, 258, 242, 226, 210, 194 }
        };
        u16 player;
        u16 button;
        for (player = 0; player < 2; player++) {
            held_dir[player] = SPR_addSprite(&input, dir_x[player], 184, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            SPR_setAnim(held_dir[player], 0);
            SPR_setVisibility(held_dir[player], HIDDEN);
            for (button = 0; button < 6; button++) {
                held_btn[player][button] = SPR_addSprite(&input, btn_x[player][button], 184,
                                                        TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
                SPR_setAnim(held_btn[player][button], 0);
                SPR_setFrame(held_btn[player][button], (s16)(8 + button));
                SPR_setVisibility(held_btn[player][button], HIDDEN);
            }
        }
    }
    /* Sparks are next, still in front of the fighters. */
    k1 = SPR_addSprite(&spark_991, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    k2 = SPR_addSprite(&spark_991, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    hit_spark_init(k1, k2);
    s1 = SPR_addSprite(idle_a->sprite, 0, 0, TILE_ATTR(kind_a == 0 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
    s2 = SPR_addSprite(idle_b->sprite, 0, 0, TILE_ATTR(kind_b == 0 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
    b1 = SPR_addSprite(shot->sprite, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    b2 = SPR_addSprite(shot->sprite, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    /* Added last so the shadows sit behind the fighters. */
    h1 = SPR_addSprite(&shadow_100, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    h2 = SPR_addSprite(&shadow_100, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    p1.kind = kind_a;
    p2.kind = kind_b;
    fighter_init(&p1, s1, b1, h1, (STAGE_W / 2) - 80, 1, SOUND_PCM_CH1);
    fighter_init(&p2, s2, b2, h2, (STAGE_W / 2) + 80, -1, SOUND_PCM_CH2);
    center_camera(&p1, &p2);
    SYS_enableInts();
    draw_names();

    while (TRUE) {
        joy1 = JOY_readJoypad(JOY_1);
        joy2 = JOY_readJoypad(JOY_2);
        fight_debug_poll(joy1, joy2);
        joy1 = fight_debug_pad(joy1);
        joy2 = fight_debug_pad(joy2);
        u16 match_buttons = joy1 | joy2;
        if (ko_hold > 0) {
            ko_hold--;
            present_fight(&p1, &p2, FALSE);
            continue;
        }
        if (!logic_due()) {
            present_fight(&p1, &p2, FALSE);
            continue;
        }
        slow_tick(final_timer);
        announce_tick();
        clock_tick(hit_ko() || intro_frame < INTRO_END);
        hit_resolve(&p1, &p2);
        if (hit_ko() && !ko_held) {
            ko_held = 1;
            ko_pose = 1;
            ko_hold = KO_HOLD;
            continue;
        }
        if (ko_pose) {
            hit_finish_ko(&p1, &p2);
            ko_pose = 0;
        }
        if (hit_ko() && slow_tenths >= SLOW_DONE) {
            slow_tenths = SLOW_ARM;
            pace = 0;
        }
        if (hit_ko() || time_up || intro_frame < INTRO_END) {
            joy1 = 0;
            joy2 = 0;
        }
        {
            s16 x1 = p1.x;
            s16 x2 = p2.x;
            s16 mid = (s16)((x1 + x2) / 2);
            int round_over = hit_ko() || time_up;
            fighter_shake_prepare(&p1, &p2);
            fighter_update(&p1, joy1, mid, x2, p2.state, p2.energy, round_over);
            fighter_limit_gap(&p1, p2.x);
            fighter_update(&p2, joy2, mid, x1, p1.state, p1.energy, round_over);
            fighter_limit_gap(&p2, p1.x);
            {
                s16 cam;
                mid = (s16)((p1.x + p2.x) / 2);
                cam = (s16)(mid - (SCREEN_W / 2));
                if (cam < 0) {
                    cam = 0;
                }
                if (cam > STAGE_W - SCREEN_W) {
                    cam = (s16)(STAGE_W - SCREEN_W);
                }
                fighter_set_camera(cam);
                VDP_setHorizontalScroll(BG_B, (s16)(-cam));
                fighter_place(&p1);
                fighter_place(&p2);
                /* P2's shadow art follows P1's side. The anchor still uses P2's lado. */
                fighter_shadow_place(&p1, p1.lado < 0);
                fighter_shadow_place(&p2, p1.lado > 0);
                hit_spark_place(cam);
            }
        }
        round_flow(&p1, &p2);
        draw_match(&p1, &p2, match_buttons);
        show_marks(marks);
        draw_bar(&p1, 3, bar_base, FALSE);
        draw_bar(&p2, 22, bar_base + LIFE_TILES, TRUE);
        draw_clock();
        draw_announce();
        if (match_over) {
            show_result(round_match_winner(wins_a, wins_b));
        } else {
            show_finish(&p1, &p2);
        }
        draw_special(&p1, 2, bar_base + 2 * LIFE_TILES, TRUE, special_a);
        draw_special(&p2, 31, bar_base + 2 * LIFE_TILES, FALSE, special_b);
        if (time_up && !hit_ko()) {
            draw_time_result(p1.energy, p2.energy);
        }
        draw_held(fight_debug_pad(JOY_readJoypad(JOY_1)), fight_debug_pad(JOY_readJoypad(JOY_2)));
        present_fight(&p1, &p2, TRUE);
    }

    return 0;
}
