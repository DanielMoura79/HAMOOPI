#include <stdio.h>

#include "audio.h"
#include "fight_view.h"
#include "portraits.h"
#include "match.h"
#include "fighter.h"
#include "match_display.h"
#include "combat_pose.h"
#include "fight_input.h"
#include "fight_motion.h"
#include "match_options.h"
#include "rom_roster.h"
#include "selection.h"
#include "platform_snes.h"

enum { PLAYER_COUNT = 2 };

#define ACCEPT (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_START)

extern const Background select_backdrop, versus_backdrop;
extern const BannerArt select_fighters, versus_emblem, splash_round1, splash_round2, splash_round3, splash_fight;
extern const BannerArt splash_ko, splash_time_over, splash_perfect, splash_draw, splash_p1win, splash_p2win;

#define DEFINE_STAGE(name, art, x, y, snes_x, snes_y) extern const Background art;
CATALOG_STAGES(DEFINE_STAGE)
#undef DEFINE_STAGE
#define STAGE_ART(name, art, x, y, snes_x, snes_y) &art,
static const Background *const stages[] = { CATALOG_STAGES(STAGE_ART) };
#undef STAGE_ART
#define FIGHTER_PORTRAIT(name, kind, mini, portrait, hud) &portrait,
static const SnesSpriteDefinition *const portraits[] = { CATALOG_FIGHTERS(FIGHTER_PORTRAIT) };
#undef FIGHTER_PORTRAIT
#define STAGE_MAP(name, art, x, y, snes_x, snes_y) {snes_x, snes_y},
static const u8 stage_map[][2] = { CATALOG_STAGES(STAGE_MAP) };
#undef STAGE_MAP

static Fighter fighters[PLAYER_COUNT];
static FightMoveset selected_moves[PLAYER_COUNT];
static SnesSprite bodies[PLAYER_COUNT], shots[PLAYER_COUNT], sparks[PLAYER_COUNT], shadows[PLAYER_COUNT];
static SnesSprite selection_art[PLAYER_COUNT];
static u8 selected[PLAYER_COUNT];
static u8 selected_stage;
static MatchBanner banner_shown;
static u16 shown_input[PLAYER_COUNT];
static MatchState match;
static MatchSettings settings;
static MatchRules rules;
static MatchSetup setup = {0, MATCH_KO_FREEZE_TICKS, 0, FIGHT_DEFAULT_GAP, {0, 0}, {0, 0}};
static FighterRead reading[PLAYER_COUNT];
static u8 debug_page;
static u8 debug_refresh;

static void place_portrait(u8 i)
{
    SnesSprite *portrait = &selection_art[i];

    portrait->definition = portraits[selected[i]];
    portrait->frame = 0;
    portrait->x = i ? 160 : 16;
    portrait->y = 51;
    portrait->flipped = i;
    portrait->visible = 1;
}

static u8 select_input(u16 pad)
{
    return (pad & KEY_LEFT ? SELECT_LEFT : 0) |
           (pad & KEY_RIGHT ? SELECT_RIGHT : 0) |
           (pad & ACCEPT ? SELECT_CONFIRM : 0) |
           (pad & KEY_SELECT ? SELECT_CANCEL : 0);
}

static void draw_selection(const Selection *selection)
{
    static const u8 slots[] = {11, 16, 21};
    video_clear_row(17);
    video_clear_row(19);
    video_clear_row(24);
    video_text(1, 17, console_fighter_names[selected[0]], TEXT_BLUE);
    video_text(17, 17, console_fighter_names[selected[1]], TEXT_RED);
    video_text(slots[selected[0]], 19, selection->locked[0] ? "*" : "1", TEXT_BLUE);
    video_text(slots[selected[1]], 24, selection->locked[1] ? "*" : "2", TEXT_RED);
}

static void draw_stage(u8 slot)
{
    u8 i;
    for (i = 0; i < CONSOLE_STAGE_COUNT; i++) {
        video_clear_row(stage_map[i][1]);
    }
    video_text(stage_map[slot][0], stage_map[slot][1], "+", TEXT_YELLOW);
    video_clear_row(23);
    video_center(23, console_stage_names[slot], TEXT_YELLOW);
}

