#ifndef FIGHTER_H
#define FIGHTER_H

#include <genesis.h>

void fighter_init(Sprite *sprite);
void fighter_update(u16 joy);
u16 fighter_state(void);

#endif
