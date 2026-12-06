#ifndef HAMOOPI_PLAYER_H
#define HAMOOPI_PLAYER_H

#include "../backend/sdl/platform_compat.h"
#include "../desktop/types.h"
#include "../desktop/globals.h"

// Player state management functions
void load_players();
struct FightMoveset;
const struct FightMoveset *player_fight_moveset(int player);
void player_present_fight_frame(int player, int state, int anim, int projectile_state);
void player_state(int Player, int State, int AnimIndex, int QtdeFrames);
void add_table_atlas(int PlayerInd, int State, int AnimIndex, int TotImg);
int FindAtlasLine(int player, int state, int anim);

#endif // HAMOOPI_PLAYER_H
