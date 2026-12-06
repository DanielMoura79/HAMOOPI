#ifndef HAMOOPI_SNES_FIGHT_VIEW_H
#define HAMOOPI_SNES_FIGHT_VIEW_H

#include "sprites.h"
#include "../../core/combat/fighter.h"

void fight_view_bind(u8 player, SnesSprite *body, SnesSprite *projectile, SnesSprite *shadow);
void fighter_set_camera(s16 cam);
s16 fighter_camera(void);
void fighter_shake_prepare(const Fighter *a, const Fighter *b);
void fighter_place(const Fighter *fighter);
void hit_spark_init(SnesSprite *slots);
void hit_spark_clear(void);
void hit_spark_place(s16 camera_x);

#endif
