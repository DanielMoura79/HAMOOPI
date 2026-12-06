#include "match_display.h"

#include "../core/combat/match.h"
#include "sound_cues.h"

static MatchBanner match_display_banner(const MatchState *match) {
    FightU16 ticks = match->phase_ticks;
    if (match->phase == MATCH_COMPLETE) {
        return match->winner == 1 ? MATCH_BANNER_P1 : match->winner == 2 ? MATCH_BANNER_P2 : MATCH_BANNER_DRAW;
    }
    if (match->phase == MATCH_INTRO && ticks >= ROUND_BANNER_START) {
        return ticks >= FIGHT_BANNER_START ? MATCH_BANNER_FIGHT :
               match->round <= 3 ? MATCH_BANNER_ROUND1 + match->round - 1 : MATCH_BANNER_ROUND3;
    }
    if (match->phase == MATCH_RESULT) {
        if (ticks >= ROUND_END_BANNER_START && ticks < ROUND_END_BANNER_END) {
            return match->end == MATCH_KO ? MATCH_BANNER_KO : MATCH_BANNER_TIMEOUT;
        }
        if (ticks >= ROUND_RESULT_BANNER_START && ticks < ROUND_RESULT_BANNER_END) {
            if (!match->round_winner) {
                return MATCH_BANNER_DRAW;
            }
            if (match->perfect) {
                return MATCH_BANNER_PERFECT;
            }
        }
    }
    return MATCH_BANNER_NONE;
}

static FightU8 match_display_cue(MatchBanner banner) {
    if (banner >= MATCH_BANNER_ROUND1 && banner <= MATCH_BANNER_ROUND3) {
        return SOUND_CUE_ROUND1 + banner - MATCH_BANNER_ROUND1;
    }
    switch (banner) {
    case MATCH_BANNER_FIGHT: return SOUND_CUE_FIGHT;
    case MATCH_BANNER_KO: return SOUND_CUE_KO;
    case MATCH_BANNER_PERFECT: return SOUND_CUE_PERFECT;
    default: return SOUND_CUE_COUNT;
    }
}

int match_display_announcement(const MatchState *match, MatchBanner *shown, FightU8 *cue) {
    MatchBanner current = match_display_banner(match);
    if (current == *shown) {
        return 0;
    }
    *shown = current;
    *cue = match_display_cue(current);
    return 1;
}

FightU8 match_display_special_stock(FightS16 energy) {
    return energy >= 999 ? 3 : energy >= 666 ? 2 : energy >= 333 ? 1 : 0;
}

FightU16 match_display_meter_width(FightS16 value, FightU16 width, FightS16 maximum) {
    if (value <= 0 || maximum <= 0) {
        return 0;
    }
    return value >= maximum ? width : (FightU16)(((unsigned long)value * width) / maximum);
}
