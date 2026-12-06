#ifndef HAMOOPI_SNES_FIGHT_VIEW_H
#define HAMOOPI_SNES_FIGHT_VIEW_H

#include "sprites.h"
#include "../../core/combat/combat_read.h"

void fight_view_bind(u8 player, u8 kind, SnesSprite *body, SnesSprite *projectile, SnesSprite *shadow);
void fight_view_set_camera(s16 cam);
s16 fight_view_camera(void);
void fight_view_prepare(const FighterRead *a, const FighterRead *b);
void fight_view_place(u8 player, const FighterRead *fighter);
void hit_spark_init(SnesSprite *slots);
void hit_spark_clear(void);
void hit_spark_place(s16 camera_x);

#endif