static void show_options(void)
{
    MatchSettings draft = settings;
    MatchSetting field = SETTING_ROUNDS;
    u16 previous = platform_snes_pad(0);
    u16 pad, pressed = 0;
    u8 i;
    char line[MATCH_OPTION_LINE_SIZE];
    u8 bytes[MATCH_SETTINGS_SAVE_SIZE];

    video_scene(&select_backdrop, 0);
    video_center(3, "MATCH SETTINGS", TEXT_WHITE);
    video_center(23, "START: SAVE   B: CANCEL", TEXT_WHITE);
    video_show();
    do {
        if (pressed & (KEY_UP | KEY_DOWN)) {
            field = match_option_move(field, pressed & KEY_UP ? -1 : 1);
        }
        if (pressed & (KEY_LEFT | KEY_RIGHT)) {
            match_settings_adjust(&draft, field, pressed & KEY_LEFT ? -1 : 1);
        }
        for (i = 0; i < MATCH_SETTING_COUNT; i++) {
            match_option_line(&draft, i, i == field, line);
            video_center(6 + i * 2, line, i == field ? TEXT_YELLOW : TEXT_WHITE);
        }
        while (video_pending()) {
            video_present();
        }
        do {
            platform_snes_idle();
            pad = platform_snes_pad(0);
            pressed = pad & ~previous;
            previous = pad;
        } while (!pressed);
    } while (!(pressed & (KEY_START | KEY_B)));

    if (pressed & KEY_START) {
        match_settings_encode(&draft, bytes);
        platform_snes_save_sram(bytes, sizeof(bytes));
        settings = draft;
    }
    while (platform_snes_pad(0) & (KEY_START | KEY_B)) {
        platform_snes_idle();
    }
}

static u8 choose_fighters(void)
{
    Selection selection;
    SelectionPhase previous;
    u8 events, lock_a, lock_b;
    u16 pad_a, previous_a;

    selection_start(&selection, CONSOLE_FIGHTER_COUNT, CONSOLE_STAGE_COUNT);
    selected[0] = selection.fighters[0];
    selected[1] = selection.fighters[1];
    video_scene(&select_backdrop, 0);
    video_bodies(&selection_art[0], &selection_art[1]);
    place_portrait(0);
    place_portrait(1);
    video_center(2, "SELECT YOUR FIGHTER", TEXT_WHITE);
    video_text(2, 5, "PLAYER 1", TEXT_BLUE);
    video_text(23, 5, "PLAYER 2", TEXT_RED);
    video_center(25, "START: CONFIRM   SELECT: BACK", TEXT_WHITE);
    video_center(27, "P1 UP+START: MATCH SETTINGS", TEXT_WHITE);
    video_banner(&select_fighters, 20);
    draw_selection(&selection);
    video_show();
    previous_a = platform_snes_pad(0);

    while (selection.phase != SELECT_COMPLETE) {
        previous = selection.phase;
        lock_a = selection.locked[0];
        lock_b = selection.locked[1];
        pad_a = platform_snes_pad(0);
        if (previous == SELECT_FIGHTERS && !lock_a && !lock_b &&
            (pad_a & (KEY_UP | KEY_START)) == (KEY_UP | KEY_START) && !(previous_a & KEY_START)) {
            show_options();
            return 0;
        }
        previous_a = pad_a;
        events = selection_step(&selection, select_input(pad_a), select_input(platform_snes_pad(1)));
        selected[0] = selection.fighters[0];
        selected[1] = selection.fighters[1];
        if (events & SELECT_P1_MOVED) {
            place_portrait(0);
        }
        if (events & SELECT_P2_MOVED) {
            place_portrait(1);
        }
        if (events & (SELECT_P1_MOVED | SELECT_P2_MOVED | SELECT_STAGE_MOVED)) {
            fight_play_sound(SOUND_CUE_CURSOR);
        }
        if (events & (SELECT_P1_LOCKED | SELECT_P2_LOCKED | SELECT_STAGE_CONFIRMED)) {
            fight_play_sound(SOUND_CUE_CHOICE);
        }
        if (selection.phase == SELECT_STAGE && previous != SELECT_STAGE) {
            video_clear_row(2);
            video_clear_row(5);
            video_clear_row(19);
            video_clear_row(24);
            video_clear_row(25);
            video_clear_row(27);
            video_banner(0, 20);
            video_center(2, "SELECT YOUR STAGE", TEXT_WHITE);
            video_center(25, "LEFT / RIGHT   START: CONFIRM", TEXT_WHITE);
            draw_stage(selection.stage);
        } else if (events & SELECT_STAGE_MOVED) {
            draw_stage(selection.stage);
        } else if (events || selection.locked[0] != lock_a || selection.locked[1] != lock_b) {
            if (selection.phase < SELECT_STAGE) {
                draw_selection(&selection);
            }
        }
        if (events || previous != selection.phase || video_pending() ||
            selection.locked[0] != lock_a || selection.locked[1] != lock_b) {
            video_present();
        } else {
            platform_snes_idle();
        }
    }
    selected_stage = selection.stage;
    return 1;
}

