#include <snes.h>
#include "platform_snes.h"

#include <string.h>

#include "audio.h"
#include "../../core/combat/fight_input.h"
#include "../../core/combat/fight_limits.h"
#include "../../presentation/match_display.h"

enum {
    STAGE_MAP = 0x6000, TEXT_MAP = 0x6800, TEXT_GFX = 0x3000,
    OBJ_GFX = 0x4000, OBJ_PAGE = 0x1000, EFFECT_TILE = 160,
    EFFECT_GFX = OBJ_GFX + EFFECT_TILE * 16,
    SCREEN_H = 224, TEXT_COLS = 32, TEXT_ROWS = SCREEN_H / 8,
    BAR_TILE = 96, INTERFACE_TILES = 96 + 45, DMA_BUDGET = 5120
};

typedef struct {
    SnesSprite *sprite;
    const SnesSpriteDefinition *definition;
    const SnesObjFrame *shown;
    const SnesObjFrame *next;
    SnesSprite last;
} Actor;

extern const u8 interface_tiles[], effect_tiles[];


static const u16 text_palettes[4][16] = {
    {0, 0x7fff, 0x7fff, 0x7fff, 0x7fff, 0x0421},
    {0, 0x7f24, 0x7ffa, 0x7f24, 0x7f24, 0x0421},
    {0, 0x321f, 0x4b5f, 0x321f, 0x321f, 0x0421},
    {0, 0x1b5f, 0x7bff, 0x121a, 0x0843, 0x0421},
};
static const u16 effect_palette[16] = {
    0, 0x0c63, 0x70c8, 0x7b31, 0x7fff, 0, 0x035f, 0x7fff,
};

static u16 overlay[32][TEXT_COLS];
static u8 dirty[TEXT_ROWS];
static Actor actors[2];
static SnesSprite *shots;
static SnesSprite *sparks;
static SnesSprite *shadows;
static SnesSprite last_effects[3][2];
static u16 scroll_x;
static u8 object_count;
static u8 last_objects;
static u8 first_actor;
static u8 pending;
static u8 debug_objects;
static const BannerArt *banner;
static u8 banner_row;
static u8 banner_pending;

void platform_snes_init(void)
{
    audio_init();
}

u16 platform_snes_pad(u8 player)
{
    return padsCurrent(player);
}

u16 platform_snes_pressed(u8 player)
{
    return padsDown(player);
}

void platform_snes_load_sram(u8 *bytes, u16 size)
{
    consoleLoadSram(bytes, size);
}

void platform_snes_save_sram(u8 *bytes, u16 size)
{
    consoleCopySram(bytes, size);
}

u16 platform_snes_combat_input(u16 buttons)
{
    /* Gather native direction bits and remap Y and B to the light attacks. */
    return ((buttons >> 8) & (FIGHT_UP | FIGHT_DOWN | FIGHT_LEFT | FIGHT_RIGHT)) |
           (buttons & (KEY_R | KEY_L | KEY_X | KEY_A)) |
           ((buttons >> 6) & (FIGHT_LIGHT_PUNCH | FIGHT_LIGHT_KICK));
}

u16 platform_snes_ticks(void)
{
    return snes_vblank_count;
}

void platform_snes_idle(void)
{
    audio_process();
    WaitForVBlank();
}

static void object(s16 x, s16 y, u16 tile, u8 attr, u8 large)
{
    u16 offset;
    s16 size = large ? 32 : 16;

    if (x <= -size || x >= SCREEN_W || y <= -size || y >= SCREEN_H || object_count >= 128) {
        return;
    }
    offset = object_count * 4;
    oamMemory[offset] = (u8)x;
    oamMemory[offset + 1] = (u8)y;
    oamMemory[offset + 2] = (u8)tile;
    oamMemory[offset + 3] = (u8)((tile >> 8) | attr);
    if (x < 0 || large) {
        oamMemory[512 + (object_count >> 2)] |= ((large << 1) | (x < 0)) << ((object_count & 3) << 1);
    }
    object_count++;
}

