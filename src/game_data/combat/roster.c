#include "roster.h"

const char *const console_fighter_names[CONSOLE_FIGHTER_COUNT] = {
    "Char Template!", "Ryu", "RyuSSF2T"
};

const char *const console_stage_names[CONSOLE_STAGE_COUNT] = {
    "Background 1", "Background 2", "Guile HD"
};

FightU8 console_fighter_kind(FightU8 slot) {
    return slot != 0;
}

const FightMoveset *console_moveset(FightU8 kind) {
    return kind == 0 ? &tpl_moveset : &ryu_moveset;
}
