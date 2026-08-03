/* platform_switch.c - Nintendo Switch homebrew host (devkitPro / libnx). */

#include "platform_host.h"
#include "platform.h"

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
}

uint32_t platform_host_extra_sdl_init_flags(void) {
    return (uint32_t)(SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER);
}

void platform_host_post_sdl_init(void) {
    /* Joy-Con / Pro Controller need an explicit open on Switch SDL. */
    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        SDL_Joystick *joy = SDL_JoystickOpen(i);
        if (!joy) {
            fprintf(stderr, "SDL_JoystickOpen(%d) failed: %s\n", i, SDL_GetError());
        }
    }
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
    if (width) {
        *width = 1280;
    }
    if (height) {
        *height = 720;
    }
}

void platform_host_apply_display_defaults(int *width, int *height, int *fullscreen) {
    if (width) {
        *width = 1280;
    }
    if (height) {
        *height = 720;
    }
    if (fullscreen) {
        *fullscreen = 1;
    }
}

uint32_t platform_host_window_flags(void) {
    /* Native dock/handheld size; Switch SDL presents as fullscreen display. */
    return (uint32_t)SDL_WINDOW_FULLSCREEN;
}

void platform_host_clamp_buffer_size(int *width, int *height) {
    /* Avoid 2560x1920 scratch buffers (~40MB+); 2x 640x480 gameplay fits here. */
    if (width && *width > 1280) {
        *width = 1280;
    }
    if (height && *height > 960) {
        *height = 960;
    }
}

int platform_host_should_continue(void) {
    return appletMainLoop() ? 1 : 0;
}
