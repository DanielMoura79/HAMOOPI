#ifndef HAMOOPI_ROUND_H
#define HAMOOPI_ROUND_H

/* Wins that end the match for this length.
   1 round needs 1, 2 or 3 rounds need 2, 4 or 5 rounds need 3.
   Any other length has no win limit and returns 0. */
int round_wins_needed(int round_total);

/* 1 when the match returns to character select.
   Passing the configured round, or either fighter reaching the win
   limit, ends it. */
int round_match_is_over(int round_now, int round_total, int wins_a, int wins_b);

/* 1 when A won the match, 2 when B won, 0 when the round wins are equal. */
int round_match_winner(int wins_a, int wins_b);

/* 1 when A takes the round point, 2 when B takes it, 0 when the
   energies are equal. */
int round_point_winner(int energy_a, int energy_b);

/* 1 when that round point was taken at full energy. */
int round_point_is_perfect(int energy);

/* 1 when either fighter has no energy left. */
int round_is_ko(int energy_a, int energy_b);

#endif
