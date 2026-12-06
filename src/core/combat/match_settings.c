#include "match_settings.h"

#include "fight_limits.h"

const MatchSettings match_settings_defaults = {{
    MATCH_DEFAULT_ROUNDS, MATCH_DEFAULT_TIME, MAX_ENERGY, MATCH_DEFAULT_SPECIAL, MAX_ENERGY, MATCH_DEFAULT_SPECIAL
}};

static const int maximum[MATCH_SETTING_COUNT] = {5, 99, MAX_ENERGY, MAX_SPECIAL, MAX_ENERGY, MAX_SPECIAL};
static const int minimum[MATCH_SETTING_COUNT] = {1, 1, 0, 0, 0, 0};
static const int edit_minimum[MATCH_SETTING_COUNT] = {1, 10, 100, 0, 100, 0};
static const int edit_step[MATCH_SETTING_COUNT] = {1, 1, 100, 100, 100, 100};
static const FightU8 signature[] = {'H', 'M', 'S', 1};

int match_setting_clamp(MatchSetting field, int value) {
    return value < minimum[field] ? minimum[field] : value > maximum[field] ? maximum[field] : value;
}

void match_settings_adjust(MatchSettings *settings, MatchSetting field, int direction) {
    int value = settings->values[field] + (direction < 0 ? -edit_step[field] : edit_step[field]);
    settings->values[field] = value < edit_minimum[field] ? edit_minimum[field] : match_setting_clamp(field, value);
}

void match_settings_apply(const MatchSettings *settings, MatchRules *rules, MatchSetup *setup) {
    const int *v = settings->values;
    rules->round_limit = match_setting_clamp(SETTING_ROUNDS, v[SETTING_ROUNDS]);
    setup->clock = round_clock_start(match_setting_clamp(SETTING_TIME, v[SETTING_TIME]));
    setup->energy[0] = match_setting_clamp(SETTING_P1_ENERGY, v[SETTING_P1_ENERGY]);
    setup->energy[1] = match_setting_clamp(SETTING_P2_ENERGY, v[SETTING_P2_ENERGY]);
    setup->special[0] = match_setting_clamp(SETTING_P1_SPECIAL, v[SETTING_P1_SPECIAL]);
    setup->special[1] = match_setting_clamp(SETTING_P2_SPECIAL, v[SETTING_P2_SPECIAL]);
}

/* CRC-16/CCITT-FALSE over the version and payload. */
static FightU16 settings_checksum(const FightU8 *bytes) {
    FightU16 crc = 0xffff;
    int i, bit;
    for (i = 0; i < MATCH_SETTINGS_SAVE_SIZE - 2; i++) {
        crc ^= (FightU16)bytes[i] << 8;
        for (bit = 0; bit < 8; bit++) {
            crc = (FightU16)(crc << 1) ^ (crc & 0x8000 ? 0x1021 : 0);
        }
    }
    return crc;
}

static void put_word(FightU8 *bytes, FightU16 value) {
    bytes[0] = (FightU8)value;
    bytes[1] = (FightU8)(value >> 8);
}

static FightU16 get_word(const FightU8 *bytes) {
    return bytes[0] | ((FightU16)bytes[1] << 8);
}

void match_settings_encode(const MatchSettings *settings, FightU8 bytes[MATCH_SETTINGS_SAVE_SIZE]) {
    int i;
    for (i = 0; i < 4; i++) {
        bytes[i] = signature[i];
    }
    for (i = 0; i < MATCH_SETTING_COUNT; i++) {
        put_word(bytes + 4 + i * 2, match_setting_clamp(i, settings->values[i]));
    }
    put_word(bytes + MATCH_SETTINGS_SAVE_SIZE - 2, settings_checksum(bytes));
}

int match_settings_decode(MatchSettings *settings, const FightU8 bytes[MATCH_SETTINGS_SAVE_SIZE]) {
    MatchSettings saved;
    FightU16 value;
    int i;
    for (i = 0; i < 4; i++) {
        if (bytes[i] != signature[i]) {
            return 0;
        }
    }
    if (get_word(bytes + MATCH_SETTINGS_SAVE_SIZE - 2) != settings_checksum(bytes)) {
        return 0;
    }
    for (i = 0; i < MATCH_SETTING_COUNT; i++) {
        value = get_word(bytes + 4 + i * 2);
        if (value < (FightU16)minimum[i] || value > (FightU16)maximum[i]) {
            return 0;
        }
        saved.values[i] = value;
    }
    *settings = saved;
    return 1;
}