static void show_versus(void)
{
    u16 frame;

    video_scene(&versus_backdrop, 0);
    video_bodies(&selection_art[0], &selection_art[1]);
    video_banner(&versus_emblem, 1);
    video_text(1, 17, console_fighter_names[selected[0]], TEXT_BLUE);
    video_text(17, 17, console_fighter_names[selected[1]], TEXT_RED);
    video_center(22, console_stage_names[selected_stage], TEXT_WHITE);
    video_show();
    for (frame = 0; frame < SELECT_VERSUS_TICKS; frame++) {
        if (frame >= SELECT_READY_TICKS && ((platform_snes_pressed(0) | platform_snes_pressed(1)) & KEY_START)) {
            return;
        }
        platform_snes_idle();
    }
}

static void place_fighters(void)
{
    s16 camera = combat_camera_follow(reading[0].x, reading[1].x, setup.arena->width, SCREEN_W);
    u8 i;

    fight_view_set_camera(camera);
    video_scroll(camera);
    for (i = 0; i < PLAYER_COUNT; i++) {
        fight_view_place(i, &reading[i]);
    }
    hit_spark_place(camera);
}

static void draw_hud(u16 seconds, u8 refresh)
{
    static s16 last_life[2], last_red[2], last_special[2];
    static u16 last_seconds;
    static u8 last_wins[2];
    char digits[3];
    char stock[2];
    char wins[4];

    u8 i;
    const FighterRead *fighter;

    if (refresh || seconds != last_seconds) {
        digits[0] = '0' + seconds / 10;
        digits[1] = '0' + seconds % 10;
        digits[2] = 0;
        video_text(15, 1, digits, TEXT_WHITE);
        last_seconds = seconds;
    }
    stock[1] = 0;
    for (i = 0; i < PLAYER_COUNT; i++) {
        fighter = &reading[i];
        if (refresh || fighter->energy != last_life[i] || fighter->red_energy != last_red[i]) {
            video_meter(i ? 18 : 1, 1, fighter->energy, fighter->red_energy, METER_LIFE, 13, !i);
            last_life[i] = fighter->energy;
            last_red[i] = fighter->red_energy;
        }
        if (refresh || fighter->special != last_special[i]) {
            video_meter(i ? 22 : 1, 26, fighter->special, 0, METER_SPECIAL, 9, i);
            stock[0] = '0' + match_display_special_stock(fighter->special);
            video_text(i ? 31 : 0, 26, stock, i ? TEXT_RED : TEXT_BLUE);
            last_special[i] = fighter->special;
        }
        if (refresh || match.wins[i] != last_wins[i]) {
            wins[0] = match.wins[i] >= 1 ? '*' : ' ';
            wins[1] = match.wins[i] >= 2 ? '*' : ' ';
            wins[2] = match.wins[i] >= 3 ? '*' : ' ';
            wins[3] = 0;
            video_text(i ? 28 : 1, 3, wins, TEXT_YELLOW);
            last_wins[i] = match.wins[i];
        }
    }
}

