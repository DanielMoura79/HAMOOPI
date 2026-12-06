#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

#include "core/combat/combat_read.h"
#include "core/combat/fight_input.h"
#include "core/combat/fight_limits.h"
#include "core/combat/fighter.h"
#include "core/combat/match.h"
#include "core/combat/match_settings.h"
#include "game_data/combat/roster.h"
#include "presentation/combat_pose.h"
#include "presentation/match_display.h"
#include "presentation/sound_cues.h"

void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact) {
    (void)player;
    (void)sample;
    (void)impact;
}

void fight_emit_impact(FightS16 x, FightS16 y, FightU16 tier) {
    (void)x;
    (void)y;
    (void)tier;
}

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    (void)player;
    (void)velocity;
    (void)gravity;
    (void)grounded;
}

static void start_fight(MatchState *match) {
    Fighter *a = match->fighters[0];
    assert(match->phase == MATCH_INTRO && match->phase_ticks == 0);
    assert(match->clock == MATCH_CLOCK_START);
    assert(match_step(match, FIGHT_HEAVY_PUNCH, 0, 0) == 0);
    assert(match_step(match, FIGHT_HEAVY_PUNCH, 0, MATCH_INTRO_TICKS - 1) == MATCH_FIGHTERS_STEPPED);
    assert(match->phase == MATCH_INTRO && a->state == 100);
    assert(match_step(match, FIGHT_HEAVY_PUNCH, 0, 1) == MATCH_FIGHTERS_STEPPED);
    assert(match->phase == MATCH_ACTIVE && a->state == 100);
    assert(match->clock == MATCH_CLOCK_START);
}

static void play_ko(MatchState *match) {
    Fighter *a = match->fighters[0];
    Fighter *b = match->fighters[1];
    FightU16 frozen_clock;
    int i;

    /* Place the fighters within striking distance and one hit from a KO. */
    b->x = a->x + 48;
    b->energy = 150;
    assert(match_step(match, FIGHT_HEAVY_PUNCH, 0, 1) == MATCH_FIGHTERS_STEPPED);
    assert(a->state == 103);
    assert(match->clock == MATCH_CLOCK_START - 1);
    for (i = 0; i < 30 && match->phase == MATCH_ACTIVE; i++) {
        match_step(match, 0, 0, 1);
    }
    assert(b->energy == 0 && b->state != 570);
    assert(match->phase == MATCH_KO_FREEZE && match->end == MATCH_KO);
    assert(match->round_winner == 1 && match->perfect);
    assert(match->wins[0] == match->round && match->wins[1] == 0);
    frozen_clock = match->clock;
    assert(match_step(match, 0, 0, MATCH_KO_FREEZE_TICKS - 1) == 0);
    assert(match->phase == MATCH_KO_FREEZE && b->state != 570);
    assert(match_step(match, 0, 0, 1) == MATCH_KO_RELEASED);
    assert(match->phase == MATCH_RESULT && b->state == 570);
    assert(match->clock == frozen_clock);
}

static void test_best_of_three(const MatchRules *rules) {
    MatchState match;
    Fighter a, b;

    match_start(&match, rules, &a, &b, &ryu_moveset, &tpl_moveset);
    assert(match.round == 1 && a.special == MATCH_DEFAULT_SPECIAL && b.special == MATCH_DEFAULT_SPECIAL);
    assert(match_result_action(&match, 1, 1) == MATCH_RESULT_WAIT);
    start_fight(&match);
    play_ko(&match);
    a.special = 444;
    b.special = 200;
    assert(match_step(&match, 0, FIGHT_HEAVY_PUNCH, rules->result_ticks - 1) == MATCH_FIGHTERS_STEPPED);
    assert(match.round == 1 && match.wins[0] == 1 && b.state == 570);
    assert(match_step(&match, 0, 0, 1) == MATCH_ROUND_STARTED);
    assert(match.round == 2 && match.wins[0] == 1);
    assert(a.energy == MAX_ENERGY && b.energy == MAX_ENERGY && b.state == 100);
    assert(a.special == 444 && b.special == 200);
    assert(match.end == MATCH_NO_END && match.round_winner == 0 && !match.perfect);

    start_fight(&match);
    play_ko(&match);
    assert(match_step(&match, 0, 0, rules->result_ticks) == MATCH_FINISHED);
    assert(match.phase == MATCH_COMPLETE && match.winner == 1 && match.wins[0] == 2);
    assert(match_result_action(&match, 0, 0) == MATCH_RESULT_WAIT);
    assert(match_result_action(&match, 1, 0) == MATCH_RESULT_REMATCH);
    assert(match_result_action(&match, 1, 1) == MATCH_RESULT_SELECT);
    assert(match_result_action(&match, 0, 1) == MATCH_RESULT_SELECT);
    assert(match_step(&match, FIGHT_HEAVY_PUNCH, FIGHT_HEAVY_PUNCH, 600) == 0);
    assert(match.round == 2 && match.wins[0] == 2);
    match_restart(&match);
    assert(match.phase == MATCH_INTRO && match.round == 1);
    assert(match.wins[0] == 0 && match.winner == 0);
    assert(a.special == MATCH_DEFAULT_SPECIAL && a.energy == MAX_ENERGY);
}

