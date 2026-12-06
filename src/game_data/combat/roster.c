#include "roster.h"

const FightMoveset *console_moveset(FightU8 kind) {
    return kind == 0 ? &tpl_moveset : &ryu_moveset;
}