static void draw_actor(Actor *actor, u8 page)
{
    const SnesObjFrame *frame = actor->shown;
    const SnesSprite *sprite = actor->sprite;
    const u8 *piece;
    u16 base;
    u8 i, tile, large, attr;
    s16 x, y;

    if (!frame || !sprite || !sprite->visible) {
        return;
    }
    piece = frame->pieces;
    base = (u16)page << 8;
    attr = (page << 1) | 0x20 | (sprite->flipped << 6);
    for (i = 0; i < frame->count; i++) {
        x = *piece++;
        y = *piece++;
        tile = *piece++;
        large = tile & 1;
        if (sprite->flipped) {
            x = (s16)actor->definition->width - (large ? 32 : 16) - x;
        }
        object(sprite->x + x, sprite->y + y, base | (tile & 0xfe), attr, large);
    }
}

static void draw_effects(void)
{
    u8 i;
    s16 x;

    for (i = 0; i < 2; i++) {
        if (shots && shots[i].visible) {
            x = shots[i].x + 24;
            object(x, shots[i].y + 8, EFFECT_TILE + 4 + (shots[i].frame % 3) * 2,
                   0x34 | (shots[i].flipped << 6), 0);
        }
        if (sparks && sparks[i].visible) {
            object(sparks[i].x - 8, sparks[i].y - 8, EFFECT_TILE + 10,
                   0x34 | ((sparks[i].frame & 1) << 6), 0);
        }
    }
}

static void draw_shadows(void)
{
    u8 i;

    if (!shadows) {
        return;
    }
    for (i = 0; i < 2; i++) {
        if (shadows[i].visible) {
            object(shadows[i].x, shadows[i].y, EFFECT_TILE, 0x14, 0);
            object(shadows[i].x + 16, shadows[i].y, EFFECT_TILE + 2, 0x14, 0);
        }
    }
}

void video_box(s16 x1, s16 y1, s16 x2, s16 y2, u8 color)
{
    s16 x, y;
    u8 attr = 0x30 | (color << 1);

    if (!object_count) {
        memset(&oamMemory[512], 0, 32);
    }
    for (x = x1; x <= x2; x += 16) {
        object(x, y1, EFFECT_TILE + 12, attr, 0);
        object(x, y2, EFFECT_TILE + 12, attr, 0);
    }
    for (y = y1; y <= y2; y += 16) {
        object(x1, y, EFFECT_TILE + 14, attr, 0);
        object(x2, y, EFFECT_TILE + 14, attr, 0);
    }
}

void video_bodies(SnesSprite *left, SnesSprite *right)
{
    actors[0].sprite = left;
    actors[1].sprite = right;
}

void video_effects(SnesSprite *projectiles, SnesSprite *hits, SnesSprite *ground)
{
    shots = projectiles;
    sparks = hits;
    shadows = ground;
}

static void cell(u8 x, u8 y, u16 value)
{
    if (overlay[y][x] != value) {
        overlay[y][x] = value;
        dirty[y] = 1;
    }
}

void video_text(u8 x, u8 y, const char *text, u8 color)
{
    u16 attr = 0x2000 | ((u16)color << 10);

    while (*text && x < TEXT_COLS) {
        cell(x++, y, attr | (*text++ - 31));
    }
}

void video_center(u8 y, const char *text, u8 color)
{
    u8 width = strlen(text);

    video_text(width < TEXT_COLS ? (TEXT_COLS - width) / 2 : 0, y, text, color);
}

void video_clear_row(u8 y)
{
    u8 x;

    for (x = 0; x < TEXT_COLS; x++) {
        cell(x, y, 0);
    }
}

