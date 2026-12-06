#ifndef HAMOOPI_SNES_AUDIO_H
#define HAMOOPI_SNES_AUDIO_H

#include "sprites.h"
#include "../../presentation/sound_cues.h"

typedef struct {
    const u8 *data;
    u16 size;
} Sample;

extern const Sample samples[SOUND_CUE_COUNT];
extern const u8 sound_pages;

void audio_init(void);
void audio_process(void);
void fight_play_sound(FightU8 sample);

#endif
