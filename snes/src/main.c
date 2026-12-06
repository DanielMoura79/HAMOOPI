#include <stdio.h>

#include "audio.h"
#include "fighter.h"
#include "hit.h"
#include "hit_spark.h"
#include "modules/collision.h"
#include "portraits.h"
#include "round.h"
#include "video.h"

enum {
    PLAYER_COUNT = 2, ROSTER_COUNT = 3, STAGE_COUNT = 3, ROUND_COUNT = 3,
    ROUND_CLOCK = 99 * 60 + 59, READY_FRAMES = 150, FIGHT_FRAMES = 250,
    ROUND_RESULT_FRAMES = 300, KO_FREEZE_FRAMES = 30
};

#define ACCEPT (KEY_A | KEY_B | KEY_X | KEY_Y | KEY_L | KEY_R | KEY_START)

extern const Background stage, stage_bg2, stage_guile, select_backdrop, versus_backdrop;

static const Background *const stages[] = {&stage, &stage_bg2, &stage_guile};
static const char *const stage_names[] = {"BACKGROUND 1", "BACKGROUND 2", "GUILE HD"};
static const char *const names[] = {"CHAR TEMPLATE!", "RYU", "RYUSSF2T"};
static const SpriteDefinition *const portraits[] = {&select_portrait1, &select_portrait2, &select_portrait3};

static Fighter fighters[PLAYER_COUNT];
static Sprite bodies[PLAYER_COUNT], shots[PLAYER_COUNT], sparks[PLAYER_COUNT], shadows[PLAYER_COUNT];
static Sprite selection_art[PLAYER_COUNT];
static u8 selected[PLAYER_COUNT];
static u8 selected_stage;
static u8 wins[PLAYER_COUNT];
static u8 round_number;
static u8 debug_page;

static void place_portrait(u8 i)
{
    Sprite *portrait = &selection_art[i];

    portrait->definition = portraits[selected[i]];
    portrait->frame = 0;
    portrait->x = i ? 160 : 16;
    portrait->y = 51;
    portrait->flipped = i;
    portrait->visible = 1;
}

static void draw_selection(const u8 *locked)
{
    video_clear_row(17);
    video_clear_row(19);
    video_clear_row(21);
    video_text(1, 17, names[selected[0]], TEXT_BLUE);
    video_text(17, 17, names[selected[1]], TEXT_RED);
    video_text(1, 19, locked[0] ? "READY" : "<          >", TEXT_BLUE);
    video_text(23, 19, locked[1] ? "READY" : "<      >", TEXT_RED);
    video_center(21, stage_names[selected_stage], TEXT_YELLOW);
}

static void choose_fighters(void)
{
    u8 locked[PLAYER_COUNT] = {0, 0};
    u8 i;
    u8 changed;
    u8 one_pad;
    u16 pad;

    selected[0] = 0;
    selected[1] = ROSTER_COUNT - 1;
    selected_stage = 0;
    video_scene(&select_backdrop, 0);
    video_bodies(&selection_art[0], &selection_art[1]);
    place_portrait(0);
    place_portrait(1);
    video_center(2, "SELECT YOUR FIGHTER", TEXT_WHITE);
    video_text(2, 5, "PLAYER 1", TEXT_BLUE);
    video_text(23, 5, "PLAYER 2", TEXT_RED);
    video_center(23, "UP / DOWN: CHANGE STAGE", TEXT_WHITE);
    video_center(25, "START: CONFIRM   SELECT: BACK", TEXT_WHITE);
    draw_selection(locked);
    video_show();

    for (;;) {
        changed = 0;
        one_pad = locked[0] && !locked[1];
        for (i = 0; i < PLAYER_COUNT; i++) {
            pad = padsDown(i);
            if (i && one_pad) {
                pad |= padsDown(0);
            }
            pad &= KEY_SELECT | KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN | ACCEPT;
            if (!pad) {
                continue;
            }
            changed = 1;
            if (pad & KEY_SELECT) {
                locked[i] = 0;
            }
            if (!locked[i]) {
                if (pad & KEY_LEFT) {
                    selected[i] = (selected[i] + ROSTER_COUNT - 1) % ROSTER_COUNT;
                    audio_play(cursor, i);
                } else if (pad & KEY_RIGHT) {
                    selected[i] = (selected[i] + 1) % ROSTER_COUNT;
                    audio_play(cursor, i);
                }
                if (pad & KEY_UP) {
                    selected_stage = (selected_stage + STAGE_COUNT - 1) % STAGE_COUNT;
                    audio_play(cursor, i);
                } else if (pad & KEY_DOWN) {
                    selected_stage = (selected_stage + 1) % STAGE_COUNT;
                    audio_play(cursor, i);
                }
                if (pad & ACCEPT) {
                    locked[i] = 1;
                    audio_play(choice, i);
                }
            }
            place_portrait(i);
        }
        if (changed) {
            draw_selection(locked);
        }
        if (changed || video_pending()) {
            video_present();
        } else {
            audio_process();
            WaitForVBlank();
        }
        if (locked[0] && locked[1]) {
            return;
        }
    }
}

