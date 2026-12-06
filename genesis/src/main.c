#include "../../src/backend/genesis/platform_genesis.h"
#include "../../src/backend/genesis/fight_audio.h"

#include "bar_sp.h"
#include "hud_bar.h"
#include "input.h"
#include "clock.h"
#include "fight_debug.h"
#include "../../src/backend/genesis/fight_view.h"
#include "../../src/core/combat/match.h"
#include "../../src/core/combat/fighter.h"
#include "../../src/core/combat/fight_input.h"
#include "../../src/core/combat/fight_motion.h"
#include "../../src/presentation/match_display.h"
#include "../../src/presentation/combat_pose.h"
#include "../../src/game_data/combat/rom_roster.h"
#include "life_bar.h"
#include "../../src/backend/genesis/hit_spark.h"
#include "pips.h"
#include "portrait.h"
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
static MatchState match;
static MatchSettings settings;
static MatchRules rules;
static MatchSetup setup = {0, MATCH_KO_FREEZE_TICKS, 0, FIGHT_DEFAULT_GAP, {0, 0}, {0, 0}};
static FightMoveset selected_moves[2];
static Sprite *splash;
static Sprite *round_mark;
static MatchBanner banner_shown;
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

static void draw_fighters(const FighterRead *p1, const FighterRead *p2) {
    s16 cam = combat_camera_follow(p1->x, p2->x, setup.arena->width, SCREEN_W);
    fight_view_set_camera(cam);
    platform_genesis_scroll(cam);
    fight_view_place(0, p1);
    fight_view_place(1, p2);
    /* P2's shadow art follows P1's side. */
    fight_view_place_shadow(0, p1, p1->facing < 0);
    fight_view_place_shadow(1, p2, p1->facing > 0);
    hit_spark_place(cam);
}

static void reset_round_view(const FighterRead *p1, const FighterRead *p2) {
    slow_tenths = SLOW_DONE;
    pace_fps = 60;
    pace = 0;
    hit_spark_clear();
    draw_fighters(p1, p2);
    VDP_clearText(15, 4, 12);
    VDP_clearText(15, 6, 12);
    VDP_clearText(15, 8, 12);
    VDP_clearText(15, 10, 12);
}

static void draw_announce(void) {
    static const SpriteDefinition *const art[] = {
        NULL, &splash_round1, &splash_round2, &splash_round3, NULL,
        &splash_ko, &splash_time_over, &splash_perfect, &splash_draw, &splash_p1win, &splash_p2win
    };
    static const s16 x[] = {0, 96, 96, 96, 0, 96, 80, 80, 80, 80, 80};
    static const s16 y[] = {0, 44, 44, 44, 0, 57, 108, 63, 100, 100, 100};
    u8 cue;
    if (!match_display_announcement(&match, &banner_shown, &cue)) {
        return;
    }
    MatchBanner banner = banner_shown;
    bool extra_round = banner == MATCH_BANNER_ROUND3 && match.round > 3;
    if (match.round > 3) {
        VDP_clearText(16, 8, 8);
        if (extra_round) {
            VDP_drawText(match.round == 4 ? "ROUND 4" : "ROUND 5", 16, 8);
            cue = SOUND_CUE_COUNT;
        }
    }
    if (cue != SOUND_CUE_COUNT) {
        fight_play_sound(cue, SOUND_PCM_CH1);
    }
    SPR_setVisibility(splash, banner == MATCH_BANNER_FIGHT ? VISIBLE : HIDDEN);
    SPR_setVisibility(round_mark, art[banner] && !extra_round ? VISIBLE : HIDDEN);
    if (art[banner] && !extra_round) {
        sprite_set_definition(round_mark, art[banner]);
        SPR_setPosition(round_mark, x[banner], y[banner]);
    }
}

static void show_marks(Sprite **marks, u16 count) {
    u16 i;
    for (i = 0; i < count; i++) {
        SPR_setVisibility(marks[i], match.wins[0] > i ? VISIBLE : HIDDEN);
        SPR_setVisibility(marks[count + i], match.wins[1] > i ? VISIBLE : HIDDEN);
    }
}

