// platform_sdl3.c - SDL3 implementation of platform abstraction layer

#include "platform.h"
#include "platform_host.h"
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "minIni.h"


// Global state
static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_screen_texture = NULL;
static PlatformBitmap *g_screen = NULL;
static const bool *g_sdl_key_state = NULL;
static MIX_Mixer *g_mixer = NULL;
static MIX_Track *g_music_track = NULL;
static float g_digi_gain = 1.0f;
static float g_midi_gain = 1.0f;
static int g_key_state_size = 0;
static void (*g_close_callback)(void) = NULL;
static int g_window_w = 0;
static int g_window_h = 0;
static int g_back_w = 640;
static int g_back_h = 480;
/* Directory of the executable (SDL_GetBasePath). Used to resolve relative
 * asset/config paths without mutating the process working directory. */
static char g_base_path[1024] = "";

#define PLATFORM_MAX_PADS 2
#define PLATFORM_STICK_DEADZONE 16000

typedef struct PlatformPadBinds {
    int up, down, left, right;
    int bt1, bt2, bt3, bt4, bt5, bt6;
    int select, start;
} PlatformPadBinds;

static PlatformPadBinds g_pad_binds[PLATFORM_MAX_PADS];
static SDL_Gamepad *g_pads[PLATFORM_MAX_PADS];
static SDL_Joystick *g_joys[PLATFORM_MAX_PADS];
static int g_pad_binds_set = 0;

static SDL_PixelFormat g_tex_format = SDL_PIXELFORMAT_ARGB8888;
static SDL_Texture *g_stage_bg_tex = NULL;
static SDL_Texture *g_overlay_tex = NULL;
static int g_overlay_tex_w = 0;
static int g_overlay_tex_h = 0;
static SDL_Surface *g_stage_bg_src = NULL;
static int g_stage_bg_w = 0;
static int g_stage_bg_h = 0;
static int g_stage_gpu_disabled = 0;

typedef struct GpuSpriteSlot {
    SDL_Texture *tex;
    PlatformBitmap *bmp;
    int cache_key;
    int w;
    int h;
} GpuSpriteSlot;

static GpuSpriteSlot g_sprite_slots[PLATFORM_GPU_SPRITE_SLOTS];

static void release_stage_gpu_textures(void);

// Drawing state
static int g_drawing_mode = PDRAW_MODE_SOLID;
static int g_trans_alpha = 255;

// Reusable flip scratch buffers (avoid alloc/free every call)
static SDL_Surface *g_hflip_surface = NULL;
static SDL_Surface *g_vflip_surface = NULL;
static SDL_Surface *g_vhflip_surface = NULL;
static SDL_Surface *create_argb_surface(int w, int h) {
    return SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ARGB8888);
}

static SDL_Surface *ensure_scratch_surface(SDL_Surface **slot, int w, int h) {
    if (!slot) {
        return NULL;
    }
    if (*slot && ((*slot)->w < w || (*slot)->h < h)) {
        SDL_DestroySurface(*slot);
        *slot = NULL;
    }
    if (!*slot) {
        *slot = create_argb_surface(w, h);
    }
    return *slot;
}

static void copy_colorkey(SDL_Surface *src, SDL_Surface *dst) {
    Uint32 key = 0;
    if (!src || !dst) {
        return;
    }
    if (SDL_GetSurfaceColorKey(src, &key)) {
        SDL_SetSurfaceColorKey(dst, true, key);
    }
}

static int ensure_mixer(void) {
    SDL_AudioSpec spec;

    if (g_mixer) {
        return 1;
    }
    if (!MIX_Init()) {
        fprintf(stderr, "MIX_Init failed: %s\n", SDL_GetError());
        return 0;
    }
    SDL_zero(spec);
    spec.format = SDL_AUDIO_S16;
    spec.channels = 2;
    spec.freq = 44100;
    g_mixer = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!g_mixer) {
        fprintf(stderr, "MIX_CreateMixerDevice failed: %s\n", SDL_GetError());
        return 0;
    }
    return 1;
}

static void play_track_loops(MIX_Track *track, int loop) {
    SDL_PropertiesID props = 0;

    if (!track) {
        return;
    }
    if (loop) {
        props = SDL_CreateProperties();
        SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    }
    MIX_PlayTrack(track, props);
    if (props) {
        SDL_DestroyProperties(props);
    }
}

// Helper function to update screen using renderer and texture
static void update_screen_with_renderer(void) {
    if (g_screen && g_screen->surface && g_renderer && g_screen_texture) {
        // Update texture with screen surface data
        SDL_UpdateTexture(g_screen_texture, NULL,
                        ((SDL_Surface*)g_screen->surface)->pixels,
                        ((SDL_Surface*)g_screen->surface)->pitch);

        // Clear renderer
        SDL_RenderClear(g_renderer);

        // Copy texture to renderer (NULL dest fills the window)
        SDL_RenderTexture(g_renderer, g_screen_texture, NULL, NULL);

        // Present renderer
        SDL_RenderPresent(g_renderer);
    }
}

// Mouse state (exported for compatibility)
volatile int platform_mouse_x = 0;
volatile int platform_mouse_y = 0;
volatile int platform_mouse_b = 0;

// Key mapping from platform keys to SDL scancodes
static SDL_Scancode platform_to_sdl_key[256];

// Translated key state array (Allegro-indexed to SDL state)
static volatile char g_translated_key_state[256];

// Initialize key mapping
static void init_key_mapping(void) {
    memset(platform_to_sdl_key, 0, sizeof(platform_to_sdl_key));

    // Letters
    platform_to_sdl_key[PKEY_A] = SDL_SCANCODE_A;
    platform_to_sdl_key[PKEY_B] = SDL_SCANCODE_B;
    platform_to_sdl_key[PKEY_C] = SDL_SCANCODE_C;
    platform_to_sdl_key[PKEY_D] = SDL_SCANCODE_D;
    platform_to_sdl_key[PKEY_E] = SDL_SCANCODE_E;
    platform_to_sdl_key[PKEY_F] = SDL_SCANCODE_F;
    platform_to_sdl_key[PKEY_G] = SDL_SCANCODE_G;
    platform_to_sdl_key[PKEY_H] = SDL_SCANCODE_H;
    platform_to_sdl_key[PKEY_I] = SDL_SCANCODE_I;
    platform_to_sdl_key[PKEY_J] = SDL_SCANCODE_J;
    platform_to_sdl_key[PKEY_K] = SDL_SCANCODE_K;
    platform_to_sdl_key[PKEY_L] = SDL_SCANCODE_L;
    platform_to_sdl_key[PKEY_M] = SDL_SCANCODE_M;
    platform_to_sdl_key[PKEY_N] = SDL_SCANCODE_N;
    platform_to_sdl_key[PKEY_O] = SDL_SCANCODE_O;
    platform_to_sdl_key[PKEY_P] = SDL_SCANCODE_P;
    platform_to_sdl_key[PKEY_Q] = SDL_SCANCODE_Q;
    platform_to_sdl_key[PKEY_R] = SDL_SCANCODE_R;
    platform_to_sdl_key[PKEY_S] = SDL_SCANCODE_S;
    platform_to_sdl_key[PKEY_T] = SDL_SCANCODE_T;
    platform_to_sdl_key[PKEY_U] = SDL_SCANCODE_U;
    platform_to_sdl_key[PKEY_V] = SDL_SCANCODE_V;
    platform_to_sdl_key[PKEY_W] = SDL_SCANCODE_W;
    platform_to_sdl_key[PKEY_X] = SDL_SCANCODE_X;
    platform_to_sdl_key[PKEY_Y] = SDL_SCANCODE_Y;
    platform_to_sdl_key[PKEY_Z] = SDL_SCANCODE_Z;

    // Numbers
    platform_to_sdl_key[PKEY_0] = SDL_SCANCODE_0;
    platform_to_sdl_key[PKEY_1] = SDL_SCANCODE_1;
    platform_to_sdl_key[PKEY_2] = SDL_SCANCODE_2;
    platform_to_sdl_key[PKEY_3] = SDL_SCANCODE_3;
    platform_to_sdl_key[PKEY_4] = SDL_SCANCODE_4;
    platform_to_sdl_key[PKEY_5] = SDL_SCANCODE_5;
    platform_to_sdl_key[PKEY_6] = SDL_SCANCODE_6;
    platform_to_sdl_key[PKEY_7] = SDL_SCANCODE_7;
    platform_to_sdl_key[PKEY_8] = SDL_SCANCODE_8;
    platform_to_sdl_key[PKEY_9] = SDL_SCANCODE_9;

    // Function keys
    platform_to_sdl_key[PKEY_F1] = SDL_SCANCODE_F1;
    platform_to_sdl_key[PKEY_F2] = SDL_SCANCODE_F2;
    platform_to_sdl_key[PKEY_F3] = SDL_SCANCODE_F3;
    platform_to_sdl_key[PKEY_F4] = SDL_SCANCODE_F4;
    platform_to_sdl_key[PKEY_F5] = SDL_SCANCODE_F5;
    platform_to_sdl_key[PKEY_F6] = SDL_SCANCODE_F6;
    platform_to_sdl_key[PKEY_F7] = SDL_SCANCODE_F7;
    platform_to_sdl_key[PKEY_F8] = SDL_SCANCODE_F8;
    platform_to_sdl_key[PKEY_F9] = SDL_SCANCODE_F9;
    platform_to_sdl_key[PKEY_F10] = SDL_SCANCODE_F10;
    platform_to_sdl_key[PKEY_F11] = SDL_SCANCODE_F11;
    platform_to_sdl_key[PKEY_F12] = SDL_SCANCODE_F12;

    // Special keys
    platform_to_sdl_key[PKEY_ESC] = SDL_SCANCODE_ESCAPE;
    platform_to_sdl_key[PKEY_ENTER] = SDL_SCANCODE_RETURN;
    platform_to_sdl_key[PKEY_SPACE] = SDL_SCANCODE_SPACE;
    platform_to_sdl_key[PKEY_LEFT] = SDL_SCANCODE_LEFT;
    platform_to_sdl_key[PKEY_RIGHT] = SDL_SCANCODE_RIGHT;
    platform_to_sdl_key[PKEY_UP] = SDL_SCANCODE_UP;
    platform_to_sdl_key[PKEY_DOWN] = SDL_SCANCODE_DOWN;
    platform_to_sdl_key[PKEY_LSHIFT] = SDL_SCANCODE_LSHIFT;
    platform_to_sdl_key[PKEY_RSHIFT] = SDL_SCANCODE_RSHIFT;
    platform_to_sdl_key[PKEY_LCONTROL] = SDL_SCANCODE_LCTRL;
    platform_to_sdl_key[PKEY_RCONTROL] = SDL_SCANCODE_RCTRL;
    platform_to_sdl_key[PKEY_ALT] = SDL_SCANCODE_LALT;
    platform_to_sdl_key[PKEY_ALTGR] = SDL_SCANCODE_RALT;
}


// ============================================================================
// INITIALIZATION & SYSTEM
// ============================================================================

