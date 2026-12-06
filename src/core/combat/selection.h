#ifndef HAMOOPI_SELECTION_H
#define HAMOOPI_SELECTION_H

#include "fight_types.h"

enum {
    SELECT_LEFT = 1 << 0, SELECT_RIGHT = 1 << 1,
    SELECT_CONFIRM = 1 << 2, SELECT_CANCEL = 1 << 3,
    SELECT_READY_TICKS = 15, SELECT_HOLD_TICKS = 30, SELECT_VERSUS_TICKS = 350
};

typedef enum {
    SELECT_FIGHTERS, SELECT_FIGHTERS_LOCKED, SELECT_STAGE, SELECT_STAGE_LOCKED, SELECT_COMPLETE
} SelectionPhase;

enum {
    SELECT_P1_MOVED = 1 << 0, SELECT_P2_MOVED = 1 << 1,
    SELECT_P1_LOCKED = 1 << 2, SELECT_P2_LOCKED = 1 << 3,
    SELECT_STAGE_MOVED = 1 << 4, SELECT_STAGE_CONFIRMED = 1 << 5
};

typedef struct {
    FightU8 fighters[2];
    FightU8 locked[2];
    FightU8 stage;
    FightU8 fighter_count;
    FightU8 stage_count;
    FightU8 previous[2];
    FightU8 phase_ticks;
    SelectionPhase phase;
} Selection;

/* Counts must both be positive. Input masks represent the buttons currently held. */
void selection_start(Selection *selection, FightU8 fighter_count, FightU8 stage_count);
FightU8 selection_step(Selection *selection, FightU8 input_a, FightU8 input_b);

#endif