static void show_versus(void)
{
    u16 frame;

    video_scene(&versus_backdrop, 0);
    video_bodies(&selection_art[0], &selection_art[1]);
    video_center(3, "HAMOOPI", TEXT_WHITE);
    video_center(11, "VS", TEXT_YELLOW);
    video_text(1, 17, names[selected[0]], TEXT_BLUE);
    video_text(17, 17, names[selected[1]], TEXT_RED);
    video_center(22, stage_names[selected_stage], TEXT_WHITE);
    video_show();
    for (frame = 0; frame < 350; frame++) {
        if ((padsDown(0) | padsDown(1)) & KEY_START) {
            return;
        }
        audio_process();
        WaitForVBlank();
    }
}

static void place_fighters(void)
{
    s16 camera = (fighters[0].x + fighters[1].x - SCREEN_W) / 2;
    u8 i;

    if (camera < 0) {
        camera = 0;
    } else if (camera > STAGE_W - SCREEN_W) {
        camera = STAGE_W - SCREEN_W;
    }
    fighter_set_camera(camera);
    video_scroll(camera);
    for (i = 0; i < PLAYER_COUNT; i++) {
        fighter_place(&fighters[i]);
        fighter_shadow_place(&fighters[i], 0);
    }
    hit_spark_place(camera);
}

static void begin_round(u8 new_match)
{
    u8 i;
    s16 special;

    hit_clear();
    hit_spark_clear();
    for (i = 0; i < PLAYER_COUNT; i++) {
        special = fighters[i].special;
        fighters[i].kind = selected[i] ? 1 : 0;
        bodies[i].visible = 1;
        fighter_init(&fighters[i], &bodies[i], &shots[i], &shadows[i],
                     STAGE_W / 2 + (i ? 80 : -80), i ? -1 : 1,
                     i ? SOUND_PCM_CH2 : SOUND_PCM_CH1);
        if (!new_match) {
            fighters[i].special = special;
        }
    }
    place_fighters();
}

static void simulate(u16 pad_a, u16 pad_b, u8 ended)
{
    s16 x1 = fighters[0].x;
    s16 x2 = fighters[1].x;
    s16 mid = (x1 + x2) / 2;

    fighter_shake_prepare(&fighters[0], &fighters[1]);
    fighter_update(&fighters[0], pad_a, mid, x2, fighters[1].state, fighters[1].energy, ended);
    fighter_limit_gap(&fighters[0], fighters[1].x);
    fighter_update(&fighters[1], pad_b, mid, x1, fighters[0].state, fighters[0].energy, ended);
    fighter_limit_gap(&fighters[1], fighters[0].x);
    place_fighters();
}

