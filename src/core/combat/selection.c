#include "selection.h"

void selection_start(Selection *selection, FightU8 fighter_count, FightU8 stage_count) {
    selection->fighters[0] = 0;
    selection->fighters[1] = fighter_count - 1;
    selection->locked[0] = selection->locked[1] = 0;
    selection->previous[0] = selection->previous[1] = 0;
    selection->stage = 0;
    selection->fighter_count = fighter_count;
    selection->stage_count = stage_count;
    selection->phase = SELECT_FIGHTERS;
    selection->phase_ticks = 0;
}

static void enter(Selection *selection, SelectionPhase phase) {
    selection->phase = phase;
    selection->phase_ticks = 0;
}

static FightU8 select_fighters(Selection *selection, FightU8 edge_a, FightU8 edge_b) {
    const FightU8 edges[2] = {edge_a, edge_b};
    FightU8 i, events = 0;
    for (i = 0; i < 2; i++) {
        if (edges[i] & SELECT_CANCEL) {
            selection->locked[i] = 0;
        }
        if (selection->locked[i]) {
            continue;
        }
        if (edges[i] & SELECT_RIGHT) {
            selection->fighters[i] = (selection->fighters[i] + 1) % selection->fighter_count;
            events |= SELECT_P1_MOVED << i;
        } else if (edges[i] & SELECT_LEFT) {
            selection->fighters[i] = selection->fighters[i] ? selection->fighters[i] - 1 : selection->fighter_count - 1;
            events |= SELECT_P1_MOVED << i;
        }
        if (edges[i] & SELECT_CONFIRM) {
            selection->locked[i] = 1;
            events |= SELECT_P1_LOCKED << i;
        }
    }
    if (selection->locked[0] && selection->locked[1]) {
        enter(selection, SELECT_FIGHTERS_LOCKED);
    }
    return events;
}

FightU8 selection_step(Selection *selection, FightU8 input_a, FightU8 input_b) {
    FightU8 edge_a, edge_b, stage_edge, events = 0;

    if (selection->phase == SELECT_FIGHTERS && selection->locked[0] && !selection->locked[1]) {
        input_b |= input_a;
    }
    edge_a = input_a & ~selection->previous[0];
    edge_b = input_b & ~selection->previous[1];
    stage_edge = (input_a | input_b) & ~(selection->previous[0] | selection->previous[1]);
    selection->previous[0] = input_a;
    selection->previous[1] = input_b;

    switch (selection->phase) {
    case SELECT_FIGHTERS:
        if (selection->phase_ticks < SELECT_READY_TICKS) {
            selection->phase_ticks++;
            return 0;
        }
        events = select_fighters(selection, edge_a, edge_b);
        if (events & SELECT_P1_LOCKED) {
            /* P1's held buttons must be released before that pad can confirm P2. */
            selection->previous[1] |= input_a;
        }
        return events;
    case SELECT_FIGHTERS_LOCKED:
        if (++selection->phase_ticks == SELECT_HOLD_TICKS) {
            enter(selection, SELECT_STAGE);
        }
        break;
    case SELECT_STAGE:
        if (selection->phase_ticks < SELECT_READY_TICKS) {
            selection->phase_ticks++;
            break;
        }
        if ((stage_edge & SELECT_RIGHT) && selection->stage + 1 < selection->stage_count) {
            selection->stage++;
            events |= SELECT_STAGE_MOVED;
        } else if ((stage_edge & SELECT_LEFT) && selection->stage > 0) {
            selection->stage--;
            events |= SELECT_STAGE_MOVED;
        }
        if (stage_edge & SELECT_CONFIRM) {
            enter(selection, SELECT_STAGE_LOCKED);
            events |= SELECT_STAGE_CONFIRMED;
        }
        break;
    case SELECT_STAGE_LOCKED:
        if (++selection->phase_ticks == SELECT_HOLD_TICKS) {
            enter(selection, SELECT_COMPLETE);
        }
        break;
    case SELECT_COMPLETE:
        break;
    }
    return events;
}