void video_banner(const BannerArt *art, u8 row)
{
    u8 x, y, left;
    u16 tile;

    if (banner == art && banner_row == row) {
        return;
    }
    if (banner) {
        left = (TEXT_COLS - banner->width) / 2;
        for (y = 0; y < banner->height; y++) {
            for (x = 0; x < banner->width; x++) {
                cell(left + x, banner_row + y, 0);
            }
        }
    }
    banner = art;
    banner_row = row;
    banner_pending = art != 0;
    if (art) {
        left = (TEXT_COLS - art->width) / 2;
        tile = 0x2000 | (5 << 10) | INTERFACE_TILES;
        for (y = 0; y < art->height; y++) {
            for (x = 0; x < art->width; x++) {
                cell(left + x, row + y, tile++);
            }
        }
    }
}

void video_meter(u8 x, u8 y, s16 value, s16 trail, u8 fill, u8 count, u8 reverse)
{
    static const u8 bar_offsets[] = {0, 9, 17, 24, 30, 35, 39, 42, 44};
    s16 maximum = fill == METER_SPECIAL ? MAX_SPECIAL : MAX_ENERGY;
    s16 width = match_display_meter_width(value, count * 8, maximum);
    s16 red = match_display_meter_width(trail, count * 8, maximum);
    u16 attr = 0x2000 | ((u16)fill << 10) | (reverse ? 0x4000 : 0);
    s16 whole;
    s16 lag;
    u8 i;

    for (i = 0; i < count; i++) {
        whole = width > 8 ? 8 : width > 0 ? width : 0;
        lag = red > 8 ? 8 : red > whole ? red : whole;
        cell(x + (reverse ? count - i - 1 : i), y,
             attr | (BAR_TILE + bar_offsets[whole] + lag - whole));
        width -= 8;
        red -= 8;
    }
}

void video_scene(const Background *background, u16 scroll)
{
    u8 i;
    static const u16 box_color[] = {0x27ff, 0x03ff, 0x7e40};

    setScreenOff();
    setMode(BG_MODE1, 0);
    bgSetDisable(2);
    bgSetGfxPtr(0, 0);
    bgSetGfxPtr(1, TEXT_GFX);
    bgSetMapPtr(0, STAGE_MAP, background->wide ? SC_64x32 : SC_32x32);
    bgSetMapPtr(1, TEXT_MAP, SC_32x32);
    bgSetScroll(0, scroll, 0);
    bgSetScroll(1, 0, 0);
    scroll_x = scroll;

    dmaCopyVram((u8 *)background->tiles, 0, background->bytes);
    dmaCopyVram((u8 *)background->map, STAGE_MAP, background->wide ? 4096 : 2048);
    dmaCopyCGram((u8 *)background->palette, 0, 32);
    dmaCopyVram((u8 *)interface_tiles, TEXT_GFX, INTERFACE_TILES * 32);
    dmaCopyCGram((u8 *)text_palettes, 16, sizeof(text_palettes));

    dmaCopyVram((u8 *)effect_tiles, EFFECT_GFX, 2048);
    dmaCopyCGram((u8 *)effect_palette, 160, sizeof(effect_palette));
    for (i = 0; i < 3; i++) {
        dmaCopyCGram((u8 *)&box_color[i], 128 + (3 + i) * 16 + 7, 2);
    }
    oamInit();
    memset(&oamMemory[512], 0, 32);
    REG_OBSEL = OBJ_SIZE16_L32 | (OBJ_GFX >> 13);
    last_objects = 0;
    object_count = 0;
    first_actor = 0;
    pending = 0;
    debug_objects = 0;
    banner = 0;
    banner_row = 0;
    banner_pending = 0;
    memset(actors, 0, sizeof(actors));
    memset(last_effects, 0, sizeof(last_effects));
    memset(overlay, 0, sizeof(overlay));
    memset(dirty, 0, sizeof(dirty));
    dmaCopyVram((u8 *)overlay, TEXT_MAP, sizeof(overlay));
    video_effects(0, 0, 0);
}

