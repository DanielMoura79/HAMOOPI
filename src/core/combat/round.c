#include "round.h"

#include "fight_limits.h"
#include <limits.h>

int round_clock_start(int seconds) {
    if (seconds > (INT_MAX - (ROUND_TICKS_PER_SECOND - 1)) / ROUND_TICKS_PER_SECOND) {
        return INT_MAX;
    }
    if (seconds < INT_MIN / ROUND_TICKS_PER_SECOND) {
        return INT_MIN;
    }
    return seconds * ROUND_TICKS_PER_SECOND + (ROUND_TICKS_PER_SECOND - 1);
}

int round_clock_countdown(int remaining, unsigned int elapsed) {
    if (remaining <= 0) {
        return remaining;
    }
    if (remaining >= ROUND_TICKS_PER_SECOND && elapsed >= (unsigned int)(remaining - ROUND_TICKS_PER_SECOND)) {
        return 0;
    }
    return elapsed < (unsigned int)remaining ? remaining - (int)elapsed : 0;
}

int round_result_limit(int result_limit, int draw_limit, int draw) {
    return draw ? draw_limit : result_limit;
}

RoundAdvance round_advance(int current, int round_total, int wins_a, int wins_b) {
    RoundAdvance next;
    next.number = current + 1;
    next.complete = round_match_is_over(next.number, round_total, wins_a, wins_b);
    next.winner = next.complete ? round_match_winner(wins_a, wins_b) : 0;
    return next;
}

int round_wins_needed(int round_total) {
    if (round_total == 1) {
        return 1;
    }
    if (round_total == 2 || round_total == 3) {
        return 2;
    }
    if (round_total == 4 || round_total == 5) {
        return 3;
    }
    return 0;
}

int round_match_is_over(int round_now, int round_total, int wins_a, int wins_b) {
    int needed = round_wins_needed(round_total);
    if (round_now > round_total) {
        return 1;
    }
    if (needed > 0 && (wins_a >= needed || wins_b >= needed)) {
        return 1;
    }
    return 0;
}

int round_match_winner(int wins_a, int wins_b) {
    return round_point_winner(wins_a, wins_b);
}

int round_point_winner(int energy_a, int energy_b) {
    if (energy_a > energy_b) {
        return 1;
    }
    if (energy_a < energy_b) {
        return 2;
    }
    return 0;
}

int round_point_is_perfect(int energy) {
    return energy == MAX_ENERGY;
}

RoundOutcome round_outcome(int energy_a, int energy_b) {
    RoundOutcome outcome;
    outcome.winner = round_point_winner(energy_a, energy_b);
    outcome.perfect = outcome.winner && round_point_is_perfect(outcome.winner == 1 ? energy_a : energy_b);
    return outcome;
}

int round_is_ko(int energy_a, int energy_b) {
    return energy_a == 0 || energy_b == 0;
}