static int pad_id_open(SDL_JoystickID id) {
    for (int i = 0; i < PLATFORM_MAX_PADS; i++) {
        if (g_pads[i] && SDL_GetGamepadID(g_pads[i]) == id) {
            return 1;
        }
        if (g_joys[i] && SDL_GetJoystickID(g_joys[i]) == id) {
            return 1;
        }
    }
    return 0;
}

static void open_pad_id(SDL_JoystickID id) {
    int slot = -1;
    if (pad_id_open(id)) {
        return;
    }
    for (int i = 0; i < PLATFORM_MAX_PADS; i++) {
        if (!g_pads[i] && !g_joys[i]) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return;
    }
    if (SDL_IsGamepad(id)) {
        g_pads[slot] = SDL_OpenGamepad(id);
        if (g_pads[slot]) {
            printf("Gamepad P%d: %s\n", slot + 1, SDL_GetGamepadName(g_pads[slot]));
            return;
        }
    }
    g_joys[slot] = SDL_OpenJoystick(id);
    if (g_joys[slot]) {
        printf("Joystick P%d: %s\n", slot + 1, SDL_GetJoystickName(g_joys[slot]));
    }
}

static void open_connected_pads(void) {
    int count = 0;
    SDL_JoystickID *ids = SDL_GetJoysticks(&count);
    if (!ids) {
        printf("No gamepads detected at startup\n");
        return;
    }
    for (int i = 0; i < count; i++) {
        open_pad_id(ids[i]);
    }
    SDL_free(ids);
}

int platform_init(void) {
    if (platform_host_pre_sdl_init() != 0) {
        return -1;
    }

    /* ---------- SDL hints ---------- */
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "0");
    platform_host_set_sdl_hints();

    /* ---------- Init VIDEO (mandatory). Timers are always available. ---------- */
    SDL_InitFlags sdl_flags = SDL_INIT_VIDEO | SDL_INIT_GAMEPAD;
    sdl_flags |= platform_host_extra_sdl_init_flags();
    if (!SDL_Init(sdl_flags)) {
        fprintf(stderr, "SDL_Init(VIDEO) failed: %s\n", SDL_GetError());
        return -1;
    }

    const char* driver = SDL_GetCurrentVideoDriver();
    printf("SDL video driver: %s\n", driver);

    init_key_mapping();
    platform_host_post_sdl_init();
    memset(g_pads, 0, sizeof(g_pads));
    memset(g_joys, 0, sizeof(g_joys));
    open_connected_pads();

    /* ---------- Init AUDIO (optional) ---------- */
    int audio_enabled = 1;

    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "SDL audio disabled: %s\n", SDL_GetError());
        audio_enabled = 0;
    }

    if (audio_enabled && !ensure_mixer()) {
        audio_enabled = 0;
    }

    /* Asset base path: host override (romfs:/) or executable directory. */
    if (!platform_host_resolve_base_path(g_base_path, sizeof(g_base_path))) {
        const char *base = SDL_GetBasePath();
        if (base) {
            strncpy(g_base_path, base, sizeof(g_base_path) - 1);
            g_base_path[sizeof(g_base_path) - 1] = '\0';
            SDL_free((void *)base);
        }
    }

    return audio_enabled;
}

static int path_is_absolute(const char *path) {
    if (!path || !path[0]) {
        return 0;
    }
    if (platform_host_path_is_absolute(path)) {
        return 1;
    }
#if defined(_WIN32)
    if (path[0] == '\\' || path[0] == '/') {
        return 1;
    }
    if (((path[0] >= 'A' && path[0] <= 'Z') ||
         (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':') {
        return 1;
    }
    return 0;
#else
    return path[0] == '/';
#endif
}

static int file_exists_raw(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f) {
        fclose(f);
        return 1;
    }
    return 0;
}

/* Resolve a path for asset/config I/O:
 * 1) absolute paths unchanged
 * 2) relative path if it already exists in cwd (local/dev)
 * 3) otherwise prefix with executable base path (packaged/release launch)
 */
static const char *resolve_asset_path(const char *path, char *out, size_t out_sz) {
    if (!path || !path[0]) {
        if (out_sz) {
            out[0] = '\0';
        }
        return out;
    }
    if (path_is_absolute(path)) {
        snprintf(out, out_sz, "%s", path);
        return out;
    }
    if (file_exists_raw(path)) {
        snprintf(out, out_sz, "%s", path);
        return out;
    }
    if (g_base_path[0]) {
        snprintf(out, out_sz, "%s%s", g_base_path, path);
        return out;
    }
    snprintf(out, out_sz, "%s", path);
    return out;
}


void platform_set_uformat(int format) {
    // SDL3 uses UTF-8 internally, no action needed
}

int platform_install_timer(void) {
    // SDL3 timer is always available
    return 0;
}

int platform_install_keyboard(void) {
    // SDL3 keyboard is initialized with SDL_Init
    g_sdl_key_state = SDL_GetKeyboardState(&g_key_state_size);

    // Initialize translated key state array
    memset((void*)g_translated_key_state, 0, sizeof(g_translated_key_state));

    return 0;
}

int platform_install_mouse(void) {
    // SDL3 mouse is initialized with SDL_Init
    return 0;
}

void platform_set_color_depth(int depth) {
    // SDL3 handles color depth automatically
}

int platform_set_gfx_mode(int mode, int width, int height, int v_width, int v_height) {
    SDL_WindowFlags flags = 0;

    platform_host_adjust_gfx_mode(&mode, &width, &height);
    if (mode == PGFX_AUTODETECT_FULLSCREEN) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }
    flags |= (SDL_WindowFlags)platform_host_window_flags();

    // Destroy existing resources if they exist
    release_stage_gpu_textures();
    if (g_screen_texture) {
        SDL_DestroyTexture(g_screen_texture);
        g_screen_texture = NULL;
    }
    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = NULL;
    }
    if (g_screen) {
        if (g_screen->surface) {
            SDL_DestroySurface((SDL_Surface*)g_screen->surface);
        }
        free(g_screen);
        g_screen = NULL;
    }
    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = NULL;
    }

    g_window_w = width;
    g_window_h = height;
    // Keep a fixed logical backbuffer; GPU scales it to the window on present.
    g_back_w = (v_width > 0) ? v_width : 640;
    g_back_h = (v_height > 0) ? v_height : 480;

    g_window = SDL_CreateWindow("HAMOOPI", width, height, flags);

    if (!g_window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return -1;
    }

    // Default renderer is accelerated. Frame pacing stays in the game loop.
    g_renderer = SDL_CreateRenderer(g_window, NULL);
    if (g_renderer) {
        SDL_SetRenderVSync(g_renderer, platform_host_prefer_vsync() ? 1 : 0);
    }
    if (!g_renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(g_window);
        g_window = NULL;
        return -1;
    }

    // Streaming texture matches the logical backbuffer (not the window size)
    g_screen_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888,
                                         SDL_TEXTUREACCESS_STREAMING, g_back_w, g_back_h);
    if (!g_screen_texture) {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(g_renderer);
        SDL_DestroyWindow(g_window);
        g_renderer = NULL;
        g_window = NULL;
        return -1;
    }
    SDL_SetTextureScaleMode(g_screen_texture, SDL_SCALEMODE_NEAREST);

    // Logical screen surface for CPU composition at base resolution
    g_screen = (PlatformBitmap*)malloc(sizeof(PlatformBitmap));
    if (g_screen) {
        g_screen->surface = create_argb_surface(g_back_w, g_back_h);
        g_screen->w = g_back_w;
        g_screen->h = g_back_h;

        // Don't set color key on screen surface - it's the final composite
        // Screen surface should have blending disabled for direct pixel writes
        if (g_screen->surface) {
            SDL_Surface *surf = (SDL_Surface*)g_screen->surface;
            SDL_SetSurfaceBlendMode(surf, SDL_BLENDMODE_NONE);
        }
    }

    return 0;
}

void platform_set_window_title(const char *title) {
    if (g_window) {
        SDL_SetWindowTitle(g_window, title);
    }
}

void platform_set_close_button_callback(void (*callback)(void)) {
    g_close_callback = callback;
}

void platform_install_int_ex(void (*callback)(void), int interval_us) {
    // Timer callbacks are no longer used in the SDL3 implementation
    // Frame timing is now handled by platform_present_screen() and SDL_Delay()
    // This function is kept for API compatibility but does nothing
    (void)callback;
    (void)interval_us;
}

void platform_set_player_binds(int player,
                               int up, int down, int left, int right,
                               int bt1, int bt2, int bt3, int bt4, int bt5, int bt6,
                               int select, int start) {
    if (player < 1 || player > PLATFORM_MAX_PADS) {
        return;
    }
    PlatformPadBinds *b = &g_pad_binds[player - 1];
    b->up = up;
    b->down = down;
    b->left = left;
    b->right = right;
    b->bt1 = bt1;
    b->bt2 = bt2;
    b->bt3 = bt3;
    b->bt4 = bt4;
    b->bt5 = bt5;
    b->bt6 = bt6;
    b->select = select;
    b->start = start;
    g_pad_binds_set = 1;
}

static void platform_key_or(int allegro_key, int pressed) {
    if (pressed && allegro_key > 0 && allegro_key < 256) {
        g_translated_key_state[allegro_key] = 1;
    }
}

static void platform_apply_gamepad_to_keys(void) {
    if (!g_pad_binds_set) {
        return;
    }

    for (int p = 0; p < PLATFORM_MAX_PADS; p++) {
        const PlatformPadBinds *b = &g_pad_binds[p];
        int up = 0, down = 0, left = 0, right = 0;
        int bt1 = 0, bt2 = 0, bt3 = 0, bt4 = 0, bt5 = 0, bt6 = 0;
        int select = 0, start = 0;

        SDL_Gamepad *pad = g_pads[p];
        if (pad && SDL_GamepadConnected(pad)) {
            Sint16 axis_x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX);
            Sint16 axis_y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY);

            up = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP) ||
                 (axis_y < -PLATFORM_STICK_DEADZONE);
            down = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) ||
                   (axis_y > PLATFORM_STICK_DEADZONE);
            left = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT) ||
                   (axis_x < -PLATFORM_STICK_DEADZONE);
            right = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) ||
                    (axis_x > PLATFORM_STICK_DEADZONE);

            bt1 = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_SOUTH);
            bt2 = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_EAST);
            bt3 = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_WEST);
            bt4 = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_NORTH);
            bt5 = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
            bt6 = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER);
            select = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_BACK);
            start = SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_START);
        } else if (g_joys[p] && SDL_JoystickConnected(g_joys[p])) {
            SDL_Joystick *joy = g_joys[p];
            Uint8 hat = SDL_GetJoystickHat(joy, 0);
            Sint16 axis_x = SDL_GetNumJoystickAxes(joy) > 0 ? SDL_GetJoystickAxis(joy, 0) : 0;
            Sint16 axis_y = SDL_GetNumJoystickAxes(joy) > 1 ? SDL_GetJoystickAxis(joy, 1) : 0;

            up = (hat & SDL_HAT_UP) || (axis_y < -PLATFORM_STICK_DEADZONE);
            down = (hat & SDL_HAT_DOWN) || (axis_y > PLATFORM_STICK_DEADZONE);
            left = (hat & SDL_HAT_LEFT) || (axis_x < -PLATFORM_STICK_DEADZONE);
            right = (hat & SDL_HAT_RIGHT) || (axis_x > PLATFORM_STICK_DEADZONE);

            bt1 = SDL_GetJoystickButton(joy, 0);
            bt2 = SDL_GetJoystickButton(joy, 1);
            bt3 = SDL_GetJoystickButton(joy, 2);
            bt4 = SDL_GetJoystickButton(joy, 3);
            bt5 = SDL_GetJoystickButton(joy, 4);
            bt6 = SDL_GetJoystickButton(joy, 5);
            select = SDL_GetJoystickButton(joy, 6);
            start = SDL_GetJoystickButton(joy, 7);
        } else {
            continue;
        }

        platform_key_or(b->up, up);
        platform_key_or(b->down, down);
        platform_key_or(b->left, left);
        platform_key_or(b->right, right);
        platform_key_or(b->bt1, bt1);
        platform_key_or(b->bt2, bt2);
        platform_key_or(b->bt3, bt3);
        platform_key_or(b->bt4, bt4);
        platform_key_or(b->bt5, bt5);
        platform_key_or(b->bt6, bt6);
        platform_key_or(b->select, select);
        platform_key_or(b->start, start);

        if (p == 0) {
            platform_key_or(PKEY_ESC, select);
            platform_key_or(PKEY_ENTER, start);
            platform_key_or(PKEY_ENTER, bt1);
        }
    }
}

