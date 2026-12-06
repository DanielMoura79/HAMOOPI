#ifndef HAMOOPI_FIGHT_VIEW_H
#define HAMOOPI_FIGHT_VIEW_H

#include <genesis.h>
#include "../../core/combat/fighter.h"

#ifndef SCREEN_W
#define SCREEN_W 320
#endif

const SpriteDefinition *fight_view_sprite(u8 kind, u16 state);
void fight_view_bind(u8 player, Sprite *body, Sprite *projectile, Sprite *shadow);
void fighter_set_camera(s16 cam);
s16 fighter_camera(void);
void fighter_shake_prepare(const Fighter *a, const Fighter *b);
void fighter_place(const Fighter *fighter);
void fighter_shadow_place(const Fighter *fighter, int bitmap_flip);
void sprite_set_definition(Sprite *sprite, const SpriteDefinition *def);

#endif
