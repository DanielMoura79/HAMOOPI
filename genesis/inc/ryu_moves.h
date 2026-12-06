#ifndef RYU_MOVES_H
#define RYU_MOVES_H

#include <genesis.h>

typedef struct {
    u16 state;
    u8 frames;
    u16 anchor_x;
    u16 anchor_y;
    u16 cell_w;
    s16 hspeed;
    s16 vspeed_tenth;
    u16 gravity_tenth;
    const u8 *time;
    const SpriteDefinition *sprite;
} RyuMove;

extern const RyuMove ryu_moves[];
extern const u16 ryu_move_count;

#endif
