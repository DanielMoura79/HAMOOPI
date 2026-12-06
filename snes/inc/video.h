#ifndef HAMOOPI_SNES_VIDEO_H
#define HAMOOPI_SNES_VIDEO_H

#include "genesis.h"

typedef struct {
    const u8 *tiles;
    const u8 *map;
    const u16 *palette;
    u16 bytes;
    u8 wide;
} Background;

enum { TEXT_WHITE = 1, TEXT_BLUE, TEXT_RED, TEXT_YELLOW };
enum { METER_LIFE = TEXT_YELLOW, METER_SPECIAL = TEXT_BLUE };

void video_scene(const Background *background, u16 scroll);
void video_show(void);
void video_scroll(u16 scroll);
void video_present(void);
u8 video_pending(void);
void video_text(u8 x, u8 y, const char *text, u8 color);
void video_center(u8 y, const char *text, u8 color);
void video_clear_row(u8 y);
void video_meter(u8 x, u8 y, s16 value, s16 trail, u8 fill, u8 count, u8 reverse);
void video_bodies(Sprite *left, Sprite *right);
void video_effects(Sprite *shots, Sprite *sparks, Sprite *shadows);
void video_box(s16 x1, s16 y1, s16 x2, s16 y2, u8 color);

#endif
