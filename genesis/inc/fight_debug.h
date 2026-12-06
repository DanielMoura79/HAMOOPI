#ifndef FIGHT_DEBUG_H
#define FIGHT_DEBUG_H

#include "../../src/backend/genesis/fight_view.h"

#define FIGHT_DEBUG_TILES 3

void fight_debug_init(u16 first_tile);
void fight_debug_poll(u16 joy1, u16 joy2);
u16 fight_debug_pad(u16 joy);
void fight_debug_draw(const struct MatchState *match, const FighterRead *p1, const FighterRead *p2);
void fight_debug_presented(bool stepped);

#endif
