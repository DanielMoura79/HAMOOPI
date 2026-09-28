// platform_sdl2.c - SDL2 implementation of platform abstraction layer

#include "platform.h"
#include "platform_host.h"
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_mixer.h>
#include <SDL_ttf.h>
#include <stdarg.h>
#include <string.h>
#include <stdint.h>
#include <stdio.h>
#include "minIni.h"


// Global state
static SDL_Window *g_window = NULL;
static SDL_Renderer *g_renderer = NULL;
static SDL_Texture *g_screen_texture = NULL;
static SDL_Texture *g_stage_bg_tex = NULL;
static SDL_Texture *g_overlay_tex = NULL;
static int g_overlay_tex_w = 0;
static int g_overlay_tex_h = 0;
static SDL_Surface *g_stage_bg_src = NULL; /* non-owning; identity of last uploaded BG */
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
static PlatformBitmap *g_screen = NULL;
static Uint32 g_tex_format = SDL_PIXELFORMAT_ARGB8888;
static SDL_Surface *g_present_stage = NULL; /* optional convert staging for present */
static volatile Uint8 *g_sdl_key_state = NULL;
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
static SDL_GameController *g_pads[PLATFORM_MAX_PADS];
static SDL_Joystick *g_joys[PLATFORM_MAX_PADS];
static int g_pad_binds_set = 0;

// Drawing state
static int g_drawing_mode = PDRAW_MODE_SOLID;
static int g_trans_alpha = 255;

// Reusable flip scratch buffers (avoid alloc/free every call)
static SDL_Surface *g_hflip_surface = NULL;
static SDL_Surface *g_vflip_surface = NULL;
static SDL_Surface *g_vhflip_surface = NULL;
static SDL_PixelFormat *g_argb8888_format = NULL;

static SDL_PixelFormat *get_argb8888_format(void) {
    if (!g_argb8888_format) {
        g_argb8888_format = SDL_AllocFormat(SDL_PIXELFORMAT_ARGB8888);
    }
    return g_argb8888_format;
}

