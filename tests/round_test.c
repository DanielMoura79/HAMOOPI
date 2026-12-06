#include "core/combat/round.h"

#include <stdio.h>

static int failed;

static void expect_int(const char *name, int got, int want) {
    if (got != want) {
        fprintf(stderr, "%s: got %d, want %d\n", name, got, want);
        failed = 1;
    }
}

int main(void) {
    expect_int("configured time", round_clock_start(17), 1079);
    expect_int("one active tick", round_clock_countdown(1079, 1), 1078);
    expect_int("last active tick", round_clock_countdown(61, 1), 0);
    expect_int("expired clock", round_clock_countdown(0, 1), 0);

    expect_int("one round", round_wins_needed(1), 1);
    expect_int("two rounds", round_wins_needed(2), 2);
    expect_int("three rounds", round_wins_needed(3), 2);
    expect_int("four rounds", round_wins_needed(4), 3);
    expect_int("five rounds", round_wins_needed(5), 3);
    expect_int("six rounds has no win limit", round_wins_needed(6), 0);
    expect_int("zero rounds has no win limit", round_wins_needed(0), 0);

    expect_int("first win of a single round", round_match_is_over(1, 1, 1, 0), 1);
    expect_int("single round still open", round_match_is_over(1, 1, 0, 0), 0);
    expect_int("past the scheduled rounds", round_match_is_over(2, 1, 0, 0), 1);

    expect_int("best of three at two wins", round_match_is_over(2, 3, 2, 0), 1);
    expect_int("best of three still open", round_match_is_over(3, 3, 1, 1), 0);
    expect_int("best of three after the last round", round_match_is_over(4, 3, 1, 1), 1);
    expect_int("opponent reached the limit", round_match_is_over(2, 3, 0, 2), 1);

    expect_int("four rounds needs three", round_match_is_over(3, 4, 2, 1), 0);
    expect_int("four rounds ends at three", round_match_is_over(3, 4, 3, 0), 1);
    expect_int("five rounds ends at three", round_match_is_over(3, 5, 0, 3), 1);
    expect_int("extra rounds ignore the win count", round_match_is_over(6, 6, 99, 99), 0);
    expect_int("a later round still ends them", round_match_is_over(7, 6, 0, 0), 1);

    RoundAdvance next = round_advance(2, 5, 1, 1);
    expect_int("configured match continues", next.complete, 0);
    expect_int("next round", next.number, 3);
    next = round_advance(3, 5, 3, 0);
    expect_int("configured match finishes", next.complete, 1);
    expect_int("winner of configured match", next.winner, 1);
    expect_int("configured result wait", round_result_limit(620, 301, 0), 620);
    expect_int("configured draw wait", round_result_limit(620, 301, 1), 301);

    expect_int("A won the match", round_match_winner(2, 1), 1);
    expect_int("B won the match", round_match_winner(1, 2), 2);
    expect_int("match draw", round_match_winner(2, 2), 0);

    expect_int("A takes the round", round_point_winner(500, 100), 1);
    expect_int("B takes the round", round_point_winner(0, 1), 2);
    expect_int("round draw", round_point_winner(0, 0), 0);
    expect_int("full energy is perfect", round_point_is_perfect(1000), 1);
    expect_int("one point short", round_point_is_perfect(999), 0);

    expect_int("A is knocked out", round_is_ko(0, 500), 1);
    expect_int("B is knocked out", round_is_ko(500, 0), 1);
    expect_int("double ko", round_is_ko(0, 0), 1);
    expect_int("both still standing", round_is_ko(1, 1), 0);

    return failed ? 1 : 0;
}
