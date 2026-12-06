#ifndef HAMOOPI_MATCH_H
#define HAMOOPI_MATCH_H

#include "fight_types.h"
#include "fight_motion.h"
#include "round.h"

struct Fighter;
struct FightMoveset;

enum {
    MATCH_TICKS_PER_SECOND = ROUND_TICKS_PER_SECOND,
    MATCH_DEFAULT_ROUNDS = 3,
    MATCH_DEFAULT_TIME = 99,
    MATCH_DEFAULT_SPECIAL = 0,
    MATCH_CLOCK_START = MATCH_DEFAULT_TIME * MATCH_TICKS_PER_SECOND + MATCH_TICKS_PER_SECOND - 1,
    MATCH_INTRO_TICKS = ROUND_INTRO_TICKS,
    MATCH_KO_FREEZE_TICKS = 30
};

typedef enum {
    MATCH_INTRO, MATCH_ACTIVE, MATCH_KO_FREEZE, MATCH_RESULT, MATCH_COMPLETE
} MatchPhase;

typedef enum { MATCH_NO_END, MATCH_KO, MATCH_TIMEOUT } MatchEnd;

typedef enum {
    MATCH_RESULT_WAIT, MATCH_RESULT_REMATCH, MATCH_RESULT_SELECT
} MatchResultAction;

enum {
    MATCH_FIGHTERS_STEPPED = 1 << 0,
    MATCH_ROUND_ENDED = 1 << 1,
    MATCH_KO_RELEASED = 1 << 2,
    MATCH_ROUND_STARTED = 1 << 3,
    MATCH_FINISHED = 1 << 4
};

typedef struct {
    FightU16 result_ticks;
    FightU16 draw_ticks;
    FightU8 round_limit;
} MatchRules;

extern const MatchRules match_best_of_three;

typedef struct {
    FightU16 clock, ko_freeze_ticks;
    const FightArena *arena;
    FightS16 max_gap;
    FightS16 energy[2], special[2];
} MatchSetup;

typedef struct MatchState {
    struct Fighter *fighters[2];
    const MatchRules *rules;
    FightU16 clock;
    FightU16 phase_ticks;
    FightU8 round;
    FightU8 wins[2];
    MatchPhase phase;
    MatchEnd end;
    FightU8 round_winner;
    FightU8 perfect;
    FightU8 winner;
    const MatchSetup *setup;
} MatchState;

/* The rules, setup, arena and fighters must outlive the match. The resolver supports one active match. */
void match_start(MatchState *match, const MatchRules *rules, struct Fighter *a, struct Fighter *b,
                 const struct FightMoveset *moves_a, const struct FightMoveset *moves_b);
void match_start_configured(MatchState *match, const MatchRules *rules, const MatchSetup *setup,
                            struct Fighter *a, struct Fighter *b, const struct FightMoveset *moves_a,
                            const struct FightMoveset *moves_b);
void match_restart(MatchState *match);
MatchResultAction match_result_action(const MatchState *match, int start_pressed, int select_requested);
/* Training controls adjust the live gauges without changing the next round's setup. */
void match_adjust_gauges(MatchState *match, FightU8 player, FightS16 delta);

/* Advance the phase timers by elapsed ticks and run at most one fighter simulation step.
   A phase transition takes effect on this call. Any excess ticks are discarded. */
FightU8 match_step(MatchState *match, FightU16 input_a, FightU16 input_b, FightU16 elapsed);

#endif