static SDL_Surface *ensure_scratch_surface(SDL_Surface **slot, int w, int h) {
    if (!slot) {
        return NULL;
    }
    if (*slot && ((*slot)->w < w || (*slot)->h < h)) {
        SDL_FreeSurface(*slot);
        *slot = NULL;
    }
    if (!*slot) {
        *slot = SDL_CreateRGBSurface(0, w, h, 32,
                                     0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
    }
    return *slot;
}

static void copy_colorkey(SDL_Surface *src, SDL_Surface *dst) {
    if (!src || !dst) {
        return;
    }
    Uint32 key = 0;
    if (SDL_GetColorKey(src, &key) == 0) {
        SDL_SetColorKey(dst, SDL_TRUE, key);
    }
}

// Helper function to update screen using renderer and texture
static int upload_surface_to_screen_texture(SDL_Surface *surf) {
    if (!surf || !g_screen_texture || g_back_w <= 0 || g_back_h <= 0) {
        return -1;
    }

    SDL_Surface *src = surf;
    SDL_Rect clip = {0, 0, g_back_w, g_back_h};

    /* Convert when the software surface format does not match the GLES texture. */
    if (surf->format->format != g_tex_format) {
        if (!g_present_stage ||
            g_present_stage->w != g_back_w ||
            g_present_stage->h != g_back_h ||
            g_present_stage->format->format != g_tex_format) {
            if (g_present_stage) {
                SDL_FreeSurface(g_present_stage);
                g_present_stage = NULL;
            }
            g_present_stage = SDL_CreateRGBSurfaceWithFormat(0, g_back_w, g_back_h, 32, g_tex_format);
        }
        if (!g_present_stage) {
            return -1;
        }
        if (SDL_BlitSurface(surf, &clip, g_present_stage, &clip) != 0) {
            return -1;
        }
        src = g_present_stage;
    }

    const int row_bytes = g_back_w * 4;

    /* Fast path: contiguous 640x480 upload (no per-row loop). */
    if (src->w >= g_back_w && src->h >= g_back_h && src->pitch == row_bytes) {
        return SDL_UpdateTexture(g_screen_texture, NULL, src->pixels, src->pitch);
    }

    void *tex_pixels = NULL;
    int tex_pitch = 0;
    if (SDL_LockTexture(g_screen_texture, NULL, &tex_pixels, &tex_pitch) == 0) {
        const Uint8 *src_row = (const Uint8 *)src->pixels;
        Uint8 *dst_row = (Uint8 *)tex_pixels;
        if (tex_pitch == src->pitch && tex_pitch == row_bytes) {
            memcpy(dst_row, src_row, (size_t)row_bytes * (size_t)g_back_h);
        } else {
            for (int y = 0; y < g_back_h; y++) {
                memcpy(dst_row, src_row, (size_t)row_bytes);
                src_row += src->pitch;
                dst_row += tex_pitch;
            }
        }
        SDL_UnlockTexture(g_screen_texture);
        return 0;
    }

    return SDL_UpdateTexture(g_screen_texture, NULL, src->pixels, src->pitch);
}

static void update_screen_with_renderer(void) {
    if (g_screen && g_screen->surface && g_renderer && g_screen_texture) {
        if (upload_surface_to_screen_texture((SDL_Surface *)g_screen->surface) != 0) {
            return;
        }
        SDL_RenderClear(g_renderer);
        SDL_RenderCopy(g_renderer, g_screen_texture, NULL, NULL);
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

int platform_init(void) {
    if (platform_host_pre_sdl_init() != 0) {
        return -1;
    }

    /* ---------- SDL hints ---------- */
    SDL_SetHint(SDL_HINT_RENDER_VSYNC, "0");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_SetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION, "1");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d,opengl,opengles2,software");
    platform_host_set_sdl_hints();

    /* VIDEO + TIMER + gamepads (Joy-Con / Pro / desktop pads) */
    Uint32 sdl_flags = SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER;
    sdl_flags |= platform_host_extra_sdl_init_flags();
    if (SDL_Init(sdl_flags) < 0) {
        fprintf(stderr, "SDL_Init(VIDEO) failed: %s\n", SDL_GetError());
        return -1;
    }

    const char* driver = SDL_GetCurrentVideoDriver();
    printf("SDL video driver: %s\n", driver);

    init_key_mapping();
    platform_host_post_sdl_init();

    /* Open up to 2 pads (GameController preferred, raw joystick fallback). */
    memset(g_pads, 0, sizeof(g_pads));
    memset(g_joys, 0, sizeof(g_joys));
    {
        int pad_slot = 0;
        int n = SDL_NumJoysticks();
        for (int i = 0; i < n && pad_slot < PLATFORM_MAX_PADS; i++) {
            if (SDL_IsGameController(i)) {
                g_pads[pad_slot] = SDL_GameControllerOpen(i);
                if (g_pads[pad_slot]) {
                    printf("GameController P%d: %s\n", pad_slot + 1,
                           SDL_GameControllerName(g_pads[pad_slot]));
                    pad_slot++;
                    continue;
                }
            }
            g_joys[pad_slot] = SDL_JoystickOpen(i);
            if (g_joys[pad_slot]) {
                printf("Joystick P%d: %s\n", pad_slot + 1, SDL_JoystickName(g_joys[pad_slot]));
                pad_slot++;
            }
        }
        if (pad_slot == 0) {
            printf("No gamepads detected at startup\n");
        }
    }

    /* ---------- Init AUDIO (optional) ---------- */
    int audio_enabled = 1;

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "SDL audio disabled: %s\n", SDL_GetError());
        audio_enabled = 0;
    }

    if (audio_enabled) {
        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
            fprintf(stderr, "Mix_OpenAudio failed: %s\n", Mix_GetError());
            audio_enabled = 0;
        }
    }

    /* ---------- Init SDL_image ---------- */
    int img_flags = IMG_INIT_PNG | IMG_INIT_JPG;
    if ((IMG_Init(img_flags) & img_flags) != img_flags) {
        fprintf(stderr, "IMG_Init failed: %s\n", IMG_GetError());
        /* Not fatal */
    }

    /* Asset base path: host override (e.g. romfs:/) or executable directory. */
    if (!platform_host_resolve_base_path(g_base_path, sizeof(g_base_path))) {
        char *base = SDL_GetBasePath();
        if (base) {
            strncpy(g_base_path, base, sizeof(g_base_path) - 1);
            g_base_path[sizeof(g_base_path) - 1] = '\0';
            SDL_free(base);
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
    // SDL2 uses UTF-8 internally, no action needed
}

int platform_install_timer(void) {
    // SDL2 timer is initialized with SDL_Init
    return 0;
}

int platform_install_keyboard(void) {
    // SDL2 keyboard is initialized with SDL_Init
    g_sdl_key_state = SDL_GetKeyboardState(&g_key_state_size);

    // Initialize translated key state array
    memset((void*)g_translated_key_state, 0, sizeof(g_translated_key_state));

    return 0;
}

int platform_install_mouse(void) {
    // SDL2 mouse is initialized with SDL_Init
    return 0;
}

void platform_set_color_depth(int depth) {
    // SDL2 handles color depth automatically
}

int platform_set_gfx_mode(int mode, int width, int height, int v_width, int v_height) {
    Uint32 flags = SDL_WINDOW_SHOWN;

    platform_host_adjust_gfx_mode(&mode, &width, &height);
    flags |= platform_host_window_flags();

    if (mode == PGFX_AUTODETECT_FULLSCREEN) {
        flags |= SDL_WINDOW_FULLSCREEN;
    }

    // Destroy existing resources if they exist
    if (g_stage_bg_tex) {
        SDL_DestroyTexture(g_stage_bg_tex);
        g_stage_bg_tex = NULL;
        g_stage_bg_src = NULL;
    }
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
    if (g_overlay_tex) {
        SDL_DestroyTexture(g_overlay_tex);
        g_overlay_tex = NULL;
        g_overlay_tex_w = 0;
        g_overlay_tex_h = 0;
    }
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
            SDL_FreeSurface((SDL_Surface*)g_screen->surface);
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

    g_window = SDL_CreateWindow("HAMOOPI",
                                 SDL_WINDOWPOS_CENTERED,
                                 SDL_WINDOWPOS_CENTERED,
                                 width, height,
                                 flags);

    if (!g_window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        return -1;
    }

    // Prefer accelerated; enable vsync only when the host wants it (Switch).
    {
        Uint32 rflags = SDL_RENDERER_ACCELERATED;
        if (platform_host_prefer_vsync()) {
            rflags |= SDL_RENDERER_PRESENTVSYNC;
        }
        g_renderer = SDL_CreateRenderer(g_window, -1, rflags);
    }
    if (!g_renderer) {
        g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED);
    }
    if (!g_renderer) {
        g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!g_renderer) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(g_window);
        g_window = NULL;
        return -1;
    }

    /* Prefer ARGB8888 so CPU surfaces match the texture (avoids per-frame convert).
     * Only fall back if CreateTexture rejects it. */
    {
        static const Uint32 candidates[] = {
            SDL_PIXELFORMAT_ARGB8888,
            SDL_PIXELFORMAT_ABGR8888,
            SDL_PIXELFORMAT_RGBA8888,
            SDL_PIXELFORMAT_BGRA8888,
        };
        g_screen_texture = NULL;
        g_tex_format = SDL_PIXELFORMAT_ARGB8888;
        for (size_t c = 0; c < sizeof(candidates) / sizeof(candidates[0]); c++) {
            g_screen_texture = SDL_CreateTexture(g_renderer, candidates[c],
                                                 SDL_TEXTUREACCESS_STREAMING,
                                                 g_back_w, g_back_h);
            if (g_screen_texture) {
                g_tex_format = candidates[c];
                break;
            }
        }
        {
            SDL_RendererInfo info;
            if (SDL_GetRendererInfo(g_renderer, &info) == 0) {
                printf("SDL renderer: %s, texture format: %s\n",
                       info.name ? info.name : "?",
                       SDL_GetPixelFormatName(g_tex_format));
            }
        }
    }
    if (!g_screen_texture) {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(g_renderer);
        SDL_DestroyWindow(g_window);
        g_renderer = NULL;
        g_window = NULL;
        return -1;
    }
    SDL_SetTextureBlendMode(g_screen_texture, SDL_BLENDMODE_NONE);
#if SDL_VERSION_ATLEAST(2, 0, 12)
    SDL_SetTextureScaleMode(g_screen_texture, SDL_ScaleModeNearest);