volatile char* platform_get_key_state(void) {
    // key[X] expands to this call. Refreshing the keyboard on every lookup
    // pumps the event queue hundreds of times per frame.
    static Uint64 s_key_stamp = UINT64_MAX;
    Uint64 now = SDL_GetTicks();
    if (g_sdl_key_state && now == s_key_stamp) {
        return g_translated_key_state;
    }
    s_key_stamp = now;

    // Update SDL events to refresh keyboard state
    SDL_PumpEvents();

    // Update mouse state (map window coords to logical backbuffer)
    float mx = 0;
    float my = 0;
    SDL_MouseButtonFlags mouse_state = SDL_GetMouseState(&mx, &my);
    int win_w = g_window_w;
    int win_h = g_window_h;
    if (g_window) {
        SDL_GetWindowSize(g_window, &win_w, &win_h);
    }
    if (win_w > 0 && win_h > 0) {
        platform_mouse_x = (int)mx * g_back_w / win_w;
        platform_mouse_y = (int)my * g_back_h / win_h;
    } else {
        platform_mouse_x = mx;
        platform_mouse_y = my;
    }
    platform_mouse_b = 0;
    if (mouse_state & SDL_BUTTON_MASK(SDL_BUTTON_LEFT)) platform_mouse_b |= 1;
    if (mouse_state & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT)) platform_mouse_b |= 2;
    if (mouse_state & SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE)) platform_mouse_b |= 4;

    // Check for close button
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT && g_close_callback) {
            g_close_callback();
        } else if (event.type == SDL_EVENT_GAMEPAD_ADDED ||
                   event.type == SDL_EVENT_JOYSTICK_ADDED) {
            open_pad_id(event.gdevice.which);
        } else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
            for (int i = 0; i < PLATFORM_MAX_PADS; i++) {
                if (g_pads[i] && SDL_GetGamepadID(g_pads[i]) == event.gdevice.which) {
                    SDL_CloseGamepad(g_pads[i]);
                    g_pads[i] = NULL;
                }
            }
        } else if (event.type == SDL_EVENT_JOYSTICK_REMOVED) {
            for (int i = 0; i < PLATFORM_MAX_PADS; i++) {
                if (g_joys[i] && SDL_GetJoystickID(g_joys[i]) == event.jdevice.which) {
                    SDL_CloseJoystick(g_joys[i]);
                    g_joys[i] = NULL;
                }
            }
        }
    }

    // Translate SDL keyboard state to Allegro key indices
    // Clear the translated state first
    memset((void*)g_translated_key_state, 0, sizeof(g_translated_key_state));

    // Map each platform key to SDL scancode and check if it's pressed
    for (int i = 0; i < 256; i++) {
        SDL_Scancode scancode = platform_to_sdl_key[i];
        if (scancode != 0 && scancode < g_key_state_size) {
            g_translated_key_state[i] = g_sdl_key_state[scancode] ? 1 : 0;
        }
    }

    platform_apply_gamepad_to_keys();

    return g_translated_key_state;
}

PlatformBitmap* platform_get_screen(void) {
    return g_screen;
}

// ============================================================================
// GRAPHICS - BITMAP OPERATIONS
// ============================================================================

PlatformBitmap* platform_create_bitmap(int width, int height) {
    PlatformBitmap *pb = (PlatformBitmap*)malloc(sizeof(PlatformBitmap));
    if (pb) {
        pb->surface = create_argb_surface(width, height);
        pb->w = width;
        pb->h = height;

        if (!pb->surface) {
            free(pb);
            return NULL;
        }

        // Set magenta (255, 0, 255) as the color key for transparency
        SDL_Surface *surf = (SDL_Surface*)pb->surface;
        SDL_SetSurfaceColorKey(surf, true, SDL_MapSurfaceRGB(surf, 255, 0, 255));
    }
    return pb;
}

void platform_destroy_bitmap(PlatformBitmap *bitmap) {
    if (bitmap) {
        if (bitmap->surface) {
            SDL_DestroySurface(bitmap->surface);
        }
        free(bitmap);
    }
}

PlatformBitmap* platform_load_bitmap(const char *filename, void *palette) {
    char resolved[1024];
    const char *path = resolve_asset_path(filename, resolved, sizeof(resolved));

    SDL_Surface *loaded = IMG_Load(path);
    if (!loaded) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "IMG_Load failed for '%s': %s",
                     path, SDL_GetError());
        return NULL;
    }

    SDL_Surface *surface = SDL_ConvertSurface(loaded, SDL_PIXELFORMAT_ARGB8888);
    SDL_DestroySurface(loaded);

    if (!surface) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_ConvertSurface failed for '%s': %s",
                     filename, SDL_GetError());
        return NULL;
    }

    // Enable transparency (magenta)
    SDL_SetSurfaceColorKey(surface, true, SDL_MapSurfaceRGB(surface, 255, 0, 255));

    PlatformBitmap *pb = malloc(sizeof(PlatformBitmap));
    if (!pb) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "malloc() failed allocating PlatformBitmap for '%s'", filename);
        SDL_DestroySurface(surface);
        return NULL;
    }

    pb->surface = surface;
    pb->w = surface->w;
    pb->h = surface->h;

    return pb;
}



void platform_clear_bitmap(PlatformBitmap *bitmap) {
    if (bitmap && bitmap->surface) {
        SDL_FillSurfaceRect(bitmap->surface, NULL, 0);
    }
}

void platform_clear_to_color(PlatformBitmap *bitmap, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        SDL_Surface *surf = (SDL_Surface*)bitmap->surface;
        SDL_FillSurfaceRect(surf, NULL, color);

        // If clearing to magenta (255, 0, 255), set it as the color key for transparency
        // This is the standard Allegro transparency color
        if ((color & 0x00FFFFFF) == 0x00FF00FF) {  // Check if RGB is 255, 0, 255
            SDL_SetSurfaceColorKey(surf, true, SDL_MapSurfaceRGB(surf, 255, 0, 255));
        }
    }
}

void platform_draw_sprite(PlatformBitmap *dest, PlatformBitmap *src, int x, int y) {
    if (dest && dest->surface && src && src->surface && src->w > 0 && src->h > 0) {
        SDL_Rect src_rect = { 0, 0, src->w, src->h };
        SDL_Rect dest_rect = { x, y, src->w, src->h };
        SDL_BlitSurface((SDL_Surface*)src->surface, &src_rect, (SDL_Surface*)dest->surface, &dest_rect);
    }
}

/* SDL3 skips the nearest-neighbor stretch when the source has a color key
 * and copies 1:1 instead. Allegro stretch_blit copies every pixel, including
 * the mask color, so drop the key for the duration of the scale. */
static void blit_scaled_opaque(SDL_Surface *src, const SDL_Rect *src_rect,
                               SDL_Surface *dst, const SDL_Rect *dest_rect) {
    Uint32 key = 0;
    bool had_key = SDL_GetSurfaceColorKey(src, &key);
    if (had_key) {
        SDL_SetSurfaceColorKey(src, false, 0);
    }
    SDL_BlitSurfaceScaled(src, src_rect, dst, dest_rect, SDL_SCALEMODE_NEAREST);
    if (had_key) {
        SDL_SetSurfaceColorKey(src, true, key);
    }
}

static void blit_scaled_masked(SDL_Surface *src, int sx0, int sy0, int sw, int sh,
                               SDL_Surface *dst, int dx0, int dy0, int dw, int dh) {
    Uint32 key = 0;
    if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) {
        return;
    }
    if (!SDL_GetSurfaceColorKey(src, &key)) {
        SDL_Rect src_rect = { sx0, sy0, sw, sh };
        SDL_Rect dest_rect = { dx0, dy0, dw, dh };
        SDL_BlitSurfaceScaled(src, &src_rect, dst, &dest_rect, SDL_SCALEMODE_NEAREST);
        return;
    }
    key &= 0x00FFFFFFu;

    if (sx0 < 0) {
        sx0 = 0;
    }
    if (sy0 < 0) {
        sy0 = 0;
    }
    if (sx0 >= src->w || sy0 >= src->h || dx0 >= dst->w || dy0 >= dst->h) {
        return;
    }
    if (sx0 + sw > src->w) {
        sw = src->w - sx0;
    }
    if (sy0 + sh > src->h) {
        sh = src->h - sy0;
    }
    if (dx0 < 0) {
        dw += dx0;
        dx0 = 0;
    }
    if (dy0 < 0) {
        dh += dy0;
        dy0 = 0;
    }
    if (dx0 + dw > dst->w) {
        dw = dst->w - dx0;
    }
    if (dy0 + dh > dst->h) {
        dh = dst->h - dy0;
    }
    if (sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) {
        return;
    }

    SDL_LockSurface(src);
    SDL_LockSurface(dst);
    const int xstep = (sw << 16) / dw;
    const int ystep = (sh << 16) / dh;
    for (int y = 0; y < dh; y++) {
        int sy = sy0 + ((y * ystep) >> 16);
        if (sy >= src->h) {
            sy = src->h - 1;
        }
        const Uint32 *srow = (const Uint32 *)((const Uint8 *)src->pixels + sy * src->pitch);
        Uint32 *drow = (Uint32 *)((Uint8 *)dst->pixels + (dy0 + y) * dst->pitch);
        for (int x = 0; x < dw; x++) {
            int sx = sx0 + ((x * xstep) >> 16);
            if (sx >= src->w) {
                sx = src->w - 1;
            }
            Uint32 pixel = srow[sx];
            if ((pixel & 0x00FFFFFFu) != key) {
                drow[dx0 + x] = pixel;
            }
        }
    }
    SDL_UnlockSurface(dst);
    SDL_UnlockSurface(src);
}

