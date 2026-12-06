#ifndef HAMOOPI_FIGHT_INPUT_H
#define HAMOOPI_FIGHT_INPUT_H

#include "fight_types.h"

/* Directions occupy the low four bits. The attack commands occupy bits 4–9. */
enum {
    FIGHT_RIGHT = 1 << 0,
    FIGHT_LEFT = 1 << 1,
    FIGHT_DOWN = 1 << 2,
    FIGHT_UP = 1 << 3,
    FIGHT_HEAVY_KICK = 1 << 4,
    FIGHT_HEAVY_PUNCH = 1 << 5,
    FIGHT_MEDIUM_PUNCH = 1 << 6,
    FIGHT_MEDIUM_KICK = 1 << 7,
    FIGHT_LIGHT_PUNCH = 1 << 8,
    FIGHT_LIGHT_KICK = 1 << 9
};

enum { FIGHT_ATTACK_COUNT = 6 };
/* Order follows the command history and the on-screen input display. */
extern const FightU16 fight_attack_buttons[FIGHT_ATTACK_COUNT];

/* Numeric keypad direction, or zero when the pad is neutral. */
FightU8 fight_input_direction(FightU16 input);
FightU8 fight_input_first_attack(FightU16 input);

#endif
