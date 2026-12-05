#ifndef HAMOOPI_PLAYER_H
#define HAMOOPI_PLAYER_H

#include "../backend/platform_compat.h"
#include "../core/types.h"
#include "../core/globals.h"

// Player state management functions
void load_players();
void player_state(int Player, int State, int AnimIndex, int QtdeFrames);
void add_table_atlas(int PlayerInd, int State, int AnimIndex, int TotImg);
int FindAtlasLine(int player, int state, int anim);
void new_fireball(int Player);
void new_hitbox(int Qtde_HitBoxes);

#endif // HAMOOPI_PLAYER_H