void platform_stretch_blit(PlatformBitmap *src, PlatformBitmap *dest,
                          int src_x, int src_y, int src_w, int src_h,
                          int dest_x, int dest_y, int dest_w, int dest_h) {
    if (src && src->surface && dest && dest->surface && src_w > 0 && src_h > 0 &&
        dest_w > 0 && dest_h > 0) {
        SDL_Rect src_rect = { src_x, src_y, src_w, src_h };
        SDL_Rect dest_rect = { dest_x, dest_y, dest_w, dest_h };
        blit_scaled_opaque((SDL_Surface *)src->surface, &src_rect,
                           (SDL_Surface *)dest->surface, &dest_rect);
    }
}

void platform_blit(PlatformBitmap *src, PlatformBitmap *dest,
                  int src_x, int src_y, int dest_x, int dest_y, int w, int h) {
    if (src && src->surface && dest && dest->surface && w > 0 && h > 0) {
        SDL_Surface *dest_surf = (SDL_Surface*)dest->surface;

        // When replacing a sprite buffer region, clear only that region with the
        // color key first. SDL color-key blit skips transparent source pixels, so
        // without this the previous frame remains visible in those holes.
        if (dest_x == 0 && dest_y == 0 && src_x == 0 && src_y == 0) {
            Uint32 magenta = SDL_MapSurfaceRGB(dest_surf, 255, 0, 255);
            SDL_Rect clear_rect = { 0, 0, w, h };
            SDL_FillSurfaceRect(dest_surf, &clear_rect, magenta);
            SDL_SetSurfaceColorKey(dest_surf, true, magenta);
        }

        SDL_Rect src_rect = { src_x, src_y, w, h };
        SDL_Rect dest_rect = { dest_x, dest_y, w, h };
        SDL_BlitSurface((SDL_Surface*)src->surface, &src_rect, dest_surf, &dest_rect);
    }
}

void platform_blit_opaque(PlatformBitmap *src, PlatformBitmap *dest,
                         int src_x, int src_y, int dest_x, int dest_y, int w, int h) {
    if (!src || !src->surface || !dest || !dest->surface || w <= 0 || h <= 0) {
        return;
    }

    SDL_Surface *src_surf = (SDL_Surface *)src->surface;
    SDL_Surface *dest_surf = (SDL_Surface *)dest->surface;

    if (src_x < 0) {
        w += src_x;
        dest_x -= src_x;
        src_x = 0;
    }
    if (src_y < 0) {
        h += src_y;
        dest_y -= src_y;
        src_y = 0;
    }
    if (dest_x < 0) {
        w += dest_x;
        src_x -= dest_x;
        dest_x = 0;
    }
    if (dest_y < 0) {
        h += dest_y;
        src_y -= dest_y;
        dest_y = 0;
    }
    if (w <= 0 || h <= 0 || src_x >= src_surf->w || src_y >= src_surf->h ||
        dest_x >= dest_surf->w || dest_y >= dest_surf->h) {
        return;
    }
    if (src_x + w > src_surf->w) {
        w = src_surf->w - src_x;
    }
    if (src_y + h > src_surf->h) {
        h = src_surf->h - src_y;
    }
    if (dest_x + w > dest_surf->w) {
        w = dest_surf->w - dest_x;
    }
    if (dest_y + h > dest_surf->h) {
        h = dest_surf->h - dest_y;
    }
    if (w <= 0 || h <= 0) {
        return;
    }

    if (src_surf->format == dest_surf->format && SDL_BYTESPERPIXEL(src_surf->format) == 4) {
        SDL_LockSurface(src_surf);
        SDL_LockSurface(dest_surf);
        const int row_bytes = w * 4;
        for (int y = 0; y < h; y++) {
            Uint8 *dst_row = (Uint8 *)dest_surf->pixels + (dest_y + y) * dest_surf->pitch + dest_x * 4;
            const Uint8 *src_row = (const Uint8 *)src_surf->pixels + (src_y + y) * src_surf->pitch + src_x * 4;
            memcpy(dst_row, src_row, (size_t)row_bytes);
        }
        SDL_UnlockSurface(dest_surf);
        SDL_UnlockSurface(src_surf);
        return;
    }

    SDL_Rect src_rect = { src_x, src_y, w, h };
    SDL_Rect dest_rect = { dest_x, dest_y, w, h };
    blit_scaled_opaque(src_surf, &src_rect, dest_surf, &dest_rect);
}

void platform_masked_blit(PlatformBitmap *src, PlatformBitmap *dest,
                         int src_x, int src_y, int dest_x, int dest_y, int w, int h) {
    // SDL3 blit is already masked by color key / alpha
    platform_blit(src, dest, src_x, src_y, dest_x, dest_y, w, h);
}

void platform_draw_sprite_h_flip(PlatformBitmap *dest, PlatformBitmap *src, int x, int y) {
    if (!dest || !dest->surface || !src || !src->surface || src->w <= 0 || src->h <= 0) {
        return;
    }

    SDL_Surface *src_surf = (SDL_Surface*)src->surface;
    SDL_Surface *flipped = ensure_scratch_surface(&g_hflip_surface, src->w, src->h);
    if (!flipped) {
        return;
    }

    SDL_LockSurface(src_surf);
    SDL_LockSurface(flipped);

    const int w = src->w;
    const int h = src->h;
    for (int i = 0; i < h; i++) {
        Uint32 *src_row = (Uint32*)((Uint8*)src_surf->pixels + i * src_surf->pitch);
        Uint32 *dst_row = (Uint32*)((Uint8*)flipped->pixels + i * flipped->pitch);
        for (int j = 0; j < w; j++) {
            dst_row[w - 1 - j] = src_row[j];
        }
    }

    SDL_UnlockSurface(flipped);
    SDL_UnlockSurface(src_surf);

    copy_colorkey(src_surf, flipped);

    SDL_Rect src_rect = { 0, 0, w, h };
    SDL_Rect dest_rect = { x, y, w, h };
    SDL_BlitSurface(flipped, &src_rect, (SDL_Surface*)dest->surface, &dest_rect);
}

void platform_draw_sprite_v_flip(PlatformBitmap *dest, PlatformBitmap *src, int x, int y) {
    if (!dest || !dest->surface || !src || !src->surface || src->w <= 0 || src->h <= 0) {
        return;
    }

    SDL_Surface *src_surf = (SDL_Surface*)src->surface;
    SDL_Surface *flipped = ensure_scratch_surface(&g_vflip_surface, src->w, src->h);
    if (!flipped) {
        return;
    }

    SDL_LockSurface(src_surf);
    SDL_LockSurface(flipped);

    const int w = src->w;
    const int h = src->h;
    const size_t row_bytes = (size_t)w * 4;
    for (int i = 0; i < h; i++) {
        memcpy((Uint8*)flipped->pixels + (h - 1 - i) * flipped->pitch,
               (Uint8*)src_surf->pixels + i * src_surf->pitch,
               row_bytes);
    }

    SDL_UnlockSurface(flipped);
    SDL_UnlockSurface(src_surf);

    copy_colorkey(src_surf, flipped);

    SDL_Rect src_rect = { 0, 0, w, h };
    SDL_Rect dest_rect = { x, y, w, h };
    SDL_BlitSurface(flipped, &src_rect, (SDL_Surface*)dest->surface, &dest_rect);
}

void platform_draw_sprite_vh_flip(PlatformBitmap *dest, PlatformBitmap *src, int x, int y) {
    if (!dest || !dest->surface || !src || !src->surface || src->w <= 0 || src->h <= 0) {
        return;
    }

    SDL_Surface *src_surf = (SDL_Surface*)src->surface;
    SDL_Surface *flipped = ensure_scratch_surface(&g_vhflip_surface, src->w, src->h);
    if (!flipped) {
        return;
    }

    SDL_LockSurface(src_surf);
    SDL_LockSurface(flipped);

    const int w = src->w;
    const int h = src->h;
    for (int i = 0; i < h; i++) {
        Uint32 *src_row = (Uint32*)((Uint8*)src_surf->pixels + i * src_surf->pitch);
        Uint32 *dst_row = (Uint32*)((Uint8*)flipped->pixels + (h - 1 - i) * flipped->pitch);
        for (int j = 0; j < w; j++) {
            dst_row[w - 1 - j] = src_row[j];
        }
    }

    SDL_UnlockSurface(flipped);
    SDL_UnlockSurface(src_surf);

    copy_colorkey(src_surf, flipped);

    SDL_Rect src_rect = { 0, 0, w, h };
    SDL_Rect dest_rect = { x, y, w, h };
    SDL_BlitSurface(flipped, &src_rect, (SDL_Surface*)dest->surface, &dest_rect);
}

void platform_silhouette_nontransparent(PlatformBitmap *bitmap, PlatformColor transparent, PlatformColor fill) {
    if (!bitmap || !bitmap->surface || bitmap->w <= 0 || bitmap->h <= 0) {
        return;
    }

    SDL_Surface *surf = (SDL_Surface*)bitmap->surface;
    SDL_LockSurface(surf);

    const Uint32 transparent_rgb = transparent & 0x00FFFFFF;
    const int w = bitmap->w;
    const int h = bitmap->h;
    for (int y = 0; y < h; y++) {
        Uint32 *row = (Uint32*)((Uint8*)surf->pixels + y * surf->pitch);
        for (int x = 0; x < w; x++) {
            if ((row[x] & 0x00FFFFFF) != transparent_rgb) {
                row[x] = fill;
            }
        }
    }

    SDL_UnlockSurface(surf);
}

void platform_rotate_sprite(PlatformBitmap *dest, PlatformBitmap *src,
                           int x, int y, int angle) {
    // Rotation is not implemented; draw the sprite unrotated
    platform_draw_sprite(dest, src, x, y);
}

void platform_pivot_sprite(PlatformBitmap *dest, PlatformBitmap *src,
                          int x, int y, int cx, int cy, int angle) {
    // Rotation is not implemented; draw the sprite unrotated
    // For now, just draw without rotation
    platform_draw_sprite(dest, src, x - cx, y - cy);
}

PlatformColor platform_getpixel(PlatformBitmap *bitmap, int x, int y) {
    if (bitmap && bitmap->surface && x >= 0 && x < bitmap->w && y >= 0 && y < bitmap->h) {
        SDL_Surface *surf = (SDL_Surface*)bitmap->surface;
        SDL_LockSurface(surf);
        Uint32 *pixels = (Uint32*)surf->pixels;
        PlatformColor color = pixels[y * (surf->pitch / 4) + x];
        SDL_UnlockSurface(surf);
        return color;
    }
    return 0;
}