static void print_status(u8 row, u8 i)
{
    const FighterRead *fighter = &reading[i];
    FightInputRead inputs[4];
    FightFrameData frames;
    u8 slot;
    char label[32];

    if (debug_page == 1) {
        sprintf(label, "P%u HP:%u SP:%u X:%d", i + 1, fighter->energy, fighter->special, fighter->x);
    } else if (debug_page == 3) {
        for (slot = 0; slot < 4; slot++) {
            match_read_input(&match, i, slot + 1, &inputs[slot]);
        }
        sprintf(label, "P%u %u:%u %u:%u %u:%u %u:%u", i + 1,
                inputs[0].direction, inputs[0].button, inputs[1].direction, inputs[1].button,
                inputs[2].direction, inputs[2].button, inputs[3].direction, inputs[3].button);
    } else {
        match_read_frame_data(&match, i, &frames);
        sprintf(label, "P%u S:%u F:%u %u/%u/%u", i + 1, fighter->state, fighter->frame + 1,
                frames.startup, frames.active, frames.recovery);
    }
    video_clear_row(row);
    video_text(1, row, label, i ? TEXT_RED : TEXT_BLUE);
}

static void show_debug(void)
{
    u8 i, kind;
    s16 cam;
    ChBox box;

    if (!debug_page) {
        return;
    }
    if (debug_page == 2) {
        cam = fight_view_camera();
        for (i = 0; i < PLAYER_COUNT; i++) {
            for (kind = FIGHT_BOX_HURT; kind <= FIGHT_BOX_PROJECTILE; kind++) {
                if (match_read_box(&match, i, kind, &box)) {
                    video_box(box.x1 - cam, box.y1, box.x2 - cam, box.y2, 3 + kind);
                }
            }
        }
    } else if (debug_refresh == 0) {
        print_status(4, 0);
        print_status(5, 1);
        debug_refresh = 3;
    } else {
        debug_refresh--;
    }
}

static void draw_input(u8 player, u16 input)
{
    static const char buttons[] = "YXLBAR";
    char label[FIGHT_ATTACK_COUNT + 3];
    u8 i, direction;

    if (shown_input[player] == input) {
        return;
    }
    shown_input[player] = input;
    direction = fight_input_direction(input);
    label[0] = direction ? '0' + direction : '-';
    label[1] = ' ';
    for (i = 0; i < FIGHT_ATTACK_COUNT; i++) {
        label[i + 2] = input & fight_attack_buttons[i] ? buttons[i] : '-';
    }
    label[FIGHT_ATTACK_COUNT + 2] = 0;
    video_text(player ? 24 : 0, 24, label, player ? TEXT_RED : TEXT_BLUE);
}

static void reset_round_view(void)
{
    hit_spark_clear();
    bodies[0].visible = 1;
    bodies[1].visible = 1;
    place_fighters();
    video_clear_row(19);
    draw_hud(match.clock / MATCH_TICKS_PER_SECOND, 1);
}

static void draw_announce(void)
{
    static const BannerArt *const art[] = {
        0, &splash_round1, &splash_round2, &splash_round3, &splash_fight,
        &splash_ko, &splash_time_over, &splash_perfect, &splash_draw, &splash_p1win, &splash_p2win
    };
    u8 cue;
    u8 extra_round;
    if (!match_display_announcement(&match, &banner_shown, &cue)) {
        return;
    }
    extra_round = banner_shown == MATCH_BANNER_ROUND3 && match.round > 3;
    if (match.round > 3) {
        video_clear_row(11);
        if (extra_round) {
            video_center(11, match.round == 4 ? "ROUND 4" : "ROUND 5", TEXT_YELLOW);
            cue = SOUND_CUE_COUNT;
        }
    }
    video_banner(extra_round ? 0 : art[banner_shown], 9);
    if (cue != SOUND_CUE_COUNT) {
        fight_play_sound(cue);
    }
}

