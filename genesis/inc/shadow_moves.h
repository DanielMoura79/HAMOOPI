#ifndef SHADOW_MOVES_H
#define SHADOW_MOVES_H

#include <genesis.h>

typedef struct {
    u16 state;
    u8 frames;
    u16 anchor_x;
    u16 cell_w;
    const u8 *visual_h;
    const SpriteDefinition *sprite;
} ShadowMove;

const ShadowMove *shadow_move(u16 state);

#endif