void video_show(void)
{
    video_present();
    while (video_pending()) {
        video_present();
    }
    setScreenOn();
}

void video_scroll(u16 scroll)
{
    scroll_x = scroll;
}

u8 video_pending(void)
{
    return pending;
}

static u8 sprite_changed(const SnesSprite *sprite, SnesSprite *last)
{
    if (!sprite || (!sprite->visible && !last->visible)) {
        return 0;
    }
    if (!memcmp(sprite, last, sizeof(*sprite))) {
        return 0;
    }
    *last = *sprite;
    return 1;
}

void video_present(void)
{
    u16 budget = DMA_BUDGET;
    u16 banner_bytes = 0;
    u8 i, page;
    u8 rebuild = object_count || debug_objects;
    Actor *actor;
    const SnesObjFrame *frame;
    const SnesSpriteDefinition *definition;

    /* Prepare OAM before NMI. Its tiles are replaced in the same VBlank.
       Alternate which fighter can use the full DMA budget. */
    pending = 0;
    if (banner_pending) {
        banner_bytes = (u16)banner->width * banner->height * 32;
        /* Send the new artwork and its tile map together. */
        budget -= banner_bytes + 32 + TEXT_ROWS * 64;
    }
    for (i = 0; i < 2; i++) {
        page = first_actor ^ i;
        actor = &actors[page];
        actor->next = 0;
        rebuild |= sprite_changed(actor->sprite, &actor->last);
        rebuild |= sprite_changed(shots ? &shots[i] : 0, &last_effects[0][i]);
        rebuild |= sprite_changed(sparks ? &sparks[i] : 0, &last_effects[1][i]);
        rebuild |= sprite_changed(shadows ? &shadows[i] : 0, &last_effects[2][i]);
        if (!actor->sprite || !actor->sprite->visible) {
            continue;
        }
        definition = actor->sprite->definition;
        frame = &definition->frames[actor->sprite->frame];
        if (frame == actor->shown) {
            continue;
        }
        if (frame->bytes <= budget) {
            actor->definition = definition;
            actor->shown = frame;
            actor->next = frame;
            budget -= frame->bytes;
            rebuild = 1;
        } else {
            pending = 1;
        }
    }
    first_actor ^= 1;

    if (rebuild) {
        debug_objects = object_count;
        if (!object_count) {
            memset(&oamMemory[512], 0, 32);
        }
        draw_effects();
        draw_actor(&actors[0], 0);
        draw_actor(&actors[1], 1);
        draw_shadows();
        for (i = object_count; i < last_objects; i++) {
            oamMemory[i * 4 + 1] = 240;
        }
        last_objects = object_count;
        object_count = 0;
    }
    WaitForVBlank();

    if (banner_pending) {
        dmaCopyVram((u8 *)banner->tiles, TEXT_GFX + INTERFACE_TILES * 16, banner_bytes);
        dmaCopyCGram((u8 *)banner->palette, 5 * 16, 32);
        budget += TEXT_ROWS * 64;
        banner_pending = 0;
    }
    for (page = 0; page < 2; page++) {
        actor = &actors[page];
        if (actor->next && actor->next->bytes) {
            dmaCopyVram((u8 *)actor->next->tiles, OBJ_GFX + page * OBJ_PAGE, actor->next->bytes);
            dmaCopyCGram((u8 *)actor->definition->palette, 128 + page * 16, 32);
        }
    }
    bgSetScroll(0, scroll_x, 0);
    /* Leave room for OAM and NMI overhead even when both pose DMAs run. */
    if (budget < 128) {
        budget = 128;
    }
    for (i = 0; i < TEXT_ROWS && budget >= 64; i++) {
        if (dirty[i]) {
            dmaCopyVram((u8 *)overlay[i], TEXT_MAP + i * TEXT_COLS, 64);
            dirty[i] = 0;
            budget -= 64;
        }
    }
    audio_process();
}
