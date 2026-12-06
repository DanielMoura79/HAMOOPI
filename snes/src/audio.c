#include "audio.h"

static brrsamples sound[SOUND_COUNT];
static u8 pending = SOUND_COUNT;

void audio_init(void)
{
    u8 i;

    spcBoot();
    spcAllocateSoundRegion(sound_pages);
    for (i = 0; i < SOUND_COUNT; i++) {
        spcSetSoundDataEntry(12, 8, 4, samples[i].size, (u8 *)samples[i].data, &sound[i]);
    }
}

void audio_play(u8 sample, u8 channel)
{
    (void)channel;
    pending = sample;
}

void audio_process(void)
{
    if (pending != SOUND_COUNT) {
        spcSetSoundTableEntry(&sound[pending]);
        spcPlaySound(0);
        pending = SOUND_COUNT;
    }
    spcProcess();
}