static void draw_hud(u16 seconds, u8 refresh)
{
    static s16 last_life[2], last_red[2], last_special[2];
    static u16 last_seconds;
    static u8 last_wins[2];
    char digits[3];

    u8 i;
    Fighter *fighter;

    if (refresh || seconds != last_seconds) {
        digits[0] = '0' + seconds / 10;
        digits[1] = '0' + seconds % 10;
        digits[2] = 0;
        video_text(15, 1, digits, TEXT_WHITE);
        last_seconds = seconds;
    }
    for (i = 0; i < PLAYER_COUNT; i++) {
        fighter = &fighters[i];
        if (refresh || fighter->energy != last_life[i] || fighter->red_energy != last_red[i]) {
            video_meter(i ? 18 : 1, 1, fighter->energy, fighter->red_energy, METER_LIFE, 13, !i);
            last_life[i] = fighter->energy;
            last_red[i] = fighter->red_energy;
        }
        if (refresh || fighter->special != last_special[i]) {
            video_meter(i ? 22 : 1, 26, fighter->special, 0, METER_SPECIAL, 9, i);
            last_special[i] = fighter->special;
        }
        if (refresh || wins[i] != last_wins[i]) {
            video_text(i ? 29 : 1, 3, wins[i] == 2 ? "**" : wins[i] ? "* " : "  ", TEXT_YELLOW);
            last_wins[i] = wins[i];
        }
    }
}

static void print_status(u8 row, u8 i)
{
    Fighter *fighter = &fighters[i];
    char label[32];

    if (debug_page == 1) {
        sprintf(label, "P%u HP:%u SP:%u X:%d", i + 1, fighter->energy, fighter->special, fighter->x);
    } else if (debug_page == 3) {
        sprintf(label, "P%u %u:%u %u:%u %u:%u %u:%u", i + 1, fighter->dir_slot[1], fighter->bt_slot[1],
                fighter->dir_slot[2], fighter->bt_slot[2], fighter->dir_slot[3], fighter->bt_slot[3],
                fighter->dir_slot[4], fighter->bt_slot[4]);
    } else {
        sprintf(label, "P%u ST:%u FR:%u TIME:%u", i + 1, fighter->state, fighter->frame,
                fighter_frame_duration(fighter, fighter->frame));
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
        cam = fighter_camera();
        for (i = 0; i < PLAYER_COUNT; i++) {
            for (kind = HIT_DEBUG_HURT; kind <= HIT_DEBUG_PROJECTILE; kind++) {
                if (hit_debug_box(&fighters[i], kind, &box)) {
                    video_box(box.x1 - cam, box.y1, box.x2 - cam, box.y2, 3 + kind);
                }
            }
        }
    } else {
        print_status(4, 0);
        print_status(5, 1);
    }
}

static void finish_round(u16 clock)
{
    u8 point = round_point_winner(fighters[0].energy, fighters[1].energy);

    if (point) {
        wins[point - 1]++;
    }
    if (hit_ko()) {
        video_center(10, "K.O.", TEXT_YELLOW);
    } else if (!clock) {
        video_center(10, "TIME OVER", TEXT_YELLOW);
    }
    video_center(12, point == 1 ? "P1 WINS" : point == 2 ? "P2 WINS" : "DRAW", TEXT_WHITE);
    draw_hud(clock / 60, 0);
}

