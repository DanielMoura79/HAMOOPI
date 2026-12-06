#include "match_options.h"

static const char *const labels[] = {
    "ROUNDS", "TIME (SECONDS)", "P1 HEALTH", "P1 SPECIAL", "P2 HEALTH", "P2 SPECIAL"
};

MatchSetting match_option_move(MatchSetting field, int direction) {
    return (field + direction + MATCH_SETTING_COUNT) % MATCH_SETTING_COUNT;
}

void match_option_line(const MatchSettings *settings, MatchSetting field, int selected,
                       char line[MATCH_OPTION_LINE_SIZE]) {
    const char *label = labels[field];
    int value = settings->values[field];
    int i = 0;
    line[0] = selected ? '>' : ' ';
    line[1] = ' ';
    while (label[i]) {
        line[i + 2] = label[i];
        i++;
    }
    for (i += 2; i < MATCH_OPTION_LINE_SIZE - 1; i++) {
        line[i] = ' ';
    }
    for (i = MATCH_OPTION_LINE_SIZE - 2; i > 16; i--) {
        line[i] = '0' + value % 10;
        value /= 10;
        if (!value) {
            break;
        }
    }
    line[MATCH_OPTION_LINE_SIZE - 1] = 0;
}
