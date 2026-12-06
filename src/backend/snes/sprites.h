#ifndef HAMOOPI_SNES_SPRITES_H
#define HAMOOPI_SNES_SPRITES_H

#include <snes/input.h>

#define SCREEN_W 256

typedef struct {
    const u8 *tiles;
    const u8 *pieces;
    u16 bytes;
    u8 count;
} SnesObjFrame;

typedef struct {
    const SnesObjFrame *frames;
    const u16 *palette;
    u16 width;
} SnesSpriteDefinition;

typedef struct {
    const SnesSpriteDefinition *definition;
    u16 frame;
    s16 x;
    s16 y;
    u8 flipped;
    u8 visible;
} SnesSprite;

#endif