void platform_putpixel(PlatformBitmap *bitmap, int x, int y, PlatformColor color) {
    if (bitmap && bitmap->surface && x >= 0 && x < bitmap->w && y >= 0 && y < bitmap->h) {
        SDL_Surface *surf = (SDL_Surface*)bitmap->surface;
        SDL_LockSurface(surf);
        Uint32 *pixels = (Uint32*)surf->pixels;
        pixels[y * (surf->pitch / 4) + x] = color;
        SDL_UnlockSurface(surf);
    }
}

// ============================================================================
// GRAPHICS - PRIMITIVES
// ============================================================================

void platform_line(PlatformBitmap *bitmap, int x1, int y1, int x2, int y2, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        // Bresenham's line algorithm
        int dx = abs(x2 - x1);
        int dy = abs(y2 - y1);
        int sx = x1 < x2 ? 1 : -1;
        int sy = y1 < y2 ? 1 : -1;
        int err = dx - dy;

        while (1) {
            platform_putpixel(bitmap, x1, y1, color);

            if (x1 == x2 && y1 == y2) break;

            int e2 = 2 * err;
            if (e2 > -dy) {
                err -= dy;
                x1 += sx;
            }
            if (e2 < dx) {
                err += dx;
                y1 += sy;
            }
        }
    }
}

void platform_rect(PlatformBitmap *bitmap, int x1, int y1, int x2, int y2, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        platform_line(bitmap, x1, y1, x2, y1, color);
        platform_line(bitmap, x2, y1, x2, y2, color);
        platform_line(bitmap, x2, y2, x1, y2, color);
        platform_line(bitmap, x1, y2, x1, y1, color);
    }
}

void platform_rectfill(PlatformBitmap *bitmap, int x1, int y1, int x2, int y2, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        SDL_Surface *surface = (SDL_Surface *)bitmap->surface;
        SDL_Rect rect = { x1, y1, x2 - x1 + 1, y2 - y1 + 1 };

        if (g_drawing_mode == PDRAW_MODE_TRANS) {
            int x0 = rect.x;
            int y0 = rect.y;
            int x1 = rect.x + rect.w - 1;
            int y1 = rect.y + rect.h - 1;
            if (x0 > x1) {
                int swap = x0;
                x0 = x1;
                x1 = swap;
            }
            if (y0 > y1) {
                int swap = y0;
                y0 = y1;
                y1 = swap;
            }
            if (x0 < 0) {
                x0 = 0;
            }
            if (y0 < 0) {
                y0 = 0;
            }
            if (x1 >= surface->w) {
                x1 = surface->w - 1;
            }
            if (y1 >= surface->h) {
                y1 = surface->h - 1;
            }
            if (x0 > x1 || y0 > y1) {
                return;
            }

            int alpha = g_trans_alpha;
            if (alpha < 0) {
                alpha = 0;
            }
            if (alpha > 255) {
                alpha = 255;
            }
            int inv = 256 - alpha;
            Uint32 sr = (color >> 16) & 255u;
            Uint32 sg = (color >> 8) & 255u;
            Uint32 sb = color & 255u;

            SDL_LockSurface(surface);
            for (int y = y0; y <= y1; y++) {
                Uint32 *row = (Uint32 *)((Uint8 *)surface->pixels + y * surface->pitch);
                for (int x = x0; x <= x1; x++) {
                    Uint32 dst = row[x];
                    Uint32 dr = (dst >> 16) & 255u;
                    Uint32 dg = (dst >> 8) & 255u;
                    Uint32 db = dst & 255u;
                    Uint32 rr = (sr * (Uint32)alpha + dr * (Uint32)inv) >> 8;
                    Uint32 rg = (sg * (Uint32)alpha + dg * (Uint32)inv) >> 8;
                    Uint32 rb = (sb * (Uint32)alpha + db * (Uint32)inv) >> 8;
                    row[x] = 0xFF000000u | (rr << 16) | (rg << 8) | rb;
                }
            }
            SDL_UnlockSurface(surface);
        } else {
            // Solid mode - use normal SDL_FillSurfaceRect
            SDL_FillSurfaceRect(surface, &rect, color);
        }
    }
}

void platform_circle(PlatformBitmap *bitmap, int x, int y, int radius, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        // Midpoint circle algorithm
        int dx = radius;
        int dy = 0;
        int err = 0;

        while (dx >= dy) {
            platform_putpixel(bitmap, x + dx, y + dy, color);
            platform_putpixel(bitmap, x + dy, y + dx, color);
            platform_putpixel(bitmap, x - dy, y + dx, color);
            platform_putpixel(bitmap, x - dx, y + dy, color);
            platform_putpixel(bitmap, x - dx, y - dy, color);
            platform_putpixel(bitmap, x - dy, y - dx, color);
            platform_putpixel(bitmap, x + dy, y - dx, color);
            platform_putpixel(bitmap, x + dx, y - dy, color);

            if (err <= 0) {
                dy += 1;
                err += 2 * dy + 1;
            }

            if (err > 0) {
                dx -= 1;
                err -= 2 * dx + 1;
            }
        }
    }
}

void platform_circlefill(PlatformBitmap *bitmap, int x, int y, int radius, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        for (int i = -radius; i <= radius; i++) {
            for (int j = -radius; j <= radius; j++) {
                if (i * i + j * j <= radius * radius) {
                    platform_putpixel(bitmap, x + i, y + j, color);
                }
            }
        }
    }
}

PlatformColor platform_makecol(int r, int g, int b) {
    return (PlatformColor)(0xFF000000u |
                           (((unsigned)r & 255u) << 16) |
                           (((unsigned)g & 255u) << 8) |
                           ((unsigned)b & 255u));
}

int platform_bitmap_width(PlatformBitmap *bitmap) {
    return bitmap ? bitmap->w : 0;
}

int platform_bitmap_height(PlatformBitmap *bitmap) {
    return bitmap ? bitmap->h : 0;
}

// ============================================================================
// GRAPHICS - TEXT
// ============================================================================


PlatformFont* platform_load_font(const char *filename, void *palette, void *param) {
    char resolved[1024];
    const char *path = resolve_asset_path(filename, resolved, sizeof(resolved));

    int size = 16;  // Default size
    TTF_Font *font = TTF_OpenFont(path, (float)size);

    if (!font) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "TTF_OpenFont failed for '%s': %s",
                     path, SDL_GetError());
        return NULL;
    }

    PlatformFont *pf = (PlatformFont*)malloc(sizeof(PlatformFont));
    if (!pf) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "malloc() failed when allocating PlatformFont.");
        TTF_CloseFont(font);
        return NULL;
    }

    pf->font = font;
    pf->size = size;

    return pf;
}


void platform_destroy_font(PlatformFont *font) {
    if (font) {
        if (font->font) {
            TTF_CloseFont(font->font);
        }
        free(font);
    }
}

/* Blended TTF glyphs mix with the destination. On a magenta color-key layer
 * the antialiased edge becomes pink and survives the key test. Stamp solid
 * glyph color over key pixels and blend only over pixels that are opaque. */
static void blit_text_surface(SDL_Surface *text, SDL_Surface *dest, int x, int y) {
    Uint32 key = 0;
    if (!SDL_GetSurfaceColorKey(dest, &key) ||
        text->format != SDL_PIXELFORMAT_ARGB8888 ||
        dest->format != SDL_PIXELFORMAT_ARGB8888) {
        SDL_Rect dest_rect = { x, y, text->w, text->h };
        SDL_BlitSurface(text, NULL, dest, &dest_rect);
        return;
    }
    const Uint32 key_rgb = key & 0x00FFFFFFu;

    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    const int x1 = (x + text->w > dest->w) ? dest->w : x + text->w;
    const int y1 = (y + text->h > dest->h) ? dest->h : y + text->h;
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    SDL_LockSurface(text);
    SDL_LockSurface(dest);
    for (int dy = y0; dy < y1; dy++) {
        const Uint32 *srow = (const Uint32 *)((const Uint8 *)text->pixels + (dy - y) * text->pitch);
        Uint32 *drow = (Uint32 *)((Uint8 *)dest->pixels + dy * dest->pitch);
        for (int dx = x0; dx < x1; dx++) {
            const Uint32 sp = srow[dx - x];
            const int sa = (int)((sp >> 24) & 0xFF);
            if (sa < 16) {
                continue;
            }
            const Uint32 srgb = sp & 0x00FFFFFFu;
            const Uint32 old = drow[dx];
            if ((old & 0x00FFFFFFu) == key_rgb) {
                if (sa >= 128) {
                    drow[dx] = 0xFF000000u | srgb;
                }
            } else if (sa >= 250) {
                drow[dx] = 0xFF000000u | srgb;
            } else {
                const int ia = 255 - sa;
                const int r = (int)((srgb >> 16) & 0xFF) * sa + (int)((old >> 16) & 0xFF) * ia;
                const int g = (int)((srgb >> 8) & 0xFF) * sa + (int)((old >> 8) & 0xFF) * ia;
                const int b = (int)(srgb & 0xFF) * sa + (int)(old & 0xFF) * ia;
                drow[dx] = 0xFF000000u | ((Uint32)(r / 255) << 16) |
                           ((Uint32)(g / 255) << 8) | (Uint32)(b / 255);
            }
        }
    }
    SDL_UnlockSurface(dest);
    SDL_UnlockSurface(text);
}

void platform_textout_ex(PlatformBitmap *bitmap, PlatformFont *font,
                        const char *text, int x, int y,
                        PlatformColor color, PlatformColor bg) {
    if (bitmap && bitmap->surface && font && font->font && text) {
        SDL_Color fg = { (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF, 255 };
        SDL_Surface *text_surface = TTF_RenderText_Blended((TTF_Font *)font->font, text, 0, fg);

        if (text_surface) {
            blit_text_surface(text_surface, (SDL_Surface *)bitmap->surface, x, y);
            SDL_DestroySurface(text_surface);
        }
    }
}

void platform_textout_centre_ex(PlatformBitmap *bitmap, PlatformFont *font,
                               const char *text, int x, int y,
                               PlatformColor color, PlatformColor bg) {
    if (bitmap && bitmap->surface && font && font->font && text) {
        int w, h;
        if (TTF_GetStringSize((TTF_Font *)font->font, text, 0, &w, &h)) {
            platform_textout_ex(bitmap, font, text, x - w / 2, y, color, bg);
        }
    }
}

void platform_textprintf_ex(PlatformBitmap *bitmap, PlatformFont *font,
                           int x, int y, PlatformColor color, PlatformColor bg,
                           const char *format, ...) {
    if (bitmap && font) {
        va_list args;
        va_start(args, format);
        char buffer[1024];
        int written = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);

        if (written >= (int)sizeof(buffer)) {
            buffer[sizeof(buffer) - 1] = '\0';
        }

        platform_textout_ex(bitmap, font, buffer, x, y, color, bg);
    }
}

void platform_textprintf_centre_ex(PlatformBitmap *bitmap, PlatformFont *font,
                                  int x, int y, PlatformColor color, PlatformColor bg,
                                  const char *format, ...) {
    if (bitmap && font) {
        va_list args;
        va_start(args, format);
        char buffer[1024];
        int written = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);

        if (written >= (int)sizeof(buffer)) {
            buffer[sizeof(buffer) - 1] = '\0';
        }

        platform_textout_centre_ex(bitmap, font, buffer, x, y, color, bg);
    }
}

