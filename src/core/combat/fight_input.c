#include "fight_input.h"

const FightU16 fight_attack_buttons[FIGHT_ATTACK_COUNT] = {
    FIGHT_LIGHT_PUNCH, FIGHT_MEDIUM_PUNCH, FIGHT_HEAVY_PUNCH,
    FIGHT_LIGHT_KICK, FIGHT_MEDIUM_KICK, FIGHT_HEAVY_KICK
};

FightU8 fight_input_first_attack(FightU16 input) {
    FightU8 i;
    if (input & (FIGHT_LIGHT_PUNCH | FIGHT_MEDIUM_PUNCH | FIGHT_HEAVY_PUNCH |
                 FIGHT_LIGHT_KICK | FIGHT_MEDIUM_KICK | FIGHT_HEAVY_KICK)) {
        for (i = 0; i < FIGHT_ATTACK_COUNT; i++) {
            if (input & fight_attack_buttons[i]) {
                return i + 1;
            }
        }
    }
    return 0;
}

FightU8 fight_input_direction(FightU16 joy) {
    int down = (joy & FIGHT_DOWN) != 0;
    int up = (joy & FIGHT_UP) != 0;
    int left = (joy & FIGHT_LEFT) != 0;
    int right = (joy & FIGHT_RIGHT) != 0;
    if (down && right) {
        return 3;
    }
    if (down && left) {
        return 1;
    }
    if (up && right) {
        return 9;
    }
    if (up && left) {
        return 7;
    }
    if (down) {
        return 2;
    }
    if (up) {
        return 8;
    }
    if (left) {
        return 4;
    }
    if (right) {
        return 6;
    }
    return 0;
}
