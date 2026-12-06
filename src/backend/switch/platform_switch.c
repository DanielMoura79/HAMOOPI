/* platform_switch.c - Nintendo Switch homebrew host (devkitPro / libnx). */

#include "../sdl/platform_host.h"
#include "../sdl/platform.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>

#include <switch.h>

int platform_host_pre_sdl_init(void) {
    Result rc = romfsInit();
    if (R_FAILED(rc)) {
        fprintf(stderr, "romfsInit failed: 0x%x\n", rc);
        return -1;
    }
    return 0;
}

void platform_host_set_sdl_hints(void) {
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengles2");
    /* Switch display updates more reliably with vsync on. */
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "1");
}

uint32_t platform_host_extra_sdl_init_flags(void) {
    /* Joystick/gamecontroller already enabled in platform_init for all hosts. */
    return 0;
}

void platform_host_post_sdl_init(void) {
    /* Controllers are opened by platform_init. */
}

int platform_host_resolve_base_path(char *out, size_t out_sz) {
    if (!out || out_sz == 0) {
        return 0;
    }
    strncpy(out, "romfs:/", out_sz - 1);
    out[out_sz - 1] = '\0';
    return 1;
}

int platform_host_path_is_absolute(const char *path) {
    if (!path) {
        return 0;
    }
    /* libnx device paths */
    if (strncmp(path, "romfs:", 6) == 0 || strncmp(path, "sdmc:", 5) == 0) {
        return 1;
    }
    return 0;
}

void platform_host_adjust_gfx_mode(int *mode, int *width, int *height) {
    if (mode) {
        *mode = PGFX_AUTODETECT_FULLSCREEN;
    }
    /* Fullscreen SwapChain at native 720p; logical backbuffer stays 640x480. */
    if (width) {
        *width = 1280;
    }
    if (height) {
        *height = 720;
    }
}

void platform_host_apply_display_defaults(int *width, int *height, int *fullscreen) {
    /* Keep logical window at base res; GPU scales the 640x480 present to 720p.
     * Avoids clearing/compositing 1280x720 software layers every frame. */
    if (width) {
        *width = 640;
    }
    if (height) {
        *height = 480;
    }
    if (fullscreen) {
        *fullscreen = 1;
    }
}

uint32_t platform_host_window_flags(void) {
    /* Native dock/handheld size; Switch SDL presents as fullscreen display.
     * The SDL3 Switch driver refuses to create a window unless EGL is loaded,
     * which only happens when SDL_WINDOW_OPENGL is requested. */
    return (uint32_t)(SDL_WINDOW_FULLSCREEN | SDL_WINDOW_OPENGL);
}

void platform_host_clamp_buffer_size(int *width, int *height) {
    /* Must fit 2x stage blit (e.g. 717x260 -> 1434x520). Tighter than desktop
     * 2560x1920, but large enough for shipped backgrounds. */
    if (width && *width > 1600) {
        *width = 1600;
    }
    if (height && *height > 800) {
        *height = 800;
    }
}

int platform_host_prefer_vsync(void) {
    return 1;
}

int platform_host_software_fps_limit(void) {
    /* Vsync already paces frames; SDL_Delay would double-wait. */
    return 0;
}

void platform_host_apply_game_defaults(int *draw_shadows, int *zoom) {
    /* Soft shadow scans are very expensive on Switch CPU. */
    if (draw_shadows) {
        *draw_shadows = 0;
    }
    /* 2x stretch path needs huge buffers; keep 1:1 software compose. */
    if (zoom) {
        *zoom = 0;
    }
}

int platform_host_menu_text_shadows(void) {
    /* Each textprintf is a TTF_Render + alloc; skip drop shadows in menus. */
    return 0;
}

int platform_host_stage_gpu(void) {
    /* GLES stage present was crashing at match start. Keep software compose. */
    return 0;
}

int platform_host_should_continue(void) {
    return appletMainLoop() ? 1 : 0;
}
