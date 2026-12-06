#ifndef HAMOOPI_PLATFORM_GENESIS_H
#define HAMOOPI_PLATFORM_GENESIS_H

#include <genesis.h>

void platform_genesis_begin_scene(bool suspend_interrupts, bool blank);
void platform_genesis_end_setup(void);
void platform_genesis_show(void);
void platform_genesis_scroll(s16 camera_x);
void platform_genesis_present(void);
void platform_genesis_idle(void);
u16 platform_genesis_pad(u16 player);
u16 platform_genesis_combat_input(u16 buttons);
u32 platform_genesis_ticks(void);
u16 platform_genesis_video_hz(void);
u16 platform_genesis_cpu_load(void);
void platform_genesis_audio_init(void);
void platform_genesis_load_sram(u8 *bytes, u16 size);
void platform_genesis_save_sram(const u8 *bytes, u16 size);

#endif
