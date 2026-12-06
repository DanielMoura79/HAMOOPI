#include <snes/sound.h>

#include "audio.h"

static brrsamples sound[SOUND_CUE_COUNT];
static u8 pending = SOUND_CUE_COUNT;

void audio_init(void)
{
    u8 i;

    spcBoot();
    spcAllocateSoundRegion(sound_pages);
    for (i = 0; i < SOUND_CUE_COUNT; i++) {
        spcSetSoundDataEntry(12, 8, 4, samples[i].size, (u8 *)samples[i].data, &sound[i]);
    }
}

void fight_play_sound(FightU8 sample)
{
    pending = sample;
}

void audio_process(void)
{
    if (pending != SOUND_CUE_COUNT) {
        spcSetSoundTableEntry(&sound[pending]);
        spcPlaySound(0);
        pending = SOUND_CUE_COUNT;
    }
    spcProcess();
}

void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact) {
    (void)player;
    (void)impact;
    fight_play_sound(sample);
}
