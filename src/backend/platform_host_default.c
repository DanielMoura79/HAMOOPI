/* platform_host_default.c - Desktop / generic host (no special target). */

#include "platform_host.h"

int platform_host_pre_sdl_init(void) {
    return 0;
}

void platform_host_set_sdl_hints(void) {
    /* Common hints are set in platform_sdl3.c; no host extras. */
}

uint32_t platform_host_extra_sdl_init_flags(void) {
    return 0;
}

void platform_host_post_sdl_init(void) {
}

int platform_host_resolve_base_path(char *out, size_t out_sz) {
    (void)out;
    (void)out_sz;
    return 0;
}

int platform_host_path_is_absolute(const char *path) {
    (void)path;
    return 0;
}

void platform_host_adjust_gfx_mode(int *mode, int *width, int *height) {
    (void)mode;
    (void)width;
    (void)height;
}

void platform_host_apply_display_defaults(int *width, int *height, int *fullscreen) {
    (void)width;
    (void)height;
    (void)fullscreen;
}

uint32_t platform_host_window_flags(void) {
    return 0;
}

void platform_host_clamp_buffer_size(int *width, int *height) {
    (void)width;
    (void)height;
}

int platform_host_prefer_vsync(void) {
    return 0;
}

int platform_host_software_fps_limit(void) {
    return 1;
}

void platform_host_apply_game_defaults(int *draw_shadows, int *zoom) {
    (void)draw_shadows;
    (void)zoom;
}

int platform_host_menu_text_shadows(void) {
    return 1;
}

int platform_host_stage_gpu(void) {
    return 1;
}

int platform_host_should_continue(void) {
    return 1;
}