static void test_match_settings(void) {
    const MatchSettings selected = {{5, 7, 845, 111, 900, 222}};
    const FightU8 format[] = {72, 77, 83, 1, 5, 0, 7, 0, 77, 3, 111, 0, 132, 3, 222, 0, 234, 98};
    FightU8 bytes[MATCH_SETTINGS_SAVE_SIZE] = {0};
    MatchSettings loaded = match_settings_defaults;
    MatchRules rules = match_best_of_three;
    static const FightArena arena = {700, 232, 60, 620, {130, 280}};
    MatchSetup setup = {0, 5, &arena, 300, {0, 0}, {0, 0}};
    MatchState match;
    Fighter a, b;

    assert(!match_settings_decode(&loaded, bytes) && loaded.values[SETTING_ROUNDS] == 3);
    match_settings_encode(&selected, bytes);
    assert(sizeof(format) == sizeof(bytes) && !memcmp(bytes, format, sizeof(bytes)));
    assert(match_settings_decode(&loaded, bytes));
    assert(!memcmp(loaded.values, selected.values, sizeof(selected.values)));

    bytes[3] = 2;
    assert(!match_settings_decode(&loaded, bytes));
    bytes[3] = 1;
    bytes[8] ^= 1;
    assert(!match_settings_decode(&loaded, bytes));
    assert(!memcmp(loaded.values, selected.values, sizeof(selected.values)));

    match_settings_apply(&loaded, &rules, &setup);
    assert(rules.round_limit == 5 && setup.clock == round_clock_start(7));
    assert(setup.arena == &arena && setup.ko_freeze_ticks == 5);
    match_start_configured(&match, &rules, &setup, &a, &b, &ryu_moveset, &tpl_moveset);
    assert(a.energy == 845 && a.red_energy == 845 && a.special == 111);
    assert(b.energy == 900 && b.red_energy == 900 && b.special == 222);
    assert(a.x == 130 && b.x == 280 && a.y_tenth == 2320 && b.y_tenth == 2320);

    match_step(&match, 0, 0, MATCH_INTRO_TICKS);
    for (int i = 0; i < 200; i++) {
        match_step(&match, FIGHT_LEFT, 0, 1);
    }
    assert(a.x == 60);
    a.x = b.x = 620;
    fighter_separate(&a, &b);
    assert(a.x == 618 && b.x == 620);
    match_step(&match, 0, 0, setup.clock);
    assert(match_step(&match, 0, 0, rules.result_ticks) == MATCH_ROUND_STARTED);
    assert(a.x == 130 && b.x == 280 && b.y_tenth == 2320);
    match_adjust_gauges(&match, 0, -100);
    match_restart(&match);
    assert(a.energy == 845 && a.special == 111);
    assert(a.x == 130 && b.x == 280 && a.y_tenth == 2320);

    match_settings_adjust(&loaded, SETTING_ROUNDS, 1);
    assert(loaded.values[SETTING_ROUNDS] == 5);
    match_settings_adjust(&loaded, SETTING_TIME, -1);
    assert(loaded.values[SETTING_TIME] == 10);
    match_settings_adjust(&loaded, SETTING_P2_SPECIAL, -1);
    assert(loaded.values[SETTING_P2_SPECIAL] == 122);
}

static void time_out(MatchState *match) {
    const FightU16 remaining = MATCH_CLOCK_START - MATCH_TICKS_PER_SECOND;
    start_fight(match);
    assert(match_step(match, 0, 0, remaining - 1) == MATCH_FIGHTERS_STEPPED);
    assert(match->clock == MATCH_TICKS_PER_SECOND + 1 && match->phase == MATCH_ACTIVE);
    assert(match_step(match, 0, 0, 1) == MATCH_ROUND_ENDED);
    assert(match->clock == 0 && match->phase == MATCH_RESULT && match->end == MATCH_TIMEOUT);
}

