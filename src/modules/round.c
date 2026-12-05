#include "round.h"

#include "../core/constants.h"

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
    if (wins_a > wins_b) {
        return 1;
    }
    if (wins_a < wins_b) {
        return 2;
    }
    return 0;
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

int round_is_ko(int energy_a, int energy_b) {
    return energy_a == 0 || energy_b == 0;
}