#endif

    if (g_present_stage) {
        SDL_FreeSurface(g_present_stage);
        g_present_stage = NULL;
    }
    // Logical screen surface for CPU composition at base resolution
    g_screen = (PlatformBitmap*)malloc(sizeof(PlatformBitmap));
    if (g_screen) {
        g_screen->surface = SDL_CreateRGBSurface(0, g_back_w, g_back_h, 32,
                                                  0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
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
    // Timer callbacks are no longer used in SDL2 implementation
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

        SDL_GameController *pad = g_pads[p];
        if (pad && SDL_GameControllerGetAttached(pad)) {
            Sint16 axis_x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
            Sint16 axis_y = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY);

            up = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_UP) ||
                 (axis_y < -PLATFORM_STICK_DEADZONE);
            down = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_DOWN) ||
                   (axis_y > PLATFORM_STICK_DEADZONE);
            left = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) ||
                   (axis_x < -PLATFORM_STICK_DEADZONE);
            right = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) ||
                    (axis_x > PLATFORM_STICK_DEADZONE);

            bt1 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A);
            bt2 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B);
            bt3 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X);
            bt4 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_Y);
            bt5 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            bt6 = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            select = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK);
            start = SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START);
        } else if (g_joys[p] && SDL_JoystickGetAttached(g_joys[p])) {
            SDL_Joystick *joy = g_joys[p];
            Uint8 hat = SDL_JoystickGetHat(joy, 0);
            Sint16 axis_x = SDL_JoystickNumAxes(joy) > 0 ? SDL_JoystickGetAxis(joy, 0) : 0;
            Sint16 axis_y = SDL_JoystickNumAxes(joy) > 1 ? SDL_JoystickGetAxis(joy, 1) : 0;

            up = (hat & SDL_HAT_UP) || (axis_y < -PLATFORM_STICK_DEADZONE);
            down = (hat & SDL_HAT_DOWN) || (axis_y > PLATFORM_STICK_DEADZONE);
            left = (hat & SDL_HAT_LEFT) || (axis_x < -PLATFORM_STICK_DEADZONE);
            right = (hat & SDL_HAT_RIGHT) || (axis_x > PLATFORM_STICK_DEADZONE);

            /* Common Switch/SDL button order for raw joysticks */
            bt1 = SDL_JoystickGetButton(joy, 0);
            bt2 = SDL_JoystickGetButton(joy, 1);
            bt3 = SDL_JoystickGetButton(joy, 2);
            bt4 = SDL_JoystickGetButton(joy, 3);
            bt5 = SDL_JoystickGetButton(joy, 4);
            bt6 = SDL_JoystickGetButton(joy, 5);
            select = SDL_JoystickGetButton(joy, 6);
            start = SDL_JoystickGetButton(joy, 7);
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
    // Update SDL events to refresh keyboard state
    SDL_PumpEvents();

    // Update mouse state (map window coords to logical backbuffer)
    int mx = 0;
    int my = 0;
    Uint32 mouse_state = SDL_GetMouseState(&mx, &my);
    if (g_window_w > 0 && g_window_h > 0) {
        platform_mouse_x = mx * g_back_w / g_window_w;
        platform_mouse_y = my * g_back_h / g_window_h;
    } else {
        platform_mouse_x = mx;
        platform_mouse_y = my;
    }
    platform_mouse_b = 0;
    if (mouse_state & SDL_BUTTON(SDL_BUTTON_LEFT)) platform_mouse_b |= 1;
    if (mouse_state & SDL_BUTTON(SDL_BUTTON_RIGHT)) platform_mouse_b |= 2;
    if (mouse_state & SDL_BUTTON(SDL_BUTTON_MIDDLE)) platform_mouse_b |= 4;

    // Check for close button / controller connect
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT && g_close_callback) {
            g_close_callback();
        }
        if (event.type == SDL_CONTROLLERDEVICEADDED) {
            int slot = -1;
            for (int i = 0; i < PLATFORM_MAX_PADS; i++) {
                if (!g_pads[i]) {
                    slot = i;
                    break;
                }
            }
            if (slot >= 0) {
                SDL_GameController *pad = SDL_GameControllerOpen(event.cdevice.which);
                if (pad) {
                    g_pads[slot] = pad;
                    printf("GameController P%d connected: %s\n", slot + 1, SDL_GameControllerName(pad));
                }
            }
        }
        if (event.type == SDL_CONTROLLERDEVICEREMOVED) {
            for (int i = 0; i < PLATFORM_MAX_PADS; i++) {
                if (g_pads[i] &&
                    SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_pads[i])) == event.cdevice.which) {
                    SDL_GameControllerClose(g_pads[i]);
                    g_pads[i] = NULL;
                    printf("GameController P%d disconnected\n", i + 1);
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
            g_translated_key_state[i] = g_sdl_key_state[scancode];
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
        pb->surface = SDL_CreateRGBSurface(0, width, height, 32,
                                           0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000);
        pb->w = width;
        pb->h = height;

        if (!pb->surface) {
            free(pb);
            return NULL;
        }

        // Set magenta (255, 0, 255) as the color key for transparency
        SDL_Surface *surf = (SDL_Surface*)pb->surface;
        SDL_SetColorKey(surf, SDL_TRUE, SDL_MapRGB(surf->format, 255, 0, 255));
    }
    return pb;
}

void platform_destroy_bitmap(PlatformBitmap *bitmap) {
    if (bitmap) {
        if (bitmap->surface) {
            SDL_FreeSurface(bitmap->surface);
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
                     path, IMG_GetError());
        return NULL;
    }

    SDL_Surface *surface = SDL_ConvertSurfaceFormat(loaded, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(loaded);

    if (!surface) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "SDL_ConvertSurfaceFormat failed for '%s': %s",
                     filename, SDL_GetError());
        return NULL;
    }

    // Enable transparency (magenta)
    Uint32 colorkey = SDL_MapRGB(surface->format, 255, 0, 255);
    SDL_SetColorKey(surface, SDL_TRUE, colorkey);

    PlatformBitmap *pb = malloc(sizeof(PlatformBitmap));
    if (!pb) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "malloc() failed allocating PlatformBitmap for '%s'", filename);
        SDL_FreeSurface(surface);
        return NULL;
    }

    pb->surface = surface;
    pb->w = surface->w;
    pb->h = surface->h;

    return pb;
}



