#ifndef HAMOOPI_MATCH_OPTIONS_H
#define HAMOOPI_MATCH_OPTIONS_H

#include "../core/combat/match_settings.h"

enum { MATCH_OPTION_LINE_SIZE = 22 };

MatchSetting match_option_move(MatchSetting field, int direction);
void match_option_line(const MatchSettings *settings, MatchSetting field, int selected,
                       char line[MATCH_OPTION_LINE_SIZE]);

#endif
