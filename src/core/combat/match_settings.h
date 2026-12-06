#ifndef HAMOOPI_MATCH_SETTINGS_H
#define HAMOOPI_MATCH_SETTINGS_H

#include "match.h"

typedef enum {
    SETTING_ROUNDS, SETTING_TIME, SETTING_P1_ENERGY, SETTING_P1_SPECIAL,
    SETTING_P2_ENERGY, SETTING_P2_SPECIAL, MATCH_SETTING_COUNT
} MatchSetting;

enum { MATCH_SETTINGS_SAVE_SIZE = 4 + MATCH_SETTING_COUNT * 2 + 2 };

typedef struct {
    int values[MATCH_SETTING_COUNT];
} MatchSettings;

extern const MatchSettings match_settings_defaults;

int match_setting_clamp(MatchSetting field, int value);
void match_settings_adjust(MatchSettings *settings, MatchSetting field, int direction);
void match_settings_apply(const MatchSettings *settings, MatchRules *rules, MatchSetup *setup);
void match_settings_encode(const MatchSettings *settings, FightU8 bytes[MATCH_SETTINGS_SAVE_SIZE]);
/* On failure, leaves the caller's settings unchanged. */
int match_settings_decode(MatchSettings *settings, const FightU8 bytes[MATCH_SETTINGS_SAVE_SIZE]);

#endif
