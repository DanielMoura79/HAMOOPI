#include "match.h"

#include "fight_limits.h"
#include "fight_motion.h"
#include "hit.h"
#include "round.h"

const MatchRules match_best_of_three = {500, ROUND_DRAW_RESULT_TICKS, MATCH_DEFAULT_ROUNDS};

static const MatchSetup default_setup = {
    MATCH_CLOCK_START, MATCH_KO_FREEZE_TICKS, STAGE_W, FLOOR_Y, FIGHT_DEFAULT_GAP,
    {MAX_ENERGY, MAX_ENERGY}, {MATCH_DEFAULT_SPECIAL, MATCH_DEFAULT_SPECIAL}
};

static void begin_round(MatchState *match, const FightMoveset *moves_a,
                        const FightMoveset *moves_b, int keep_special) {
    Fighter *a = match->fighters[0];
    Fighter *b = match->fighters[1];
    const MatchSetup *setup = match->setup;
    FightS16 special_a = keep_special ? a->special : setup->special[0];
    FightS16 special_b = keep_special ? b->special : setup->special[1];

    hit_clear();
    fighter_init_on_stage(a, 0, moves_a, setup->stage_width / 2 - 80, 1,
                          setup->stage_width, setup->floor_y, setup->max_gap);
    fighter_init_on_stage(b, 1, moves_b, setup->stage_width / 2 + 80, -1,
                          setup->stage_width, setup->floor_y, setup->max_gap);
    if (!keep_special) {
        a->red_energy = a->energy = setup->energy[0];
        b->red_energy = b->energy = setup->energy[1];
    }
    a->special = special_a;
    b->special = special_b;
    match->clock = setup->clock;
    match->phase_ticks = 0;
    match->phase = MATCH_INTRO;
    match->end = MATCH_NO_END;
    match->round_winner = 0;
    match->perfect = 0;
}

static void reset_score(MatchState *match) {
    match->round = 1;
    match->wins[0] = 0;
    match->wins[1] = 0;
    match->winner = 0;
}

void match_start(MatchState *match, const MatchRules *rules, Fighter *a, Fighter *b,
                 const FightMoveset *moves_a, const FightMoveset *moves_b) {
    match_start_configured(match, rules, &default_setup, a, b, moves_a, moves_b);
}

void match_start_configured(MatchState *match, const MatchRules *rules, const MatchSetup *setup,
                            Fighter *a, Fighter *b, const FightMoveset *moves_a, const FightMoveset *moves_b) {
    match->fighters[0] = a;
    match->fighters[1] = b;
    match->rules = rules;
    match->setup = setup;
    reset_score(match);
    begin_round(match, moves_a, moves_b, 0);
}

void match_restart(MatchState *match) {
    reset_score(match);
    begin_round(match, match->fighters[0]->moveset, match->fighters[1]->moveset, 0);
}

void match_adjust_gauges(MatchState *match, FightU8 player, FightS16 delta) {
    fighter_adjust_gauges(match->fighters[player], delta, delta);
}

MatchResultAction match_result_action(const MatchState *match, int start_pressed, int select_requested) {
    if (match->phase != MATCH_COMPLETE) {
        return MATCH_RESULT_WAIT;
    }
    if (select_requested) {
        return MATCH_RESULT_SELECT;
    }
    return start_pressed ? MATCH_RESULT_REMATCH : MATCH_RESULT_WAIT;
}

static int phase_elapsed(MatchState *match, FightU16 elapsed, FightU16 limit) {
    if (elapsed >= limit - match->phase_ticks) {
        match->phase_ticks = limit;
        return 1;
    }
    match->phase_ticks += elapsed;
    return 0;
}

static void end_round(MatchState *match) {
    if (match->end == MATCH_KO) {
        match->round_winner = hit_winner();
        match->perfect = hit_perfect();
        match->phase = MATCH_KO_FREEZE;
    } else {
        RoundOutcome outcome = round_outcome(match->fighters[0]->energy, match->fighters[1]->energy);
        match->round_winner = outcome.winner;
        match->perfect = outcome.perfect;
        match->phase = MATCH_RESULT;
    }
    if (match->round_winner) {
        match->wins[match->round_winner - 1]++;
    }
    match->phase_ticks = 0;
}

FightU8 match_step(MatchState *match, FightU16 input_a, FightU16 input_b, FightU16 elapsed) {
    Fighter *a = match->fighters[0];
    Fighter *b = match->fighters[1];
    FightU16 result_limit;
    RoundAdvance next;

    if (!elapsed || match->phase == MATCH_COMPLETE) {
        return 0;
    }
    switch (match->phase) {
    case MATCH_INTRO:
        fighter_step_pair(a, b, 0, 0, 0);
        if (phase_elapsed(match, elapsed, MATCH_INTRO_TICKS)) {
            match->phase = MATCH_ACTIVE;
            match->phase_ticks = 0;
        }
        return MATCH_FIGHTERS_STEPPED;
    case MATCH_ACTIVE:
        a->held_input = input_a;
        b->held_input = input_b;
        hit_resolve(a, b);
        match->clock = round_clock_countdown(match->clock, elapsed);
        if (hit_ko() || !match->clock) {
            match->end = hit_ko() ? MATCH_KO : MATCH_TIMEOUT;
            end_round(match);
            return MATCH_ROUND_ENDED;
        }
        fighter_step_pair(a, b, input_a, input_b, 0);
        return MATCH_FIGHTERS_STEPPED;
    case MATCH_KO_FREEZE:
        if (!phase_elapsed(match, elapsed, match->setup->ko_freeze_ticks)) {
            return 0;
        }
        hit_finish_ko(a, b);
        match->phase = MATCH_RESULT;
        match->phase_ticks = 0;
        return MATCH_KO_RELEASED;
    case MATCH_RESULT:
        result_limit = round_result_limit(match->rules->result_ticks, match->rules->draw_ticks, !match->round_winner);
        if (!phase_elapsed(match, elapsed, result_limit)) {
            fighter_step_pair(a, b, 0, 0, 1);
            return MATCH_FIGHTERS_STEPPED;
        }
        next = round_advance(match->round, match->rules->round_limit, match->wins[0], match->wins[1]);
        if (next.complete) {
            match->winner = next.winner;
            match->phase = MATCH_COMPLETE;
            return MATCH_FINISHED;
        }
        match->round = next.number;
        begin_round(match, a->moveset, b->moveset, 1);
        return MATCH_ROUND_STARTED;
    case MATCH_COMPLETE:
        return 0;
    }
    return 0;
}
