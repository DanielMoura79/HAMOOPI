#include "platform_genesis.h"

#include "fight_audio.h"
#include "../../core/combat/fight_input.h"
#include "select_mini.h"
#include "stage.h"

typedef struct {
    const u8 *data;
    u32 size;
} GenesisSample;

static const GenesisSample samples[] = {
#define SOUND_ASSET(id, asset) [id] = { asset, sizeof(asset) },
#include "../../game_data/presentation/sound_assets.inc"
#undef SOUND_ASSET
};

void platform_genesis_begin_scene(bool suspend_interrupts, bool blank) {
    if (suspend_interrupts) {
        SYS_disableInts();
    }
    VDP_init();
    if (blank) {
        VDP_setEnable(FALSE);
    }
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(TRUE);
    VDP_setBackgroundColor(0);
}

void platform_genesis_end_setup(void) {
    SYS_enableInts();
}

void platform_genesis_show(void) {
    /* Let sprite tile uploads settle while the display is blank. */
    platform_genesis_present();
    platform_genesis_present();
    VDP_setEnable(TRUE);
}

void platform_genesis_scroll(s16 camera_x) {
    VDP_setHorizontalScroll(BG_B, (s16)-camera_x);
}

void platform_genesis_present(void) {
    SPR_update();
    platform_genesis_idle();
}

void platform_genesis_idle(void) {
    SYS_doVBlankProcess();
}

u16 platform_genesis_pad(u16 player) {
    return JOY_readJoypad(player);
}

void platform_genesis_load_sram(u8 *bytes, u16 size) {
    SRAM_enableRO();
    for (u16 i = 0; i < size; i++) {
        bytes[i] = SRAM_readByte(i);
    }
    SRAM_disable();
}

void platform_genesis_save_sram(const u8 *bytes, u16 size) {
    SRAM_enable();
    for (u16 i = 0; i < size; i++) {
        SRAM_writeByte(i, bytes[i]);
    }
    SRAM_disable();
}

u16 platform_genesis_combat_input(u16 buttons) {
    return ((buttons & BUTTON_UP) ? FIGHT_UP : 0) |
           ((buttons & BUTTON_DOWN) ? FIGHT_DOWN : 0) |
           ((buttons & BUTTON_LEFT) ? FIGHT_LEFT : 0) |
           ((buttons & BUTTON_RIGHT) ? FIGHT_RIGHT : 0) |
           ((buttons & BUTTON_A) ? FIGHT_LIGHT_PUNCH : 0) |
           ((buttons & BUTTON_B) ? FIGHT_MEDIUM_PUNCH : 0) |
           ((buttons & BUTTON_C) ? FIGHT_HEAVY_PUNCH : 0) |
           ((buttons & BUTTON_X) ? FIGHT_LIGHT_KICK : 0) |
           ((buttons & BUTTON_Y) ? FIGHT_MEDIUM_KICK : 0) |
           ((buttons & BUTTON_Z) ? FIGHT_HEAVY_KICK : 0);
}

u32 platform_genesis_ticks(void) {
    return vtimer;
}

u16 platform_genesis_video_hz(void) {
    return IS_PAL_SYSTEM ? 50 : 60;
}

u16 platform_genesis_cpu_load(void) {
    return SYS_getCPULoad();
}

void platform_genesis_audio_init(void) {
    Z80_loadDriver(Z80_DRIVER_PCM4, TRUE);
}

void fight_play_sound(FightU8 sample, SoundPCMChannel channel) {
    SND_PCM4_startPlay(samples[sample].data, samples[sample].size, channel, FALSE);
}

void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact) {
    SoundPCMChannel channel = player ? SOUND_PCM_CH2 : SOUND_PCM_CH1;
    if (impact) {
        channel = player ? SOUND_PCM_CH4 : SOUND_PCM_CH3;
    }
    fight_play_sound(sample, channel);
}