static void test_timeout_and_draws(void) {
    const MatchRules rules = {500, 301, 3};
    MatchState match;
    Fighter a, b;

    match_start(&match, &rules, &a, &b, &ryu_moveset, &tpl_moveset);
    a.energy = 800;
    b.energy = 900;
    time_out(&match);
    assert(match.round_winner == 2 && match.wins[1] == 1 && !match.perfect);
    assert(match_step(&match, 0, 0, rules.result_ticks) == MATCH_ROUND_STARTED);

    time_out(&match);
    assert(match.round_winner == 0 && match.wins[0] == 0 && match.wins[1] == 1 && !match.perfect);
    assert(match_step(&match, 0, 0, rules.draw_ticks - 1) == MATCH_FIGHTERS_STEPPED);
    assert(match_step(&match, 0, 0, 1) == MATCH_ROUND_STARTED);
    b.energy = 900;
    time_out(&match);
    assert(match.round_winner == 1 && match.perfect);
    assert(match_step(&match, 0, 0, rules.result_ticks) == MATCH_FINISHED);
    assert(match.round == 3 && match.winner == 0);
    assert(match.wins[0] == 1 && match.wins[1] == 1);
}

static void test_combat_read(void) {
    const MatchRules rules = {300, 300, 3};
    MatchState match;
    Fighter a, b;
    FighterRead reading[2];
    FightInputRead input;
    FightFrameData frames;
    ChBox box;

    match_start(&match, &rules, &a, &b, &ryu_moveset, &tpl_moveset);
    start_fight(&match);
    match_read_fighters(&match, reading);
    assert(reading[0].y == FLOOR_Y && reading[0].energy == MAX_ENERGY);
    assert(reading[0].facing > 0 && !reading[0].flipped);
    assert(reading[1].facing < 0 && reading[1].flipped);
    assert(match_read_box(&match, 0, FIGHT_BOX_HURT, &box) && box.x1 < box.x2);
    assert(!match_read_box(&match, 0, FIGHT_BOX_PROJECTILE, &box));

    assert(match_step_read(&match, FIGHT_HEAVY_PUNCH, 0, 0, reading) == 0);
    assert(reading[0].state == 100);
    assert(match_step_read(&match, FIGHT_HEAVY_PUNCH | FIGHT_LIGHT_KICK, 0, 1, reading) == MATCH_FIGHTERS_STEPPED);
    assert(reading[0].state == 103);
    assert(reading[0].move_index == combat_read_move_index(&ryu_moveset, 103));
    assert(match_read_frame_duration(&match, 0) > 0);
    match_read_frame_data(&match, 0, &frames);
    assert(frames.startup && frames.active && frames.recovery);
    match_read_input(&match, 0, 1, &input);
    assert(input.button != 0);

    b.hitpause = 3;
    b.hit_received = 1;
    b.ball_on = 2;
    b.ball_lado = -1;
    b.ball_x = 240;
    b.ball_y = 154;
    b.ball_frame = 1;
    match_read_fighters(&match, reading);
    assert(reading[1].hitstop == 3 && reading[1].shaking);
    assert(reading[1].projectile.phase == PROJECTILE_FLIGHT);
    assert(reading[1].projectile.visible && reading[1].projectile.flipped);
    assert(reading[1].projectile.x == 240 && reading[1].projectile.y == 154);
    assert(reading[1].projectile.frame == 1 && !reading[0].projectile.visible);
    b.ball_on = 1;
    match_read_fighters(&match, reading);
    assert(reading[1].projectile.phase == PROJECTILE_WINDUP && !reading[1].projectile.visible);
    b.ball_on = 3;
    match_read_fighters(&match, reading);
    assert(reading[1].projectile.phase == PROJECTILE_IMPACT && reading[1].projectile.visible);
}

static void test_shared_presentation(void) {
    MatchState match = {0};
    MatchBanner banner = MATCH_BANNER_NONE;
    FightU8 cue;

    assert(combat_camera_follow(176, 336, 512, 320) == 96);
    assert(combat_camera_follow(176, 336, 512, 256) == 128);
    assert(combat_camera_follow(0, 32, 512, 256) == 0);
    assert(combat_camera_follow(460, 510, 512, 256) == 256);
    assert(combat_camera_follow(240, 250, 256, 320) == 0);
    assert(match_display_meter_width(667, 120, MAX_ENERGY) == 80);
    assert(match_display_meter_width(-1, 120, MAX_ENERGY) == 0);
    assert(match_display_meter_width(1001, 56, MAX_SPECIAL) == 56);

    match.round = 2;
    match.phase = MATCH_INTRO;
    match.phase_ticks = ROUND_BANNER_START;
    assert(match_display_announcement(&match, &banner, &cue));
    assert(banner == MATCH_BANNER_ROUND2 && cue == SOUND_CUE_ROUND2);
    assert(!match_display_announcement(&match, &banner, &cue));
    match.phase_ticks = FIGHT_BANNER_START;
    assert(match_display_announcement(&match, &banner, &cue));
    assert(banner == MATCH_BANNER_FIGHT && cue == SOUND_CUE_FIGHT);
    match.phase = MATCH_ACTIVE;
    assert(match_display_announcement(&match, &banner, &cue));
    assert(banner == MATCH_BANNER_NONE && cue == SOUND_CUE_COUNT);
}

