#ifndef RYU_BOXES_H
#define RYU_BOXES_H

#include <genesis.h>

typedef struct {
    u16 state;
    u8 frame;
    u8 hit_on;
    u8 hurt_on;
    s16 hx1;
    s16 hy1;
    s16 hx2;
    s16 hy2;
    s16 ux1;
    s16 uy1;
    s16 ux2;
    s16 uy2;
} RyuBox;

/* Tables passed here are sorted by state, then frame. */
const RyuBox *ryu_box_lookup(const RyuBox *boxes, u16 count, u16 state, u8 frame);
const RyuBox *ryu_box(u16 state, u8 frame);

#endif
