#ifndef HAMOOPI_SNES_AUDIO_H
#define HAMOOPI_SNES_AUDIO_H

#include "genesis.h"
#include "stage.h"

typedef struct {
    const u8 *data;
    u16 size;
} Sample;

enum { SOUND_COUNT = choice + 1 };
extern const Sample samples[SOUND_COUNT];
extern const u8 sound_pages;

void audio_init(void);
void audio_process(void);

#endif