static void draw_clock(void) {
    int shown = match.clock / MATCH_TICKS_PER_SECOND;
    int tens = shown / 10;
    int ones;
    if (tens > 9) {
        tens = 9;
    }
    ones = shown - tens * 10;
    SPR_setFrame(clock_tens, (s16)tens);
    SPR_setFrame(clock_ones, (s16)ones);
}

static void draw_time_result(void) {
    if (match.round_winner == 1) {
        VDP_drawText("P1 WIN", 17, 6);
    }
    if (match.round_winner == 2) {
        VDP_drawText("P2 WIN", 17, 6);
    }
}

/* Numpad 8, 9, 6, 3, 2, 1, 4, 7 are frames 0 through 7. */
static Sprite *held_dir[2];
static Sprite *held_btn[2][FIGHT_ATTACK_COUNT];
static void draw_held(u16 joy1, u16 joy2) {
    const u16 joy[2] = {platform_genesis_combat_input(joy1), platform_genesis_combat_input(joy2)};
    u16 player;
    u16 button;
    for (player = 0; player < 2; player++) {
        static const u8 direction_frames[10] = {0, 5, 4, 3, 6, 0, 2, 7, 0, 1};
        u8 direction = fight_input_direction(joy[player]);
        if (!direction) {
            SPR_setVisibility(held_dir[player], HIDDEN);
        } else {
            SPR_setFrame(held_dir[player], direction_frames[direction]);
            SPR_setVisibility(held_dir[player], VISIBLE);
        }
        for (button = 0; button < FIGHT_ATTACK_COUNT; button++) {
            int down = (joy[player] & fight_attack_buttons[button]) != 0;
            SPR_setVisibility(held_btn[player][button], down ? VISIBLE : HIDDEN);
        }
    }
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

static void draw_bar(const FighterRead *fighter, u16 column, u16 first_tile, bool from_left) {
    u16 front = match_display_meter_width(fighter->energy, BAR_PX, MAX_ENERGY);
    u16 red = match_display_meter_width(fighter->red_energy, BAR_PX, MAX_ENERGY);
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

static u16 special_shown[2] = { 0xFFFF, 0xFFFF };

static void draw_special(const FighterRead *fighter, u16 origin, u16 tile, bool from_left, Sprite *digit) {
    u16 width = match_display_meter_width(fighter->special, SPECIAL_TILES * 8, MAX_SPECIAL);
    u16 whole = width / 8;
    u16 row[SPECIAL_TILES];
    u16 edge = tile + 1 + from_left;
    SPR_setFrame(digit, (s16)match_display_special_stock(fighter->special));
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

/* char.lua Info Name. Desktop draws it at (48, 25) and right-aligned at x 592. */
static char picked_a[16];
static char picked_b[16];
static u16 picked_slot_a;
static u16 picked_slot_b;
static u16 picked_stage;
#define HUD_PORTRAIT(name, kind, mini, portrait, hud) &hud,
static const SpriteDefinition *const hud_portraits[] = { CATALOG_FIGHTERS(HUD_PORTRAIT) };
#undef HUD_PORTRAIT
#define STAGE_ART(name, art, x, y, snes_x, snes_y) &art,
static const Image *const stages[] = { CATALOG_STAGES(STAGE_ART) };
#undef STAGE_ART

static void draw_one_name(const char *name, bool from_right) {
    u16 column = from_right ? 37 - strlen(name) : 3;
    VDP_drawText(name, column, NAME_ROW);
}

static void draw_names(void) {
    draw_one_name(picked_a, 0);
    draw_one_name(picked_b, 1);
}

static void present_fight(const FighterRead *p1, const FighterRead *p2, bool stepped) {
    fight_debug_draw(&match, p1, p2);
    platform_genesis_present();
    fight_debug_presented(stepped);
}

static void play_match(void) {
    Fighter p1;
    Fighter p2;
    FighterRead reading[2];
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
    Sprite *marks[6];
    u16 pip_count;
    u16 pip_i;
    const SpriteDefinition *idle_a;
    const SpriteDefinition *idle_b;
    const SpriteDefinition *shot;
    u8 kind_a;
    u8 kind_b;
    u16 bar_base;
    u16 joy1;
    u16 joy2;
    u16 start_was = 0;
    const Image *chosen;

    if (!select_run(picked_a, picked_b, &picked_slot_a, &picked_slot_b, &picked_stage, &settings)) {
        return;
    }
    rules = match_best_of_three;
    setup.arena = &console_stage_arenas[picked_stage];
    match_settings_apply(&settings, &rules, &setup);
    pip_count = round_wins_needed(rules.round_limit);

    platform_genesis_begin_scene(TRUE, FALSE);
    platform_genesis_audio_init();
    chosen = stages[picked_stage];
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
    banner_shown = MATCH_BANNER_NONE;
    kind_a = console_fighter_kind(picked_slot_a);
    kind_b = console_fighter_kind(picked_slot_b);
    idle_a = fight_view_sprite(kind_a, 100);
    idle_b = fight_view_sprite(kind_b, 100);
    shot = fight_view_sprite(1, 701);
    /* The Ryu portraits share the fight palette. Template adds portrait colors in its unused entries. */
    PAL_setPalette(PAL2, fight_view_sprite(1, 100)->palette->data, DMA);
    if (kind_a == 0 || kind_b == 0) {
        PAL_setPalette(PAL3, tpl_face.palette->data, DMA);
        /* The fireball sheet uses the upper half of PAL3, above CharTemplate's colors. */
        PAL_setColors(PAL3 * 16 + 8, shot->palette->data + 8, 8, DMA);
    } else {
        PAL_setPalette(PAL3, shot->palette->data, DMA);
    }
    PAL_getColors(0, fade_pal, 64);
    PAL_setColors(0, fade_black, 64, CPU);
    /* Win marks sit on the rings. Added first so both sit in front of the fight. */
    for (pip_i = 0; pip_i < 2 * pip_count; pip_i++) {
        s16 offset = (pip_i % pip_count) * 21;
        s16 x = pip_i < pip_count ? 2 + offset : 297 - offset;
        marks[pip_i] = SPR_addSprite(&pip_win, x, PIP_Y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
        SPR_setVisibility(marks[pip_i], HIDDEN);
        SPR_addSprite(&pip_mold, x, PIP_Y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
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
        static const s16 btn_x[2][FIGHT_ATTACK_COUNT] = {
            { 32, 48, 64, 80, 96, 112 },
            { 274, 258, 242, 226, 210, 194 }
        };
        u16 player;
        u16 button;
        for (player = 0; player < 2; player++) {
            held_dir[player] = SPR_addSprite(&input, dir_x[player], 184, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
            SPR_setAnim(held_dir[player], 0);
            SPR_setVisibility(held_dir[player], HIDDEN);
            for (button = 0; button < FIGHT_ATTACK_COUNT; button++) {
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
    s1 = SPR_addSprite(idle_a, 0, 0, TILE_ATTR(kind_a == 0 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
    s2 = SPR_addSprite(idle_b, 0, 0, TILE_ATTR(kind_b == 0 ? PAL3 : PAL2, FALSE, FALSE, FALSE));
    b1 = SPR_addSprite(shot, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    b2 = SPR_addSprite(shot, 0, 0, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    /* Added last so the shadows sit behind the fighters. */
    h1 = SPR_addSprite(&shadow_100, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    h2 = SPR_addSprite(&shadow_100, 0, 0, TILE_ATTR(PAL0, FALSE, FALSE, FALSE));
    fight_view_bind(0, kind_a, s1, b1, h1);
    fight_view_bind(1, kind_b, s2, b2, h2);
    life_front_shown[0] = life_front_shown[1] = 0xFFFF;
    life_red_shown[0] = life_red_shown[1] = 0xFFFF;
    special_shown[0] = special_shown[1] = 0xFFFF;
    console_fighter_moveset(picked_slot_a, &selected_moves[0]);
    console_fighter_moveset(picked_slot_b, &selected_moves[1]);
    match_start_configured(&match, &rules, &setup, &p1, &p2, &selected_moves[0], &selected_moves[1]);
    match_read_fighters(&match, reading);
    reset_round_view(&reading[0], &reading[1]);
    platform_genesis_end_setup();
    draw_names();

    while (TRUE) {
        joy1 = platform_genesis_pad(JOY_1);
        joy2 = platform_genesis_pad(JOY_2);
        fight_debug_poll(joy1, joy2);
        joy1 = fight_debug_pad(joy1);
        joy2 = fight_debug_pad(joy2);
        u16 start = (joy1 | joy2) & BUTTON_START;
        u16 restart = start && !start_was;
        FightU8 events;
        start_was = start;
        MatchResultAction action = match_result_action(&match, restart, restart &&
            (((joy1 & (BUTTON_START | BUTTON_UP)) == (BUTTON_START | BUTTON_UP)) ||
             ((joy2 & (BUTTON_START | BUTTON_UP)) == (BUTTON_START | BUTTON_UP))));
        if (action == MATCH_RESULT_SELECT) {
            SPR_end();
            return;
        }
        if (action == MATCH_RESULT_REMATCH) {
            VDP_clearText(0, 25, 40);
            match_restart(&match);
            match_read_fighters(&match, reading);
            reset_round_view(&reading[0], &reading[1]);
        }
        if (match.phase == MATCH_KO_FREEZE) {
            if (match_step_read(&match, 0, 0, 1, reading) & MATCH_KO_RELEASED) {
                slow_tenths = SLOW_ARM;
                pace = 0;
            }
            present_fight(&reading[0], &reading[1], FALSE);
            continue;
        }
        if (!logic_due()) {
            present_fight(&reading[0], &reading[1], FALSE);
            continue;
        }
        if (match.phase == MATCH_RESULT) {
            slow_tick(match.phase_ticks + 1);
            if (match.end == MATCH_KO && slow_tenths >= SLOW_DONE) {
                slow_tenths = SLOW_ARM;
                pace = 0;
            }
        }
        if (match.phase == MATCH_INTRO && match.phase_ticks == 0) {
            PAL_fadeIn(0, 63, fade_pal, FADE_FRAMES, TRUE);
        }
        events = match_step_read(&match, platform_genesis_combat_input(joy1),
                                 platform_genesis_combat_input(joy2), 1, reading);
        if (match.phase == MATCH_KO_FREEZE) {
            present_fight(&reading[0], &reading[1], FALSE);
            continue;
        }
        if (events & MATCH_ROUND_STARTED) {
            reset_round_view(&reading[0], &reading[1]);
        } else if (events & MATCH_FIGHTERS_STEPPED) {
            fight_view_prepare(&reading[0], &reading[1]);
            draw_fighters(&reading[0], &reading[1]);
        }
        show_marks(marks, pip_count);
        draw_bar(&reading[0], 3, bar_base, FALSE);
        draw_bar(&reading[1], 22, bar_base + LIFE_TILES, TRUE);
        draw_clock();
        draw_announce();
        if (events & MATCH_FINISHED) {
            VDP_drawText("START: REMATCH  UP+START: SELECT", 4, 25);
        }
        draw_special(&reading[0], 2, bar_base + 2 * LIFE_TILES, TRUE, special_a);
        draw_special(&reading[1], 31, bar_base + 2 * LIFE_TILES, FALSE, special_b);
        if (match.end == MATCH_TIMEOUT) {
            draw_time_result();
        }
        draw_held(fight_debug_pad(platform_genesis_pad(JOY_1)), fight_debug_pad(platform_genesis_pad(JOY_2)));
        present_fight(&reading[0], &reading[1], events & MATCH_FIGHTERS_STEPPED);
    }

}

int main(bool hard) {
    u8 bytes[MATCH_SETTINGS_SAVE_SIZE];
    (void)hard;
    settings = console_match_defaults;
    platform_genesis_load_sram(bytes, sizeof(bytes));
    match_settings_decode(&settings, bytes);
    while (TRUE) {
        play_match();
    }
    return 0;
}
