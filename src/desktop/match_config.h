#ifndef HAMOOPI_DESKTOP_MATCH_CONFIG_H
#define HAMOOPI_DESKTOP_MATCH_CONFIG_H

#include "../core/combat/match_settings.h"

void desktop_match_config_load(MatchSettings *settings);
void desktop_match_config_save(void);
void desktop_match_config_adjust(MatchSetting field, int direction);

#endif
