#ifndef HAMOOPI_MATCH_DISPLAY_H
#define HAMOOPI_MATCH_DISPLAY_H

#include "../core/combat/fight_types.h"

struct MatchState;

enum {
    ROUND_BANNER_START = 30, FIGHT_BANNER_START = 150,
    ROUND_END_BANNER_START = 30, ROUND_END_BANNER_END = 180,
    ROUND_RESULT_BANNER_START = 200, ROUND_RESULT_BANNER_END = 380
};

typedef enum {
    MATCH_BANNER_NONE, MATCH_BANNER_ROUND1, MATCH_BANNER_ROUND2, MATCH_BANNER_ROUND3,
    MATCH_BANNER_FIGHT, MATCH_BANNER_KO, MATCH_BANNER_TIMEOUT, MATCH_BANNER_PERFECT,
    MATCH_BANNER_DRAW, MATCH_BANNER_P1, MATCH_BANNER_P2
} MatchBanner;

/* Returns whether the banner changed. A silent change sets cue to SOUND_CUE_COUNT. */
int match_display_announcement(const struct MatchState *match, MatchBanner *shown, FightU8 *cue);
FightU8 match_display_special_stock(FightS16 energy);
FightU16 match_display_meter_width(FightS16 value, FightU16 width, FightS16 maximum);

#endif
