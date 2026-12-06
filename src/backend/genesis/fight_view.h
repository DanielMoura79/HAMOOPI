#ifndef HAMOOPI_FIGHT_VIEW_H
#define HAMOOPI_FIGHT_VIEW_H

#include <genesis.h>
#include "../../core/combat/combat_read.h"

#ifndef SCREEN_W
#define SCREEN_W 320
#endif

const SpriteDefinition *fight_view_sprite(u8 kind, u16 state);
void fight_view_bind(u8 player, u8 kind, Sprite *body, Sprite *projectile, Sprite *shadow);
void fight_view_set_camera(s16 cam);
s16 fight_view_camera(void);
void fight_view_prepare(const FighterRead *a, const FighterRead *b);
void fight_view_place(u8 player, const FighterRead *fighter);
void fight_view_place_shadow(u8 player, const FighterRead *fighter, int bitmap_flip);
void sprite_set_definition(Sprite *sprite, const SpriteDefinition *def);

#endif
