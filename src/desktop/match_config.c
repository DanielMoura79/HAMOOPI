#include "match_config.h"

#include "globals.h"

static const char *const keys[MATCH_SETTING_COUNT] = {
    "rounds", "time", "P1_Energy", "P1_Special", "P2_Energy", "P2_Special"
};

static MatchSettings current_settings(void) {
    return (MatchSettings){{RoundTotal, RoundTime / ROUND_TICKS_PER_SECOND,
                            P[1].Energy, P[1].Special, P[2].Energy, P[2].Special}};
}

static void present_settings(const MatchSettings *settings) {
    const int *v = settings->values;
    RoundTotal = v[SETTING_ROUNDS];
    RoundTime = round_clock_start(v[SETTING_TIME]);
    P[1].Energy = v[SETTING_P1_ENERGY];
    P[1].Special = v[SETTING_P1_SPECIAL];
    P[2].Energy = v[SETTING_P2_ENERGY];
    P[2].Special = v[SETTING_P2_SPECIAL];
}

void desktop_match_config_load(MatchSettings *settings) {
    MatchSettings loaded;
    set_config_file("SETUP.ini");
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        loaded.values[i] = match_setting_clamp(i, get_config_int("CONFIG", keys[i], match_settings_defaults.values[i]));
    }
    present_settings(&loaded);
    if (settings) {
        *settings = loaded;
    }
}

void desktop_match_config_save(void) {
    MatchSettings settings = current_settings();
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        set_config_int("CONFIG", keys[i], match_setting_clamp(i, settings.values[i]));
    }
}

void desktop_match_config_adjust(MatchSetting field, int direction) {
    MatchSettings settings = current_settings();
    match_settings_adjust(&settings, field, direction);
    present_settings(&settings);
}