// ============================================================================
// AUDIO
// ============================================================================

int platform_install_sound(int digi, int midi, const char *cfg) {
    if (!TTF_Init()) {
        fprintf(stderr, "TTF_Init failed: %s\n", SDL_GetError());
        return -1;
    }

    if (!ensure_mixer()) {
        return -1;
    }

    const char *driver = SDL_GetCurrentAudioDriver();
    if (driver) {
        printf("SDL audio driver: %s\n", driver);
    } else {
        printf("No SDL audio driver\n");
    }

    return 0;
}

PlatformSample* platform_load_sample(const char *filename) {
    char resolved[1024];
    const char *path = resolve_asset_path(filename, resolved, sizeof(resolved));
    MIX_Audio *chunk = NULL;

    if (g_mixer) {
        chunk = MIX_LoadAudio(g_mixer, path, true);
    }

    if (!chunk) {
        // Try alternate extension
        char alt_filename[1024];
        strncpy(alt_filename, path, sizeof(alt_filename) - 5);
        alt_filename[sizeof(alt_filename) - 5] = '\0';

        char *ext = strrchr(alt_filename, '.');
        if (ext && g_mixer) {
            strcpy(ext, ".ogg");
            chunk = MIX_LoadAudio(g_mixer, alt_filename, true);
        }
    }

    if (!chunk) {
        return NULL;
    }

    PlatformSample *ps = (PlatformSample*)malloc(sizeof(PlatformSample));
    if (ps) {
        ps->chunk = chunk;
        ps->track = NULL;
    } else {
        MIX_DestroyAudio(chunk);
    }

    return ps;
}

PlatformMidi* platform_load_midi(const char *filename) {
    char resolved[1024];
    const char *path = resolve_asset_path(filename, resolved, sizeof(resolved));
    MIX_Audio *music = NULL;

    if (g_mixer) {
        music = MIX_LoadAudio(g_mixer, path, true);
    }

    if (!music) {
        // Try alternate extension
        char alt_filename[1024];
        strncpy(alt_filename, path, sizeof(alt_filename) - 5);
        alt_filename[sizeof(alt_filename) - 5] = '\0';

        char *ext = strrchr(alt_filename, '.');
        if (ext && g_mixer) {
            strcpy(ext, ".ogg");
            music = MIX_LoadAudio(g_mixer, alt_filename, true);
        }
    }

    if (!music) {
        return NULL;
    }

    PlatformMidi *pm = (PlatformMidi*)malloc(sizeof(PlatformMidi));
    if (pm) {
        pm->music = music;
    } else {
        MIX_DestroyAudio(music);
    }

    return pm;
}

void platform_destroy_sample(PlatformSample *sample) {
    if (sample) {
        if (sample->track) {
            MIX_DestroyTrack((MIX_Track *)sample->track);
        }
        if (sample->chunk) {
            MIX_DestroyAudio((MIX_Audio *)sample->chunk);
        }
        free(sample);
    }
}

void platform_destroy_midi(PlatformMidi *midi) {
    if (midi) {
        if (midi->music && g_music_track &&
            MIX_GetTrackAudio(g_music_track) == (MIX_Audio *)midi->music) {
            MIX_StopTrack(g_music_track, 0);
            MIX_SetTrackAudio(g_music_track, NULL);
        }
        if (midi->music) {
            MIX_DestroyAudio((MIX_Audio *)midi->music);
        }
        free(midi);
    }
}

int platform_play_sample(PlatformSample *sample, int vol, int pan, int freq, int loop) {
    MIX_Track *track;
    float gain;

    (void)pan;
    (void)freq;
    if (!sample || !sample->chunk || !g_mixer) {
        return -1;
    }
    if (!sample->track) {
        sample->track = MIX_CreateTrack(g_mixer);
        if (sample->track) {
            MIX_TagTrack((MIX_Track *)sample->track, "sfx");
        }
    }
    track = (MIX_Track *)sample->track;
    if (!track || !MIX_SetTrackAudio(track, (MIX_Audio *)sample->chunk)) {
        return -1;
    }
    gain = ((vol < 0) ? 0 : (vol > 255 ? 255 : vol)) / 255.0f;
    MIX_SetTrackGain(track, gain);
    play_track_loops(track, loop);
    return 0;
}

int platform_play_midi(PlatformMidi *midi, int loop) {
    if (!midi || !midi->music || !g_mixer) {
        return -1;
    }
    if (!g_music_track) {
        g_music_track = MIX_CreateTrack(g_mixer);
    }
    if (!g_music_track || !MIX_SetTrackAudio(g_music_track, (MIX_Audio *)midi->music)) {
        return -1;
    }
    MIX_SetTrackGain(g_music_track, g_midi_gain);
    play_track_loops(g_music_track, loop);
    return 0;
}

void platform_stop_midi(void) {
    if (g_music_track) {
        MIX_StopTrack(g_music_track, 0);
    }
}

void platform_set_volume(int digi, int midi) {
    if (digi < 0) digi = 0;
    if (digi > 255) digi = 255;
    if (midi < 0) midi = 0;
    if (midi > 255) midi = 255;
    static int s_digi = -1;
    static int s_midi = -1;
    if (digi == s_digi && midi == s_midi) {
        return;
    }
    s_digi = digi;
    s_midi = midi;
    g_digi_gain = digi / 255.0f;
    g_midi_gain = midi / 255.0f;
    if (g_mixer) {
        MIX_SetTagGain(g_mixer, "sfx", g_digi_gain);
    }
    if (g_music_track) {
        MIX_SetTrackGain(g_music_track, g_midi_gain);
    }
}

void platform_adjust_sample(PlatformSample *sample, int vol, int pan, int freq, int loop) {
    (void)pan;
    (void)freq;
    (void)loop;
    if (sample && sample->track) {
        float gain = ((vol < 0) ? 0 : (vol > 255 ? 255 : vol)) / 255.0f;
        MIX_SetTrackGain((MIX_Track *)sample->track, gain);
    }
}

// ============================================================================
// CONFIG FILE
// ============================================================================

// minIni handles writes; reads go through the in-memory cache below.
static char config_file[512] = "config.ini";

/* minIni reopens and rescans the file on every lookup. Loading a character
 * reads tens of thousands of keys (chbox.ini, char.ini), which takes over a
 * minute on Switch storage, so each file is parsed once and served from
 * memory. Lookup rules match minIni: case-insensitive names, the first
 * section with a given name wins, then the first key inside it. */
#define INI_CACHE_FILES 16

typedef struct {
    const char *section;
    const char *key;
    const char *value;
} IniEntry;

typedef struct {
    char path[512];
    char *text;
    IniEntry *entries;
    int count;
    int *slots; /* entry index + 1; 0 = empty */
    unsigned slot_mask;
    unsigned last_use;
} IniFileCache;

static IniFileCache g_ini_cache[INI_CACHE_FILES];
static IniFileCache *g_ini_current = NULL;
static unsigned g_ini_clock = 0;

/* Key used to record that a section name was already seen. */
static const char g_ini_section_marker[] = "\x01";