static void play_match(void)
{
    u16 pad_a, pad_b, pressed, last_blank, elapsed, now, input_a, input_b;
    MatchPhase previous_phase;
    MatchResultAction action;
    FightU8 events;
    u8 debug_down = 0;

    debug_page = 0;
    banner_shown = MATCH_BANNER_NONE;
    shown_input[0] = shown_input[1] = 0xffff;
    setup.arena = &console_stage_arenas[selected_stage];
    video_scene(stages[selected_stage], (setup.arena->width - SCREEN_W) / 2);
    video_bodies(&bodies[0], &bodies[1]);
    video_effects(shots, sparks, shadows);
    hit_spark_init(sparks);
    fight_view_bind(0, console_fighter_kind(selected[0]), &bodies[0], &shots[0], &shadows[0]);
    fight_view_bind(1, console_fighter_kind(selected[1]), &bodies[1], &shots[1], &shadows[1]);
    video_text(1, 2, console_fighter_names[selected[0]], TEXT_BLUE);
    video_text(17, 2, console_fighter_names[selected[1]], TEXT_RED);
    rules = match_best_of_three;
    match_settings_apply(&settings, &rules, &setup);
    console_fighter_moveset(selected[0], &selected_moves[0]);
    console_fighter_moveset(selected[1], &selected_moves[1]);
    match_start_configured(&match, &rules, &setup, &fighters[0], &fighters[1], &selected_moves[0], &selected_moves[1]);
    match_read_fighters(&match, reading);
    reset_round_view();
    video_show();
    last_blank = platform_snes_ticks();

    for (;;) {
        now = platform_snes_ticks();
        elapsed = now - last_blank;
        last_blank = now;
        pad_a = platform_snes_pad(0);
        pad_b = platform_snes_pad(1);
        pressed = platform_snes_pressed(0) | platform_snes_pressed(1);
        if ((pad_a & (KEY_START | KEY_DOWN)) == (KEY_START | KEY_DOWN) ||
            (pad_b & (KEY_START | KEY_DOWN)) == (KEY_START | KEY_DOWN)) {
            if (!debug_down) {
                debug_page = (debug_page + 1) % 5;
                debug_refresh = 0;
                video_clear_row(4);
                video_clear_row(5);
            }
            debug_down = 1;
            pressed &= ~KEY_START;
        } else {
            debug_down = 0;
        }
        action = match_result_action(&match, pressed & KEY_START, (pressed & KEY_SELECT) ||
            ((pressed & KEY_START) &&
             (((pad_a & (KEY_START | KEY_UP)) == (KEY_START | KEY_UP)) ||
              ((pad_b & (KEY_START | KEY_UP)) == (KEY_START | KEY_UP)))));
        if (action == MATCH_RESULT_SELECT) {
            return;
        }
        if (action == MATCH_RESULT_REMATCH) {
            match_restart(&match);
            match_read_fighters(&match, reading);
            reset_round_view();
            elapsed = 0;
        }
        previous_phase = match.phase;
        input_a = platform_snes_combat_input(pad_a);
        input_b = platform_snes_combat_input(pad_b);
        events = match_step_read(&match, input_a, input_b, elapsed, reading);
        if (events & MATCH_ROUND_STARTED) {
            reset_round_view();
            last_blank = platform_snes_ticks();
        } else if (events & MATCH_FIGHTERS_STEPPED) {
            fight_view_prepare(&reading[0], &reading[1]);
            place_fighters();
        }

        draw_announce();
        if (events & MATCH_FINISHED) {
            video_center(19, "START: REMATCH  SELECT: MENU", TEXT_WHITE);
        }
        draw_input(0, input_a);
        draw_input(1, input_b);
        if (previous_phase == MATCH_ACTIVE) {
            draw_hud(match.clock / MATCH_TICKS_PER_SECOND, 0);
        }
        show_debug();
        video_present();
    }
}

int main(void)
{
    u8 bytes[MATCH_SETTINGS_SAVE_SIZE];
    platform_snes_init();
    settings = console_match_defaults;
    platform_snes_load_sram(bytes, sizeof(bytes));
    match_settings_decode(&settings, bytes);
    for (;;) {
        if (choose_fighters()) {
            show_versus();
            play_match();
        }
    }
    return 0;
}