static void test_configured_match(void) {
    static const FightU8 hold[] = {255};
    static const FightU8 attack_time[] = {1, 1};
    static const FightU8 light_time[] = {2, 6};
    static const ChBox targets[] = {{-10, -35, 10, 0}};
    static const ChBox strikes[] = {
        {CHBOX_MARK_P1, CHBOX_MARK_P1, CHBOX_MARK_P1, CHBOX_MARK_P1},
        {150, -30, 178, -5},
    };
    static const FightFrameSettings idle[] = {{.hurts = targets}};
    static const FightFrameSettings attack[] = {
        {.hurts = targets}, {.hits = strikes, .hurts = targets, .special = 5}
    };
    static const FightMove moves[] = {
        {100, 1, 0, 0, 0, hold},
        {101, 2, 0, 0, 0, attack_time},
        {501, 1, 0, 0, 0, hold},
    };
    static const FightMoveSettings settings[] = {
        {.frames = idle, .visible = 1},
        {.frames = attack, .variant_time = {light_time, 0, 0}, .damage = 125, .hit_pause = 9, .visible = 1},
        {.frames = idle, .visible = 1},
    };
    static const FightProfile profile = {.moves = settings, .hit_boxes = 2, .hurt_boxes = 1};
    const FightMoveset moveset = {.moves = moves, .move_count = 3, .profile = &profile};
    const MatchRules rules = {20, 10, 1};
    static const FightArena arena = {700, 240, 30, 670, {270, 430}};
    const MatchSetup setup = {420, 5, &arena, 300, {845, 900}, {10, 20}};
    MatchState match;
    Fighter a, b;
    FighterRead reading[2];
    FightFrameData frames;
    ChBox box;

    match_start_configured(&match, &rules, &setup, &a, &b, &moveset, &moveset);
    assert(a.x == 270 && b.x == 430 && b.y_tenth == 2400);
    assert(a.energy == 845 && a.special == 10 && b.energy == 900 && b.special == 20);
    assert(match.clock == 420);
    match_step(&match, 0, 0, MATCH_INTRO_TICKS);
    match_step_read(&match, FIGHT_LIGHT_PUNCH, 0, 1, reading);
    assert(reading[0].state == 101 && match_read_fighter_state(&match, 0) == 101);
    assert(reading[0].floor_y == 240);
    assert(reading[0].visible && reading[0].attack_strength == 1 && reading[0].frame_count == 2);
    assert(match_read_frame_duration(&match, 0) == 2);
    match_read_frame_data(&match, 0, &frames);
    assert(frames.startup == 2 && frames.active == 6 && frames.recovery == 0);
    for (int i = 0; i < 4 && b.energy == 900; i++) {
        match_step(&match, 0, 0, 1);
    }
    assert(b.energy == 775 && a.special == 15);
    assert(a.hitpause == 8 && b.hitpause == 8);
    assert(!match_read_box_at(&match, 0, FIGHT_BOX_STRIKE, 0, &box));
    assert(match_read_box_at(&match, 0, FIGHT_BOX_STRIKE, 1, &box));
    assert(box.x1 == 420 && box.y1 == 210);
    match_adjust_gauges(&match, 0, 200);
    match_read_fighters(&match, reading);
    assert(reading[0].energy == MAX_ENERGY && reading[0].special == 215);
    assert(match_step(&match, 0, 0, 420) == MATCH_ROUND_ENDED);
    assert(match.end == MATCH_TIMEOUT && match.round_winner == 1);
    assert(match_step(&match, 0, 0, 20) == MATCH_FINISHED);
    assert(match.winner == 1);
}

int main(void) {
    const MatchRules short_result = {300, 300, 3};

    test_best_of_three(&match_best_of_three);
    test_best_of_three(&short_result);
    test_timeout_and_draws();
    test_combat_read();
    test_shared_presentation();
    test_configured_match();
    test_match_settings();
    return 0;
}
