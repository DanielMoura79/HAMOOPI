#ifndef HAMOOPI_FIGHT_INPUT_H
#define HAMOOPI_FIGHT_INPUT_H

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

#endif