static int ini_lower(int c) {
    return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int ini_ieq(const char *a, const char *b) {
    while (*a && ini_lower((unsigned char)*a) == ini_lower((unsigned char)*b)) {
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

static unsigned ini_hash(const char *section, const char *key) {
    unsigned h = 2166136261u;
    for (const char *s = section; *s; s++) {
        h = (h ^ (unsigned)ini_lower((unsigned char)*s)) * 16777619u;
    }
    h = (h ^ 0xFFu) * 16777619u;
    for (const char *s = key; *s; s++) {
        h = (h ^ (unsigned)ini_lower((unsigned char)*s)) * 16777619u;
    }
    return h;
}

static int ini_find(const IniFileCache *c, const char *section, const char *key) {
    if (!c->slots) {
        return -1;
    }
    unsigned i = ini_hash(section, key) & c->slot_mask;
    for (;;) {
        int s = c->slots[i];
        if (s == 0) {
            return -1;
        }
        const IniEntry *e = &c->entries[s - 1];
        if (ini_ieq(e->section, section) && ini_ieq(e->key, key)) {
            return s - 1;
        }
        i = (i + 1) & c->slot_mask;
    }
}

static int ini_add(IniFileCache *c, const char *section, const char *key, const char *value) {
    if (ini_find(c, section, key) >= 0) {
        return 0;
    }
    IniEntry *e = &c->entries[c->count++];
    e->section = section;
    e->key = key;
    e->value = value;
    unsigned i = ini_hash(section, key) & c->slot_mask;
    while (c->slots[i] != 0) {
        i = (i + 1) & c->slot_mask;
    }
    c->slots[i] = c->count;
    return 1;
}

static char *ini_skip_leading(char *s) {
    while (*s > '\0' && *s <= ' ') {
        s++;
    }
    return s;
}

static char *ini_skip_trailing(char *end, const char *base) {
    while (end > base && end[-1] > '\0' && end[-1] <= ' ') {
        end--;
    }
    return end;
}

/* Same as minIni's cleanstring + QUOTE_DEQUOTE copy, done in place. */
static char *ini_clean_value(char *s) {
    int in_string = 0;
    char *ep;
    for (ep = s; *ep && ((*ep != ';' && *ep != '#') || in_string); ep++) {
        if (*ep == '"') {
            if (ep[1] == '"') {
                ep++;
            } else {
                in_string = !in_string;
            }
        } else if (*ep == '\\' && ep[1] == '"') {
            ep++;
        }
    }
    *ep = '\0';
    *ini_skip_trailing(ep, s) = '\0';

    ep = s + strlen(s);
    if (*s == '"' && ep > s + 1 && ep[-1] == '"') {
        s++;
        ep[-1] = '\0';
        char *d = s;
        for (char *r = s; *r; r++) {
            if ((*r == '"' || *r == '\\') && r[1] == '"') {
                r++;
            }
            *d++ = *r;
        }
        *d = '\0';
    }
    return s;
}

static void ini_cache_free(IniFileCache *c) {
    free(c->text);
    free(c->entries);
    free(c->slots);
    memset(c, 0, sizeof(*c));
}

static void ini_cache_parse(IniFileCache *c) {
    FILE *f = fopen(c->path, "rb");
    if (!f) {
        return;
    }
    size_t cap = 0;
    size_t len = 0;
    char chunk[16384];
    size_t got;
    while ((got = fread(chunk, 1, sizeof(chunk), f)) > 0) {
        if (len + got + 1 > cap) {
            size_t ncap = cap ? cap * 2 : sizeof(chunk) * 2;
            while (ncap < len + got + 1) {
                ncap *= 2;
            }
            char *n = (char *)realloc(c->text, ncap);
            if (!n) {
                fclose(f);
                free(c->text);
                c->text = NULL;
                return;
            }
            c->text = n;
            cap = ncap;
        }
        memcpy(c->text + len, chunk, got);
        len += got;
    }
    fclose(f);
    if (!c->text) {
        return;
    }
    c->text[len] = '\0';

    int lines = 2;
    for (size_t i = 0; i < len; i++) {
        if (c->text[i] == '\n') {
            lines++;
        }
    }
    unsigned slots = 16;
    while (slots < (unsigned)lines * 2) {
        slots <<= 1;
    }
    c->entries = (IniEntry *)malloc(sizeof(IniEntry) * (size_t)lines);
    c->slots = (int *)calloc(slots, sizeof(int));
    if (!c->entries || !c->slots) {
        free(c->text);
        free(c->entries);
        free(c->slots);
        c->text = NULL;
        c->entries = NULL;
        c->slots = NULL;
        return;
    }
    c->slot_mask = slots - 1;

    /* Keys above the first [section] belong to section "". */
    const char *section = "";
    int active = 1;
    ini_add(c, section, g_ini_section_marker, "");

    char *line = c->text;
    while (line) {
        char *next = strchr(line, '\n');
        if (next) {
            *next++ = '\0';
        }
        char *sp = ini_skip_leading(line);
        if (*sp == '[') {
            /* Any '[' line ends the current section for minIni. */
            char *ep = strrchr(sp, ']');
            active = 0;
            if (ep) {
                char *name = ini_skip_leading(sp + 1);
                *ini_skip_trailing(ep, name) = '\0';
                if (ini_add(c, name, g_ini_section_marker, "")) {
                    section = name;
                    active = 1;
                }
            }
        } else if (active && *sp != ';' && *sp != '#') {
            char *ep = strchr(sp, '=');
            if (!ep) {
                ep = strchr(sp, ':');
            }
            if (ep) {
                char *value = ini_skip_leading(ep + 1);
                *ini_skip_trailing(ep, sp) = '\0';
                ini_add(c, section, sp, ini_clean_value(value));
            }
        }
        line = next;
    }
}

static IniFileCache *ini_cache_get(const char *path) {
    if (g_ini_current && strcmp(g_ini_current->path, path) == 0) {
        g_ini_current->last_use = ++g_ini_clock;
        return g_ini_current;
    }
    IniFileCache *victim = &g_ini_cache[0];
    for (int i = 0; i < INI_CACHE_FILES; i++) {
        IniFileCache *c = &g_ini_cache[i];
        if (c->path[0] && strcmp(c->path, path) == 0) {
            c->last_use = ++g_ini_clock;
            g_ini_current = c;
            return c;
        }
        if (!c->path[0] || (victim->path[0] && c->last_use < victim->last_use)) {
            victim = c;
        }
    }
    ini_cache_free(victim);
    snprintf(victim->path, sizeof(victim->path), "%s", path);
    ini_cache_parse(victim);
    victim->last_use = ++g_ini_clock;
    g_ini_current = victim;
    return victim;
}

static void ini_cache_drop(const char *path) {
    for (int i = 0; i < INI_CACHE_FILES; i++) {
        if (g_ini_cache[i].path[0] && strcmp(g_ini_cache[i].path, path) == 0) {
            if (g_ini_current == &g_ini_cache[i]) {
                g_ini_current = NULL;
            }
            ini_cache_free(&g_ini_cache[i]);
        }
    }
}

static const char *ini_lookup(const char *section, const char *key) {
    if (!key) {
        return NULL;
    }
    IniFileCache *c = ini_cache_get(config_file);
    int i = ini_find(c, section ? section : "", key);
    return i >= 0 ? c->entries[i].value : NULL;
}

void platform_set_config_file(const char *filename) {
    char resolved[512];
    resolve_asset_path(filename, resolved, sizeof(resolved));
    strncpy(config_file, resolved, sizeof(config_file) - 1);
    config_file[sizeof(config_file) - 1] = '\0';
}

int platform_get_config_int(const char *section, const char *key, int default_value) {
    const char *v = ini_lookup(section, key);
    if (!v || !*v) {
        return default_value;
    }
    if (v[1] == 'x' || v[1] == 'X') {
        return (int)strtol(v, NULL, 16);
    }
    return (int)strtol(v, NULL, 10);
}

const char* platform_get_config_string(const char *section, const char *key, const char *default_value)
{
    static char out[256]; // static buffer for return value
    const char *v = ini_lookup(section, key);
    if (!v) {
        v = default_value ? default_value : "";
    }
    if (v != out) {
        snprintf(out, sizeof(out), "%s", v);
    }
    return out;
}

void platform_set_config_int(const char *section, const char *key, int value) {
    ini_putl(section, key, (long)value, config_file);
    ini_cache_drop(config_file);
}

void platform_set_config_string(const char *section, const char *key, const char *value) {
    ini_puts(section, key, value, config_file);
    ini_cache_drop(config_file);
}



int platform_file_exists(const char *filename) {
    char resolved[1024];
    return file_exists_raw(resolve_asset_path(filename, resolved, sizeof(resolved)));
}

float platform_get_config_float(const char *section, const char *key, float default_value) {
    const char *str = platform_get_config_string(section, key, "");
    if (str && *str) {
        return atof(str);
    }
    return default_value;
}

int platform_getr(PlatformColor color) {
    return (color >> 16) & 0xFF;
}

int platform_getg(PlatformColor color) {
    return (color >> 8) & 0xFF;
}

int platform_getb(PlatformColor color) {
    return color & 0xFF;
}

void platform_rest(int milliseconds) {
    SDL_Delay(milliseconds);
}

uint64_t platform_get_ticks(void) {
    return SDL_GetTicks();
}

void platform_bitmap_storage_size(const PlatformBitmap *bitmap, int *w, int *h) {
    int storage_w = 0;
    int storage_h = 0;
    if (bitmap && bitmap->surface) {
        const SDL_Surface *surf = (const SDL_Surface *)bitmap->surface;
        storage_w = surf->w;
        storage_h = surf->h;
    }
    if (w) {
        *w = storage_w;
    }
    if (h) {
        *h = storage_h;
    }
}

void platform_drawing_mode(int mode, void *pattern, int x_anchor, int y_anchor) {
    g_drawing_mode = mode;
    // SDL3 has no Allegro drawing-mode equivalent; the mode is applied in rectfill
}

void platform_masked_stretch_blit(PlatformBitmap *src, PlatformBitmap *dest,
                                  int src_x, int src_y, int src_w, int src_h,
                                  int dest_x, int dest_y, int dest_w, int dest_h) {
    if (src && src->surface && dest && dest->surface) {
        blit_scaled_masked((SDL_Surface *)src->surface, src_x, src_y, src_w, src_h,
                           (SDL_Surface *)dest->surface, dest_x, dest_y, dest_w, dest_h);
    }
}

void platform_clear(PlatformBitmap *bitmap) {
    platform_clear_bitmap(bitmap);
}

void platform_clear_keybuf(void) {
    SDL_FlushEvents(SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_UP);
}

void platform_set_trans_blender(int r, int g, int b, int a) {
    // Store alpha value for transparent drawing operations
    g_trans_alpha = a;
}

void platform_textprintf_right_ex(PlatformBitmap *bitmap, PlatformFont *font,
                                  int x, int y, PlatformColor color, PlatformColor bg,
                                  const char *format, ...) {
    if (bitmap && font) {
        va_list args;
        va_start(args, format);
        char buffer[1024];
        int written = vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        if (written >= (int)sizeof(buffer)) {
            buffer[sizeof(buffer) - 1] = '\0';
        }

        // Calculate width and draw right-aligned
        int w, h;
        if (TTF_GetStringSize((TTF_Font*)font->font, buffer, 0, &w, &h)) {
            platform_textout_ex(bitmap, font, buffer, x - w, y, color, bg);
        }
    }
}

void platform_alert_message(const char *format, ...) {
    va_list args;
    va_start(args, format);
    char buffer[1024];
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    fprintf(stderr, "ALERT: %s\n", buffer);
    if (g_window) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "HAMOOPI", buffer, g_window);
    }
}

void platform_stretch_sprite(PlatformBitmap *dest, PlatformBitmap *src, int x, int y, int w, int h) {
    if (dest && src) {
        platform_stretch_blit(src, dest, 0, 0, src->w, src->h, x, y, w, h);
    }
}
void platform_solid_mode(void) { g_drawing_mode = PDRAW_MODE_SOLID; }
void platform_draw_trans_sprite(PlatformBitmap *dest, PlatformBitmap *src, int x, int y) { platform_draw_sprite(dest, src, x, y); }

void platform_present_screen(void) {
    // Update the screen texture and present it to the window
    update_screen_with_renderer();
}

void platform_present_bitmap(PlatformBitmap *src) {
    if (!src || !src->surface || !g_renderer || !g_screen_texture) {
        return;
    }

    SDL_Surface *surf = (SDL_Surface *)src->surface;
    // Upload the top-left logical backbuffer region; pitch may be wider (e.g. bufferx).
    SDL_UpdateTexture(g_screen_texture, NULL, surf->pixels, surf->pitch);
    SDL_RenderClear(g_renderer);
    // NULL dest fills the window — GPU scales 640x480 → window size
    SDL_RenderTexture(g_renderer, g_screen_texture, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}

static void destroy_stage_bg_texture_only(void) {
    if (g_stage_bg_tex) {
        SDL_DestroyTexture(g_stage_bg_tex);
        g_stage_bg_tex = NULL;
    }
    g_stage_bg_src = NULL;
    g_stage_bg_w = 0;
    g_stage_bg_h = 0;
}

static void release_stage_gpu_textures(void) {
    destroy_stage_bg_texture_only();
    if (g_overlay_tex) {
        SDL_DestroyTexture(g_overlay_tex);
        g_overlay_tex = NULL;
    }
    g_overlay_tex_w = 0;
    g_overlay_tex_h = 0;
    for (int i = 0; i < PLATFORM_GPU_SPRITE_SLOTS; i++) {
        if (g_sprite_slots[i].tex) {
            SDL_DestroyTexture(g_sprite_slots[i].tex);
            g_sprite_slots[i].tex = NULL;
        }
        g_sprite_slots[i].bmp = NULL;
        g_sprite_slots[i].cache_key = -1;
        g_sprite_slots[i].w = 0;
        g_sprite_slots[i].h = 0;
    }
}

void platform_invalidate_stage_texture(void) {
    destroy_stage_bg_texture_only();
    g_stage_gpu_disabled = 0;
}

int platform_stage_gpu_available(void) {
    if (g_stage_gpu_disabled) {
        return 0;
    }
    return platform_host_stage_gpu();
}

void platform_invalidate_sprite_textures(void) {
    for (int i = 0; i < PLATFORM_GPU_SPRITE_SLOTS; i++) {
        if (g_sprite_slots[i].tex) {
            SDL_DestroyTexture(g_sprite_slots[i].tex);
            g_sprite_slots[i].tex = NULL;
        }
        g_sprite_slots[i].bmp = NULL;
        g_sprite_slots[i].cache_key = -1;
        g_sprite_slots[i].w = 0;
        g_sprite_slots[i].h = 0;
    }
}

static void render_texture_rect(SDL_Texture *tex, const SDL_Rect *src, const SDL_Rect *dst) {
    SDL_FRect srect;
    SDL_FRect drect;
    const SDL_FRect *sp = NULL;
    const SDL_FRect *dp = NULL;
    if (src) {
        srect.x = (float)src->x;
        srect.y = (float)src->y;
        srect.w = (float)src->w;
        srect.h = (float)src->h;
        sp = &srect;
    }
    if (dst) {
        drect.x = (float)dst->x;
        drect.y = (float)dst->y;
        drect.w = (float)dst->w;
        drect.h = (float)dst->h;
        dp = &drect;
    }
    SDL_RenderTexture(g_renderer, tex, sp, dp);
}

static int upload_surface_to_texture(SDL_Texture *tex, SDL_Surface *surf, int w, int h) {
    SDL_Surface *src = surf;
    SDL_Surface *converted = NULL;
    if (!tex || !surf || w <= 0 || h <= 0 || surf->w < w || surf->h < h) {
        return -1;
    }
    if (surf->format != g_tex_format) {
        SDL_Rect clip = {0, 0, w, h};
        converted = SDL_CreateSurface(w, h, g_tex_format);
        if (!converted || !SDL_BlitSurface(surf, &clip, converted, &clip)) {
            SDL_DestroySurface(converted);
            return -1;
        }
        src = converted;
    }

    void *tex_pixels = NULL;
    int tex_pitch = 0;
    int rc = -1;
    if (SDL_LockTexture(tex, NULL, &tex_pixels, &tex_pitch)) {
        const int row_bytes = w * 4;
        const Uint8 *src_row = (const Uint8 *)src->pixels;
        Uint8 *dst_row = (Uint8 *)tex_pixels;
        for (int y = 0; y < h; y++) {
            memcpy(dst_row, src_row, (size_t)row_bytes);
            src_row += src->pitch;
            dst_row += tex_pitch;
        }
        SDL_UnlockTexture(tex);
        rc = 0;
    } else {
        SDL_Rect rect = {0, 0, w, h};
        rc = SDL_UpdateTexture(tex, &rect, src->pixels, src->pitch) ? 0 : -1;
    }
    if (converted) {
        SDL_DestroySurface(converted);
    }
    return rc;
}

static int ensure_stage_bg_texture(PlatformBitmap *bg) {
    SDL_Surface *surf;
    int w;
    int h;
    if (!bg || !bg->surface || !g_renderer) {
        return -1;
    }
    surf = (SDL_Surface *)bg->surface;
    w = (bg->w > 0 && bg->w <= surf->w) ? bg->w : surf->w;
    h = (bg->h > 0 && bg->h <= surf->h) ? bg->h : surf->h;
    if (w <= 0 || h <= 0) {
        return -1;
    }
    if (g_stage_bg_tex && g_stage_bg_src == surf && g_stage_bg_w == w && g_stage_bg_h == h) {
        return 0;
    }
    destroy_stage_bg_texture_only();
    g_stage_bg_tex = SDL_CreateTexture(g_renderer, g_tex_format, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!g_stage_bg_tex) {
        fprintf(stderr, "stage BG texture failed: %s\n", SDL_GetError());
        return -1;
    }
    SDL_SetTextureBlendMode(g_stage_bg_tex, SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(g_stage_bg_tex, SDL_SCALEMODE_NEAREST);
    if (upload_surface_to_texture(g_stage_bg_tex, surf, w, h) != 0) {
        fprintf(stderr, "stage BG upload failed: %s\n", SDL_GetError());
        destroy_stage_bg_texture_only();
        return -1;
    }
    g_stage_bg_src = surf;
    g_stage_bg_w = w;
    g_stage_bg_h = h;
    return 0;
}

static void upload_colorkey_rows(SDL_Texture *tex, SDL_Surface *surf, int w, int h) {
    void *tex_pixels = NULL;
    int tex_pitch = 0;
    const Uint32 magenta_rgb = 0x00FF00FF;
    if (!SDL_LockTexture(tex, NULL, &tex_pixels, &tex_pitch)) {
        return;
    }
    if (SDL_MUSTLOCK(surf)) {
        SDL_LockSurface(surf);
    }
    for (int y = 0; y < h; y++) {
        const Uint32 *src_row = (const Uint32 *)((const Uint8 *)surf->pixels + y * surf->pitch);
        Uint32 *dst_row = (Uint32 *)((Uint8 *)tex_pixels + y * tex_pitch);
        for (int x = 0; x < w; x++) {
            const Uint32 p = src_row[x];
            dst_row[x] = ((p & 0x00FFFFFF) == magenta_rgb) ? 0x00000000 : (p | 0xFF000000);
        }
    }
    if (SDL_MUSTLOCK(surf)) {
        SDL_UnlockSurface(surf);
    }
    SDL_UnlockTexture(tex);
}

static int upload_overlay_colorkey(PlatformBitmap *overlay) {
    SDL_Surface *surf;
    int w;
    int h;
    if (!overlay || !overlay->surface || !g_renderer) {
        return -1;
    }
    surf = (SDL_Surface *)overlay->surface;
    w = (overlay->w > 0 && overlay->w <= surf->w) ? overlay->w : surf->w;
    h = (overlay->h > 0 && overlay->h <= surf->h) ? overlay->h : surf->h;
    if (w <= 0 || h <= 0) {
        return -1;
    }
    if (!g_overlay_tex || g_overlay_tex_w != w || g_overlay_tex_h != h) {
        if (g_overlay_tex) {
            SDL_DestroyTexture(g_overlay_tex);
            g_overlay_tex = NULL;
        }
        g_overlay_tex = SDL_CreateTexture(g_renderer, g_tex_format, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!g_overlay_tex) {
            fprintf(stderr, "overlay texture failed: %s\n", SDL_GetError());
            return -1;
        }
        SDL_SetTextureBlendMode(g_overlay_tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(g_overlay_tex, SDL_SCALEMODE_NEAREST);
        g_overlay_tex_w = w;
        g_overlay_tex_h = h;
    }
    upload_colorkey_rows(g_overlay_tex, surf, w, h);
    return 0;
}

static int ensure_gpu_sprite_slot(const PlatformGpuSprite *spr) {
    SDL_Surface *surf;
    int w;
    int h;
    GpuSpriteSlot *slot;
    if (!spr || !spr->bmp || !spr->bmp->surface || !g_renderer) {
        return -1;
    }
    if (spr->slot < 0 || spr->slot >= PLATFORM_GPU_SPRITE_SLOTS) {
        return -1;
    }
    surf = (SDL_Surface *)spr->bmp->surface;
    w = (spr->bmp->w > 0 && spr->bmp->w <= surf->w) ? spr->bmp->w : surf->w;
    h = (spr->bmp->h > 0 && spr->bmp->h <= surf->h) ? spr->bmp->h : surf->h;
    if (w <= 0 || h <= 0 || w > 512 || h > 512 || SDL_BYTESPERPIXEL(surf->format) != 4) {
        return -1;
    }
    slot = &g_sprite_slots[spr->slot];
    if (slot->tex && slot->bmp == spr->bmp && slot->cache_key == spr->cache_key &&
        slot->w == w && slot->h == h) {
        return 0;
    }
    if (slot->tex && (slot->w != w || slot->h != h)) {
        SDL_DestroyTexture(slot->tex);
        slot->tex = NULL;
    }
    if (!slot->tex) {
        slot->tex = SDL_CreateTexture(g_renderer, g_tex_format, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!slot->tex) {
            fprintf(stderr, "sprite texture failed: %s\n", SDL_GetError());
            return -1;
        }
        SDL_SetTextureBlendMode(slot->tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(slot->tex, SDL_SCALEMODE_NEAREST);
    }
    upload_colorkey_rows(slot->tex, surf, w, h);
    slot->bmp = spr->bmp;
    slot->cache_key = spr->cache_key;
    slot->w = w;
    slot->h = h;
    return 0;
}

static void draw_gpu_sprites(const PlatformGpuSprite *sprites, int sprite_count, int cam_w, int cam_h) {
    int win_w = (g_window_w > 0) ? g_window_w : cam_w;
    int win_h = (g_window_h > 0) ? g_window_h : cam_h;
    if (!sprites || sprite_count <= 0 || cam_w < 1 || cam_h < 1) {
        return;
    }
    /* The output can differ from the requested size (browser CSS, resizes). */
    int out_w = 0;
    int out_h = 0;
    if (SDL_GetCurrentRenderOutputSize(g_renderer, &out_w, &out_h) && out_w > 0 && out_h > 0) {
        win_w = out_w;
        win_h = out_h;
    }
    for (int i = 0; i < sprite_count; i++) {
        const PlatformGpuSprite *spr = &sprites[i];
        SDL_Rect dst;
        const GpuSpriteSlot *slot;
        if (!spr->visible || !spr->bmp || !spr->bmp->surface || ensure_gpu_sprite_slot(spr) != 0) {
            continue;
        }
        slot = &g_sprite_slots[spr->slot];
        if (!slot->tex) {
            continue;
        }
        dst.x = spr->x * win_w / cam_w;
        dst.y = spr->y * win_h / cam_h;
        dst.w = slot->w * win_w / cam_w;
        dst.h = slot->h * win_h / cam_h;
        if (dst.w < 1) {
            dst.w = 1;
        }
        if (dst.h < 1) {
            dst.h = 1;
        }
        render_texture_rect(slot->tex, NULL, &dst);
    }
}

void platform_present_stage(PlatformBitmap *bg,
                            int cam_x, int cam_y, int cam_w, int cam_h,
                            const PlatformGpuSprite *sprites, int sprite_count,
                            PlatformBitmap *overlay) {
    SDL_Rect src;
    if (!g_renderer || !bg || !overlay || g_stage_gpu_disabled) {
        if (overlay) {
            platform_present_bitmap(overlay);
        }
        return;
    }
    if (ensure_stage_bg_texture(bg) != 0 || upload_overlay_colorkey(overlay) != 0) {
        g_stage_gpu_disabled = 1;
        platform_present_bitmap(overlay);
        return;
    }
    if (cam_x < 0) {
        cam_x = 0;
    }
    if (cam_y < 0) {
        cam_y = 0;
    }
    if (cam_w < 1) {
        cam_w = 1;
    }
    if (cam_h < 1) {
        cam_h = 1;
    }
    if (cam_x >= g_stage_bg_w || cam_y >= g_stage_bg_h) {
        platform_present_bitmap(overlay);
        return;
    }
    if (cam_x + cam_w > g_stage_bg_w) {
        cam_w = g_stage_bg_w - cam_x;
    }
    if (cam_y + cam_h > g_stage_bg_h) {
        cam_h = g_stage_bg_h - cam_y;
    }
    if (cam_w < 1 || cam_h < 1) {
        platform_present_bitmap(overlay);
        return;
    }
    src.x = cam_x;
    src.y = cam_y;
    src.w = cam_w;
    src.h = cam_h;
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
    render_texture_rect(g_stage_bg_tex, &src, NULL);
    draw_gpu_sprites(sprites, sprite_count, cam_w, cam_h);
    render_texture_rect(g_overlay_tex, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}