static void play_match(void)
{
    char banner[] = "ROUND 1";
    u16 clock, pad_a, pad_b, pressed, entry, result, freeze;
    u16 last_blank, elapsed, now;
    u8 ended, match_over;
    u8 debug_down = 0;

    wins[0] = 0;
    wins[1] = 0;
    debug_page = 0;
    video_scene(stages[selected_stage], (STAGE_W - SCREEN_W) / 2);
    video_bodies(&bodies[0], &bodies[1]);
    video_effects(shots, sparks, shadows);
    hit_spark_init(&sparks[0], &sparks[1]);
    video_text(1, 2, names[selected[0]], TEXT_BLUE);
    video_text(17, 2, names[selected[1]], TEXT_RED);

    for (round_number = 1; round_number <= ROUND_COUNT; round_number++) {
        begin_round(round_number == 1);
        clock = ROUND_CLOCK;
        entry = 0;
        result = 0;
        freeze = 0;
        ended = 0;
        match_over = 0;
        banner[6] = '0' + round_number;
        video_clear_row(10);
        video_clear_row(12);
        video_clear_row(14);
        video_center(10, banner, TEXT_YELLOW);
        audio_play(round1 + round_number - 1, SOUND_PCM_CH1);
        draw_hud(99, 1);
        if (round_number == 1) {
            video_show();
        }
        last_blank = snes_vblank_count;

        for (;;) {
            now = snes_vblank_count;
            elapsed = now - last_blank;
            last_blank = now;
            pad_a = padsCurrent(0);
            pad_b = padsCurrent(1);
            pressed = padsDown(0) | padsDown(1);
            if ((pad_a & (KEY_START | KEY_DOWN)) == (KEY_START | KEY_DOWN) ||
                (pad_b & (KEY_START | KEY_DOWN)) == (KEY_START | KEY_DOWN)) {
                if (!debug_down) {
                    debug_page = (debug_page + 1) % 5;
                    video_clear_row(4);
                    video_clear_row(5);
                }
                debug_down = 1;
                pressed &= ~KEY_START;
                pad_a &= ~KEY_START;
                pad_b &= ~KEY_START;
            } else {
                debug_down = 0;
            }

            if (match_over) {
                if (pressed & (KEY_START | KEY_SELECT)) {
                    return;
                }
            } else if (freeze) {
                if (elapsed >= freeze) {
                    freeze = 0;
                    hit_finish_ko(&fighters[0], &fighters[1]);
                } else {
                    freeze -= elapsed;
                }
            } else if (ended) {
                if (result < 15 && result + elapsed >= 15 && hit_ko()) {
                    audio_play(ko, SOUND_PCM_CH1);
                }
                if (result < 100 && result + elapsed >= 100 && fighters[0].energy != fighters[1].energy &&
                    (round_point_is_perfect(fighters[0].energy) || round_point_is_perfect(fighters[1].energy))) {
                    video_center(14, "PERFECT!", TEXT_YELLOW);
                    audio_play(perfect, SOUND_PCM_CH1);
                }
                result += elapsed;
                if (result >= ROUND_RESULT_FRAMES) {
                    if (!round_match_is_over(round_number + 1, ROUND_COUNT, wins[0], wins[1])) {
                        break;
                    }
                    match_over = 1;
                    video_clear_row(10);
                    video_clear_row(12);
                    video_clear_row(14);
                    video_center(10, wins[0] > wins[1] ? "PLAYER 1 WINS" :
                                 wins[1] > wins[0] ? "PLAYER 2 WINS" : "MATCH DRAW", TEXT_YELLOW);
                    video_center(12, "START: CHARACTER SELECT", TEXT_WHITE);
                }
                simulate(0, 0, 1);
            } else if (entry < FIGHT_FRAMES) {
                if (entry < READY_FRAMES && entry + elapsed >= READY_FRAMES) {
                    video_clear_row(10);
                    video_center(10, "FIGHT!", TEXT_YELLOW);
                    audio_play(fight, SOUND_PCM_CH1);
                }
                entry += elapsed;
                if (entry >= FIGHT_FRAMES) {
                    video_clear_row(10);
                }
                simulate(0, 0, 0);
            } else {
                hit_resolve(&fighters[0], &fighters[1]);
                if (clock > 60 + elapsed) {
                    clock -= elapsed;
                } else {
                    clock = 0;
                }
                ended = hit_ko() || clock == 0;
                if (ended) {
                    freeze = hit_ko() ? KO_FREEZE_FRAMES : 0;
                    finish_round(clock);
                } else {
                    simulate(pad_a, pad_b, 0);
                    draw_hud(clock / 60, 0);
                }
            }
            show_debug();
            video_present();
        }
    }
}

int main(void)
{
    audio_init();
    for (;;) {
        choose_fighters();
        show_versus();
        play_match();
    }
    return 0;
}