void platform_clear_bitmap(PlatformBitmap *bitmap) {
    if (bitmap && bitmap->surface) {
        SDL_FillRect(bitmap->surface, NULL, 0);
    }
}

void platform_clear_to_color(PlatformBitmap *bitmap, PlatformColor color) {
    if (bitmap && bitmap->surface) {
        SDL_Surface *surf = (SDL_Surface*)bitmap->surface;
        SDL_FillRect(surf, NULL, color);

        // If clearing to magenta (255, 0, 255), set it as the color key for transparency
        // This is the standard Allegro transparency color
        if ((color & 0x00FFFFFF) == 0x00FF00FF) {  // Check if RGB is 255, 0, 255
            SDL_SetColorKey(surf, SDL_TRUE, SDL_MapRGB(surf->format, 255, 0, 255));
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

void platform_stretch_blit(PlatformBitmap *src, PlatformBitmap *dest,
                          int src_x, int src_y, int src_w, int src_h,
                          int dest_x, int dest_y, int dest_w, int dest_h) {
    if (!src || !src->surface || !dest || !dest->surface) {
        return;
    }
    /* Identity self-blit was used as a no-op in menus; skip the full copy. */
    if (src == dest && src_x == dest_x && src_y == dest_y &&
        src_w == dest_w && src_h == dest_h) {
        return;
    }
    SDL_Rect src_rect = { src_x, src_y, src_w, src_h };
    SDL_Rect dest_rect = { dest_x, dest_y, dest_w, dest_h };
    SDL_BlitScaled((SDL_Surface*)src->surface, &src_rect, (SDL_Surface*)dest->surface, &dest_rect);
}

void platform_blit(PlatformBitmap *src, PlatformBitmap *dest,
                  int src_x, int src_y, int dest_x, int dest_y, int w, int h) {
    if (src && src->surface && dest && dest->surface && w > 0 && h > 0) {
        SDL_Surface *dest_surf = (SDL_Surface*)dest->surface;

        // When replacing a sprite buffer region, clear only that region with the
        // color key first. SDL color-key blit skips transparent source pixels, so
        // without this the previous frame remains visible in those holes.
        if (dest_x == 0 && dest_y == 0 && src_x == 0 && src_y == 0) {
            Uint32 magenta = SDL_MapRGB(dest_surf->format, 255, 0, 255);
            SDL_Rect clear_rect = { 0, 0, w, h };
            SDL_FillRect(dest_surf, &clear_rect, magenta);
            SDL_SetColorKey(dest_surf, SDL_TRUE, magenta);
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
    Uint32 key = 0;
    const int had_key = (SDL_GetColorKey(src_surf, &key) == 0);
    if (had_key) {
        SDL_SetColorKey(src_surf, SDL_FALSE, 0);
    }
    SDL_Rect src_rect = { src_x, src_y, w, h };
    SDL_Rect dest_rect = { dest_x, dest_y, w, h };
    SDL_BlitSurface(src_surf, &src_rect, dest_surf, &dest_rect);
    if (had_key) {
        SDL_SetColorKey(src_surf, SDL_TRUE, key);
    }
}

void platform_masked_blit(PlatformBitmap *src, PlatformBitmap *dest,
                         int src_x, int src_y, int dest_x, int dest_y, int w, int h) {
    // SDL2 blit is already masked by color key / alpha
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
    // Rotation requires SDL2_gfx or manual implementation
    // For now, just draw without rotation
    platform_draw_sprite(dest, src, x, y);
}

void platform_pivot_sprite(PlatformBitmap *dest, PlatformBitmap *src,
                          int x, int y, int cx, int cy, int angle) {
    // Rotation requires SDL2_gfx or manual implementation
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
            // Extract RGB components from the color
            SDL_PixelFormat *fmt = surface->format;
            Uint8 r, g, b, a;
            SDL_GetRGBA(color, fmt, &r, &g, &b, &a);

            // Apply transparency by blending manually
            SDL_LockSurface(surface);
            for (int y = rect.y; y < rect.y + rect.h && y < surface->h; y++) {
                for (int x = rect.x; x < rect.x + rect.w && x < surface->w; x++) {
                    if (x >= 0 && y >= 0) {
                        // Get the destination pixel
                        Uint32 *pixels = (Uint32 *)surface->pixels;
                        Uint32 dst_pixel = pixels[y * (surface->pitch / 4) + x];

                        // Get destination RGB
                        Uint8 dst_r, dst_g, dst_b;
                        SDL_GetRGB(dst_pixel, fmt, &dst_r, &dst_g, &dst_b);

                        // Alpha blend: result = src * alpha + dst * (1 - alpha)
                        float alpha = g_trans_alpha / 255.0f;
                        Uint8 result_r = (Uint8)(r * alpha + dst_r * (1.0f - alpha));
                        Uint8 result_g = (Uint8)(g * alpha + dst_g * (1.0f - alpha));
                        Uint8 result_b = (Uint8)(b * alpha + dst_b * (1.0f - alpha));

                        // Write blended pixel
                        pixels[y * (surface->pitch / 4) + x] = SDL_MapRGB(fmt, result_r, result_g, result_b);
                    }
                }
            }
            SDL_UnlockSurface(surface);
        } else {
            // Solid mode - use normal SDL_FillRect
            SDL_FillRect(surface, &rect, color);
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
    return SDL_MapRGB(get_argb8888_format(), r, g, b);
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
    TTF_Font *font = TTF_OpenFont(path, size);

    if (!font) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "TTF_OpenFont failed for '%s': %s",
                     path, TTF_GetError());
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

/* Blended TTF glyphs mix with the destination. On a magenta color-key
 * layer that mix turns gray, orange and red edges pink. Stamp solid RGB
 * on color-key pixels and blend only over already-opaque pixels. */
static void blit_text_surface(SDL_Surface *text, SDL_Surface *dest, int x, int y) {
    Uint32 key = 0;
    const int has_key = (SDL_GetColorKey(dest, &key) == 0);
    const Uint32 key_rgb = key & 0x00FFFFFFu;

    if (!has_key ||
        text->format->format != SDL_PIXELFORMAT_ARGB8888 ||
        dest->format->format != SDL_PIXELFORMAT_ARGB8888 ||
        dest->w <= 0 || dest->h <= 0) {
        SDL_Rect dest_rect = { x, y, text->w, text->h };
        SDL_BlitSurface(text, NULL, dest, &dest_rect);
        return;
    }

    if (SDL_MUSTLOCK(dest)) {
        SDL_LockSurface(dest);
    }
    const Uint32 corner = *(const Uint32 *)dest->pixels;
    const int colorkey_canvas = ((corner & 0x00FFFFFFu) == key_rgb);
    if (SDL_MUSTLOCK(dest)) {
        SDL_UnlockSurface(dest);
    }
    /* Opaque menus (logo already drawn) can use SDL's blend. */
    if (!colorkey_canvas) {
        SDL_Rect dest_rect = { x, y, text->w, text->h };
        SDL_BlitSurface(text, NULL, dest, &dest_rect);
        return;
    }

    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    int x1 = x + text->w;
    int y1 = y + text->h;
    if (x1 > dest->w) {
        x1 = dest->w;
    }
    if (y1 > dest->h) {
        y1 = dest->h;
    }
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    if (SDL_MUSTLOCK(text)) {
        SDL_LockSurface(text);
    }
    if (SDL_MUSTLOCK(dest)) {
        SDL_LockSurface(dest);
    }

    for (int dy = y0; dy < y1; dy++) {
        const Uint32 *srow = (const Uint32 *)((const Uint8 *)text->pixels + (dy - y) * text->pitch);
        Uint32 *drow = (Uint32 *)((Uint8 *)dest->pixels + dy * dest->pitch);
        for (int dx = x0; dx < x1; dx++) {
            const Uint32 sp = srow[dx - x];
            const int sa = (int)((sp >> 24) & 0xFF);
            if (sa < 16) {
                continue;
            }
            const int sr = (sp >> 16) & 0xFF;
            const int sg = (sp >> 8) & 0xFF;
            const int sb = sp & 0xFF;
            Uint32 *dp = &drow[dx];
            const Uint32 old = *dp;
            if ((old & 0x00FFFFFFu) == key_rgb) {
                if (sa < 128) {
                    continue;
                }
                *dp = 0xFF000000u | ((Uint32)sr << 16) | ((Uint32)sg << 8) | (Uint32)sb;
            } else if (sa >= 250) {
                *dp = 0xFF000000u | ((Uint32)sr << 16) | ((Uint32)sg << 8) | (Uint32)sb;
            } else {
                const int dr = (old >> 16) & 0xFF;
                const int dg = (old >> 8) & 0xFF;
                const int db = old & 0xFF;
                const int ia = 255 - sa;
                const int r = (sr * sa + dr * ia) / 255;
                const int g = (sg * sa + dg * ia) / 255;
                const int b = (sb * sa + db * ia) / 255;
                *dp = 0xFF000000u | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
            }
        }
    }

    if (SDL_MUSTLOCK(dest)) {
        SDL_UnlockSurface(dest);
    }
    if (SDL_MUSTLOCK(text)) {
        SDL_UnlockSurface(text);
    }
}

void platform_textout_ex(PlatformBitmap *bitmap, PlatformFont *font,
                        const char *text, int x, int y,
                        PlatformColor color, PlatformColor bg) {
    if (bitmap && bitmap->surface && font && font->font && text) {
        SDL_Color fg = { (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF, 255 };
        SDL_Surface *text_surface = TTF_RenderUTF8_Blended(font->font, text, fg);

        if (text_surface) {
            blit_text_surface(text_surface, (SDL_Surface *)bitmap->surface, x, y);
            SDL_FreeSurface(text_surface);
        }
    }
}

void platform_textout_centre_ex(PlatformBitmap *bitmap, PlatformFont *font,
                               const char *text, int x, int y,
                               PlatformColor color, PlatformColor bg) {
    if (bitmap && bitmap->surface && font && font->font && text) {
        int w, h;
        if (TTF_SizeText(font->font, text, &w, &h) == 0) {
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
    (void)digi;
    (void)midi;
    (void)cfg;

    if (TTF_Init() < 0) {
        fprintf(stderr, "TTF_Init failed: %s\n", TTF_GetError());
        return -1;
    }

    /* platform_init may already have opened audio; do not fail the boot path. */
    if (Mix_QuerySpec(NULL, NULL, NULL) == 0) {
        if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
            fprintf(stderr, "Mix_OpenAudio failed: %s\n", Mix_GetError());
            /* Continue without audio rather than aborting startup. */
        }
    }

    const char *driver = SDL_GetCurrentAudioDriver();
    if (driver) {
        printf("SDL audio driver: %s\n", driver);
    } else {
        printf("No SDL audio driver\n");
    }

    Mix_AllocateChannels(16);
    return 0;
}

PlatformSample* platform_load_sample(const char *filename) {
    char resolved[1024];
    const char *path = resolve_asset_path(filename, resolved, sizeof(resolved));
    Mix_Chunk *chunk = Mix_LoadWAV(path);

    if (!chunk) {
        // Try alternate extension
        char alt_filename[1024];
        strncpy(alt_filename, path, sizeof(alt_filename) - 5);
        alt_filename[sizeof(alt_filename) - 5] = '\0';

        char *ext = strrchr(alt_filename, '.');
        if (ext) {
            strcpy(ext, ".ogg");
            chunk = Mix_LoadWAV(alt_filename);
        }
    }

    if (!chunk) {
        return NULL;
    }

    PlatformSample *ps = (PlatformSample*)malloc(sizeof(PlatformSample));
    if (ps) {
        ps->chunk = chunk;
        ps->channel = -1;
    } else {
        Mix_FreeChunk(chunk);
    }

    return ps;
}

PlatformMidi* platform_load_midi(const char *filename) {
    char resolved[1024];
    const char *path = resolve_asset_path(filename, resolved, sizeof(resolved));
    Mix_Music *music = Mix_LoadMUS(path);

    if (!music) {
        // Try alternate extension
        char alt_filename[1024];
        strncpy(alt_filename, path, sizeof(alt_filename) - 5);
        alt_filename[sizeof(alt_filename) - 5] = '\0';

        char *ext = strrchr(alt_filename, '.');
        if (ext) {
            strcpy(ext, ".ogg");
            music = Mix_LoadMUS(alt_filename);
        }
    }

    if (!music) {
        return NULL;
    }

    PlatformMidi *pm = (PlatformMidi*)malloc(sizeof(PlatformMidi));
    if (pm) {
        pm->music = music;
    } else {
        Mix_FreeMusic(music);
    }

    return pm;
}

void platform_destroy_sample(PlatformSample *sample) {
    if (sample) {
        if (sample->chunk) {
            Mix_FreeChunk(sample->chunk);
        }
        free(sample);
    }
}

void platform_destroy_midi(PlatformMidi *midi) {
    if (midi) {
        if (midi->music) {
            Mix_FreeMusic(midi->music);
        }
        free(midi);
    }
}

int platform_play_sample(PlatformSample *sample, int vol, int pan, int freq, int loop) {
    if (sample && sample->chunk) {
        Mix_VolumeChunk(sample->chunk, (vol * MIX_MAX_VOLUME) / 255);
        sample->channel = Mix_PlayChannel(-1, sample->chunk, loop ? -1 : 0);
        return sample->channel;
    }
    return -1;
}

int platform_play_midi(PlatformMidi *midi, int loop) {
    if (midi && midi->music) {
        return Mix_PlayMusic(midi->music, loop ? -1 : 0);
    }
    return -1;
}

void platform_stop_midi(void) {
    Mix_HaltMusic();
}

void platform_set_volume(int digi, int midi) {
    Mix_Volume(-1, (digi * MIX_MAX_VOLUME) / 255);
    Mix_VolumeMusic((midi * MIX_MAX_VOLUME) / 255);
}

void platform_adjust_sample(PlatformSample *sample, int vol, int pan, int freq, int loop) {
    if (sample && sample->chunk) {
        Mix_VolumeChunk(sample->chunk, (vol * MIX_MAX_VOLUME) / 255);
        if (sample->channel >= 0) {
            Mix_Volume(sample->channel, (vol * MIX_MAX_VOLUME) / 255);
        }
    }
}

// ============================================================================
// CONFIG FILE
// ============================================================================

// minIni configuration - uses standard stdio
static char config_file[512] = "config.ini";

void platform_set_config_file(const char *filename) {
    char resolved[512];
    resolve_asset_path(filename, resolved, sizeof(resolved));
    strncpy(config_file, resolved, sizeof(config_file) - 1);
    config_file[sizeof(config_file) - 1] = '\0';
}

int platform_get_config_int(const char *section, const char *key, int default_value) {
    return (int)ini_getl(section, key, (long)default_value, config_file);
}

const char* platform_get_config_string(const char *section, const char *key, const char *default_value)
{
    static char out[256]; // static buffer for return value
    ini_gets(section, key, default_value ? default_value : "", out, sizeof(out), config_file);
    return out;
}

void platform_set_config_int(const char *section, const char *key, int value) {
    ini_putl(section, key, (long)value, config_file);
}

void platform_set_config_string(const char *section, const char *key, const char *value) {
    ini_puts(section, key, value, config_file);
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

void platform_drawing_mode(int mode, void *pattern, int x_anchor, int y_anchor) {
    g_drawing_mode = mode;
    // Note: SDL2 doesn't have direct equivalent, would need custom implementation
}

void platform_masked_stretch_blit(PlatformBitmap *src, PlatformBitmap *dest,
                                  int src_x, int src_y, int src_w, int src_h,
                                  int dest_x, int dest_y, int dest_w, int dest_h) {
    // SDL2 blit is already masked
    platform_stretch_blit(src, dest, src_x, src_y, src_w, src_h, dest_x, dest_y, dest_w, dest_h);
}

void platform_clear(PlatformBitmap *bitmap) {
    platform_clear_bitmap(bitmap);
}

void platform_clear_keybuf(void) {
    // SDL2 event queue is cleared automatically
    SDL_FlushEvents(SDL_KEYDOWN, SDL_KEYUP);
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
        if (TTF_SizeText((TTF_Font*)font->font, buffer, &w, &h) == 0) {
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

void platform_draw_trans_sprite(PlatformBitmap *dest, PlatformBitmap *src, int x, int y) {
    if (!dest || !dest->surface || !src || !src->surface || src->w <= 0 || src->h <= 0) {
        return;
    }
    if (g_trans_alpha >= 255) {
        platform_draw_sprite(dest, src, x, y);
        return;
    }
    if (g_trans_alpha <= 0) {
        return;
    }
    SDL_Surface *src_surf = (SDL_Surface *)src->surface;
    SDL_Surface *dest_surf = (SDL_Surface *)dest->surface;
    if (src_surf->format->BytesPerPixel != 4 || dest_surf->format->BytesPerPixel != 4) {
        platform_draw_sprite(dest, src, x, y);
        return;
    }

    const int x0 = x < 0 ? 0 : x;
    const int y0 = y < 0 ? 0 : y;
    int x1 = x + src->w;
    int y1 = y + src->h;
    if (x1 > dest->w) {
        x1 = dest->w;
    }
    if (y1 > dest->h) {
        y1 = dest->h;
    }
    if (x0 >= x1 || y0 >= y1) {
        return;
    }

    const int a = g_trans_alpha;
    const int ia = 255 - a;
    const Uint32 magenta = 0x00FF00FFu;
    if (SDL_MUSTLOCK(src_surf)) {
        SDL_LockSurface(src_surf);
    }
    if (SDL_MUSTLOCK(dest_surf)) {
        SDL_LockSurface(dest_surf);
    }
    for (int dy = y0; dy < y1; dy++) {
        const Uint32 *srow = (const Uint32 *)((const Uint8 *)src_surf->pixels + (dy - y) * src_surf->pitch);
        Uint32 *drow = (Uint32 *)((Uint8 *)dest_surf->pixels + dy * dest_surf->pitch);
        for (int dx = x0; dx < x1; dx++) {
            const Uint32 sp = srow[dx - x];
            if ((sp & 0x00FFFFFFu) == magenta) {
                continue;
            }
            const int sr = (sp >> 16) & 0xFF;
            const int sg = (sp >> 8) & 0xFF;
            const int sb = sp & 0xFF;
            const Uint32 old = drow[dx];
            const int dr = (old >> 16) & 0xFF;
            const int dg = (old >> 8) & 0xFF;
            const int db = old & 0xFF;
            const int r = (sr * a + dr * ia) / 255;
            const int g = (sg * a + dg * ia) / 255;
            const int b = (sb * a + db * ia) / 255;
            drow[dx] = 0xFF000000u | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
        }
    }
    if (SDL_MUSTLOCK(dest_surf)) {
        SDL_UnlockSurface(dest_surf);
    }
    if (SDL_MUSTLOCK(src_surf)) {
        SDL_UnlockSurface(src_surf);
    }
}

void platform_present_screen(void) {
    // Update the screen texture and present it to the window
    update_screen_with_renderer();
}

void platform_present_bitmap(PlatformBitmap *src) {
    if (!src || !src->surface || !g_renderer || !g_screen_texture) {
        return;
    }

    if (upload_surface_to_screen_texture((SDL_Surface *)src->surface) != 0) {
        fprintf(stderr, "present upload failed: %s\n", SDL_GetError());
        return;
    }
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
    /* NULL dest fills the window — GPU scales 640x480 → window size */
    SDL_RenderCopy(g_renderer, g_screen_texture, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}

void platform_invalidate_stage_texture(void) {
    if (g_stage_bg_tex) {
        SDL_DestroyTexture(g_stage_bg_tex);
        g_stage_bg_tex = NULL;
    }
    g_stage_bg_src = NULL;
    g_stage_bg_w = 0;
    g_stage_bg_h = 0;
    /* New stage selected: allow GPU path again. */
    g_stage_gpu_disabled = 0;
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

int platform_stage_gpu_available(void) {
    if (g_stage_gpu_disabled) {
        return 0;
    }
    /* Switch keeps the software path. Desktop composites the stage on the GPU. */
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

/* Switch GLES: avoid CreateTextureFromSurface (can hang on large bitmaps).
 * Use the same LockTexture/UpdateTexture path as present_bitmap. */
static int upload_surface_to_texture(SDL_Texture *tex, SDL_Surface *surf, int w, int h) {
    if (!tex || !surf || w <= 0 || h <= 0) {
        return -1;
    }
    if (surf->w < w || surf->h < h) {
        return -1;
    }

    SDL_Surface *src = surf;
    SDL_Surface *converted = NULL;
    if (surf->format->format != g_tex_format) {
        converted = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, g_tex_format);
        if (!converted) {
            return -1;
        }
        SDL_Rect clip = {0, 0, w, h};
        if (SDL_BlitSurface(surf, &clip, converted, &clip) != 0) {
            SDL_FreeSurface(converted);
            return -1;
        }
        src = converted;
    }

    const int row_bytes = w * 4;
    int rc = -1;
    void *tex_pixels = NULL;
    int tex_pitch = 0;
    if (SDL_LockTexture(tex, NULL, &tex_pixels, &tex_pitch) == 0) {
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
        rc = SDL_UpdateTexture(tex, &rect, src->pixels, src->pitch);
    }

    if (converted) {
        SDL_FreeSurface(converted);
    }
    return rc;
}

static int ensure_stage_bg_texture(PlatformBitmap *bg) {
    if (!bg || !bg->surface || !g_renderer) {
        return -1;
    }
    SDL_Surface *surf = (SDL_Surface *)bg->surface;
    const int w = (bg->w > 0 && bg->w <= surf->w) ? bg->w : surf->w;
    const int h = (bg->h > 0 && bg->h <= surf->h) ? bg->h : surf->h;
    if (w <= 0 || h <= 0) {
        return -1;
    }
    if (g_stage_bg_tex && g_stage_bg_src == surf && g_stage_bg_w == w && g_stage_bg_h == h) {
        return 0;
    }
    destroy_stage_bg_texture_only();

    g_stage_bg_tex = SDL_CreateTexture(g_renderer, g_tex_format,
                                       SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!g_stage_bg_tex) {
        /* Fall back to STATIC if STREAMING is rejected for this size. */
        g_stage_bg_tex = SDL_CreateTexture(g_renderer, g_tex_format,
                                           SDL_TEXTUREACCESS_STATIC, w, h);
    }
    if (!g_stage_bg_tex) {
        fprintf(stderr, "stage BG texture failed: %s\n", SDL_GetError());
        return -1;
    }
    SDL_SetTextureBlendMode(g_stage_bg_tex, SDL_BLENDMODE_NONE);
#if SDL_VERSION_ATLEAST(2, 0, 12)
    SDL_SetTextureScaleMode(g_stage_bg_tex, SDL_ScaleModeNearest);
#endif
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

static int upload_overlay_colorkey(PlatformBitmap *overlay) {
    if (!overlay || !overlay->surface || !g_renderer) {
        return -1;
    }
    SDL_Surface *surf = (SDL_Surface *)overlay->surface;
    const int w = (overlay->w > 0 && overlay->w <= surf->w) ? overlay->w : surf->w;
    const int h = (overlay->h > 0 && overlay->h <= surf->h) ? overlay->h : surf->h;
    if (w <= 0 || h <= 0) {
        return -1;
    }

    if (!g_overlay_tex || g_overlay_tex_w != w || g_overlay_tex_h != h) {
        if (g_overlay_tex) {
            SDL_DestroyTexture(g_overlay_tex);
            g_overlay_tex = NULL;
        }
        g_overlay_tex = SDL_CreateTexture(g_renderer, g_tex_format,
                                          SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!g_overlay_tex) {
            fprintf(stderr, "overlay texture failed: %s\n", SDL_GetError());
            return -1;
        }
        SDL_SetTextureBlendMode(g_overlay_tex, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2, 0, 12)
        SDL_SetTextureScaleMode(g_overlay_tex, SDL_ScaleModeNearest);
#endif
        g_overlay_tex_w = w;
        g_overlay_tex_h = h;
    }

    void *tex_pixels = NULL;
    int tex_pitch = 0;
    if (SDL_LockTexture(g_overlay_tex, NULL, &tex_pixels, &tex_pitch) != 0) {
        return -1;
    }

    /* Magenta RGB → alpha 0. Matches makecol(255,0,255) on our 32-bit surfaces. */
    const Uint32 magenta_rgb = 0x00FF00FF;
    if (SDL_MUSTLOCK(surf)) {
        SDL_LockSurface(surf);
    }
    for (int y = 0; y < h; y++) {
        const Uint32 *src_row = (const Uint32 *)((const Uint8 *)surf->pixels + y * surf->pitch);
        Uint32 *dst_row = (Uint32 *)((Uint8 *)tex_pixels + y * tex_pitch);
        for (int x = 0; x < w; x++) {
            const Uint32 p = src_row[x];
            if ((p & 0x00FFFFFF) == magenta_rgb) {
                dst_row[x] = 0x00000000;
            } else {
                dst_row[x] = p | 0xFF000000;
            }
        }
    }
    if (SDL_MUSTLOCK(surf)) {
        SDL_UnlockSurface(surf);
    }
    SDL_UnlockTexture(g_overlay_tex);
    return 0;
}

/* Magenta→alpha upload for one fighter/FX frame (only on cache miss). */
static int upload_sprite_colorkey_to_texture(SDL_Texture *tex, SDL_Surface *surf, int w, int h) {
    if (!tex || !surf || w <= 0 || h <= 0 || surf->w < w || surf->h < h) {
        return -1;
    }
    if (surf->format->BytesPerPixel != 4) {
        return -1;
    }
    void *tex_pixels = NULL;
    int tex_pitch = 0;
    if (SDL_LockTexture(tex, NULL, &tex_pixels, &tex_pitch) != 0) {
        return -1;
    }
    const Uint32 magenta_rgb = 0x00FF00FF;
    if (SDL_MUSTLOCK(surf)) {
        SDL_LockSurface(surf);
    }
    for (int y = 0; y < h; y++) {
        const Uint32 *src_row = (const Uint32 *)((const Uint8 *)surf->pixels + y * surf->pitch);
        Uint32 *dst_row = (Uint32 *)((Uint8 *)tex_pixels + y * tex_pitch);
        for (int x = 0; x < w; x++) {
            const Uint32 p = src_row[x];
            if ((p & 0x00FFFFFF) == magenta_rgb) {
                dst_row[x] = 0x00000000;
            } else {
                dst_row[x] = p | 0xFF000000;
            }
        }
    }
    if (SDL_MUSTLOCK(surf)) {
        SDL_UnlockSurface(surf);
    }
    SDL_UnlockTexture(tex);
    return 0;
}

static int ensure_gpu_sprite_slot(const PlatformGpuSprite *spr) {
    if (!spr || !spr->bmp || !spr->bmp->surface || !g_renderer) {
        return -1;
    }
    if (spr->slot < 0 || spr->slot >= PLATFORM_GPU_SPRITE_SLOTS) {
        return -1;
    }
    SDL_Surface *surf = (SDL_Surface *)spr->bmp->surface;
    const int w = (spr->bmp->w > 0 && spr->bmp->w <= surf->w) ? spr->bmp->w : surf->w;
    const int h = (spr->bmp->h > 0 && spr->bmp->h <= surf->h) ? spr->bmp->h : surf->h;
    if (w <= 0 || h <= 0 || w > 512 || h > 512) {
        return -1;
    }

    GpuSpriteSlot *slot = &g_sprite_slots[spr->slot];
    if (slot->tex && slot->bmp == spr->bmp && slot->cache_key == spr->cache_key &&
        slot->w == w && slot->h == h) {
        return 0;
    }

    if (slot->tex && (slot->w != w || slot->h != h)) {
        SDL_DestroyTexture(slot->tex);
        slot->tex = NULL;
    }
    if (!slot->tex) {
        slot->tex = SDL_CreateTexture(g_renderer, g_tex_format,
                                      SDL_TEXTUREACCESS_STREAMING, w, h);
        if (!slot->tex) {
            fprintf(stderr, "sprite texture failed: %s\n", SDL_GetError());
            return -1;
        }
        SDL_SetTextureBlendMode(slot->tex, SDL_BLENDMODE_BLEND);
#if SDL_VERSION_ATLEAST(2, 0, 12)
        SDL_SetTextureScaleMode(slot->tex, SDL_ScaleModeNearest);
#endif
    }

    if (upload_sprite_colorkey_to_texture(slot->tex, surf, w, h) != 0) {
        return -1;
    }
    slot->bmp = spr->bmp;
    slot->cache_key = spr->cache_key;
    slot->w = w;
    slot->h = h;
    return 0;
}

static void draw_gpu_sprites(const PlatformGpuSprite *sprites, int sprite_count,
                             int cam_w, int cam_h) {
    if (!sprites || sprite_count <= 0 || cam_w < 1 || cam_h < 1) {
        return;
    }
    const int win_w = (g_window_w > 0) ? g_window_w : cam_w;
    const int win_h = (g_window_h > 0) ? g_window_h : cam_h;

    for (int i = 0; i < sprite_count; i++) {
        const PlatformGpuSprite *spr = &sprites[i];
        if (!spr->visible || !spr->bmp || !spr->bmp->surface) {
            continue;
        }
        /* Skip a bad sprite; do not tear down the whole GPU stage path. */
        if (ensure_gpu_sprite_slot(spr) != 0) {
            continue;
        }
        const GpuSpriteSlot *slot = &g_sprite_slots[spr->slot];
        if (!slot->tex) {
            continue;
        }
        SDL_Rect dst = {
            spr->x * win_w / cam_w,
            spr->y * win_h / cam_h,
            slot->w * win_w / cam_w,
            slot->h * win_h / cam_h
        };
        if (dst.w < 1) {
            dst.w = 1;
        }
        if (dst.h < 1) {
            dst.h = 1;
        }
        /* Prefer RenderCopy: flipped frames are uploaded already mirrored. */
        SDL_RenderCopy(g_renderer, slot->tex, NULL, &dst);
    }
}

void platform_present_stage(PlatformBitmap *bg,
                            int cam_x, int cam_y, int cam_w, int cam_h,
                            const PlatformGpuSprite *sprites, int sprite_count,
                            PlatformBitmap *overlay) {
    /* Never leave the last frame on screen: always fall back to classic present. */
    if (!g_renderer || !bg || !overlay) {
        if (overlay) {
            platform_present_bitmap(overlay);
        }
        return;
    }
    if (g_stage_gpu_disabled) {
        platform_present_bitmap(overlay);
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

    SDL_Rect src = { cam_x, cam_y, cam_w, cam_h };
    SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
    SDL_RenderClear(g_renderer);
    /* GPU scales camera rect to the full window. */
    SDL_RenderCopy(g_renderer, g_stage_bg_tex, &src, NULL);
    draw_gpu_sprites(sprites, sprite_count, cam_w, cam_h);
    SDL_RenderCopy(g_renderer, g_overlay_tex, NULL, NULL);
    SDL_RenderPresent(g_renderer);
}