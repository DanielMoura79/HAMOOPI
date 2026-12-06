#ifndef HAMOOPI_SNES_FIGHT_PLATFORM_H
#define HAMOOPI_SNES_FIGHT_PLATFORM_H

#include <snes.h>

#define HAMOOPI_SNES
#define SCREEN_W 256

typedef struct {
    const u8 *tiles;
    const u8 *pieces;
    u16 bytes;
    u8 count;
} ObjFrame;

typedef struct {
    const ObjFrame *frames;
    const u16 *palette;
    u16 width;
} SpriteDefinition;

typedef struct {
    const SpriteDefinition *definition;
    u16 frame;
    s16 x;
    s16 y;
    u8 flipped;
    u8 visible;
} Sprite;

#define BUTTON_UP KEY_UP
#define BUTTON_DOWN KEY_DOWN
#define BUTTON_LEFT KEY_LEFT
#define BUTTON_RIGHT KEY_RIGHT
#define BUTTON_A KEY_Y
#define BUTTON_B KEY_X
#define BUTTON_C KEY_L
#define BUTTON_X KEY_B
#define BUTTON_Y KEY_A
#define BUTTON_Z KEY_R
#define HIDDEN 0
#define VISIBLE 1

#define SPR_setDefinition(s, value) ((s)->definition = (value))
#define SPR_defragVRAM() ((void)0)
#define SPR_setFrame(s, value) ((s)->frame = (value))
#define SPR_setAnimAndFrame(s, anim, value) SPR_setFrame(s, value)
#define SPR_setHFlip(s, value) ((s)->flipped = (value))
#define SPR_setVisibility(s, value) ((s)->visible = (value))
void SPR_setPosition(Sprite *sprite, s16 x, s16 y);

typedef u8 SoundPCMChannel;
enum { SOUND_PCM_CH1, SOUND_PCM_CH2, SOUND_PCM_CH3, SOUND_PCM_CH4 };

#define SND_PCM4_startPlay(sample, size, channel, loop) audio_play(sample, channel)
void audio_play(u8 sample, u8 channel);

#endif
