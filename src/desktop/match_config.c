#include "match_config.h"

#include "globals.h"
#include "catalog.h"
#include "match_config_keys.h"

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
    const MatchSettings *defaults = desktop_catalog_match_defaults();
    set_config_file("SETUP.lua");
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        loaded.values[i] = match_setting_clamp(i, get_config_int("CONFIG", match_config_keys[i],
                                                               defaults->values[i]));
    }
    present_settings(&loaded);
    if (settings) {
        *settings = loaded;
    }
}

void desktop_match_config_save(void) {
    MatchSettings settings = current_settings();
    for (int i = 0; i < MATCH_SETTING_COUNT; i++) {
        set_config_int("CONFIG", match_config_keys[i], match_setting_clamp(i, settings.values[i]));
    }
}

void desktop_match_config_adjust(MatchSetting field, int direction) {
    MatchSettings settings = current_settings();
    match_settings_adjust(&settings, field, direction);
    present_settings(&settings);
}
