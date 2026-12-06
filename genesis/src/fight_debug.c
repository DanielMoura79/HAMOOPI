#include "../../src/backend/genesis/platform_genesis.h"
#include "fight_debug.h"
#include "../../src/core/combat/hit.h"
#include "input.h"
#include <libres.h>

enum {
    DEBUG_OFF,
    DEBUG_STATUS,
    DEBUG_BOXES,
    DEBUG_INPUTS,
    DEBUG_FRAMES,
    DEBUG_PAGES
};

#define DEBUG_CHORD (BUTTON_START | BUTTON_DOWN)
#define TEXT_COLS 40
#define CORNERS 4
#define PLAYERS 2

static u16 page;
static bool chord_down;
static u16 corner_tile;
static Sprite *corners[PLAYERS][FIGHT_BOX_COUNT][CORNERS];
static const u16 panel_rows[] = {7, 9, 11};
static char panel_text[3][TEXT_COLS + 1];
static u32 sample_start;
static u16 video_hz;
static u16 draws;
static u16 steps;
static u16 fps;
static u16 sim_fps;
static u16 cpu;
static u16 vram;
static u16 text_delay;
static u16 text_row;

static void set_panel_font(bool enabled) {
    if (!enabled) {
        VDP_loadFont(&font_default, CPU);
        return;
    }
    TileSet *font = unpackTileSet(&font_default, NULL);
    if (!font) {
        return;
    }
    /* Keep the blank glyph transparent so the fight's text clears still work. */
    for (u16 i = 8; i < font->numTile * 8; i++) {
        u32 row = font->tiles[i];
        font->tiles[i] = 0xEEEEEEEEUL | ((row | (row >> 1) | (row >> 2) | (row >> 3)) & 0x11111111UL);
    }
    VDP_loadFont(font, CPU);
    MEM_free(font);
}

static void release_box(Sprite **sprites) {
    for (u16 i = 0; i < CORNERS; i++) {
        if (sprites[i]) {
            SPR_releaseSprite(sprites[i]);
            sprites[i] = NULL;
        }
    }
}

static void release_corners(void) {
    for (u16 player = 0; player < PLAYERS; player++) {
        for (u16 box = 0; box < FIGHT_BOX_COUNT; box++) {
            release_box(corners[player][box]);
        }
    }
}

void fight_debug_init(u16 first_tile) {
    corner_tile = first_tile;
    video_hz = platform_genesis_video_hz();
    for (u16 i = 0; i < FIGHT_DEBUG_TILES; i++) {
        VDP_loadTileSet(debug_corner.animations[0]->frames[i]->tileset, first_tile + i, CPU);
    }
}

u16 fight_debug_pad(u16 joy) {
    return (joy & DEBUG_CHORD) == DEBUG_CHORD ? joy & ~DEBUG_CHORD : joy;
}

void fight_debug_poll(u16 joy1, u16 joy2) {
    bool held = (joy1 & DEBUG_CHORD) == DEBUG_CHORD || (joy2 & DEBUG_CHORD) == DEBUG_CHORD;
    bool pressed = held && !chord_down;
    chord_down = held;
    if (!pressed) {
        return;
    }

    if (page == DEBUG_BOXES) {
        release_corners();
    }
    if (page == DEBUG_OFF) {
        set_panel_font(TRUE);
        sample_start = platform_genesis_ticks();
        draws = steps = fps = sim_fps = cpu = vram = 0;
    }
    page = (page + 1) % DEBUG_PAGES;
    if (page == DEBUG_OFF) {
        set_panel_font(FALSE);
    }
    text_delay = text_row = 0;
    for (u16 i = 0; i < sizeof panel_rows / sizeof panel_rows[0]; i++) {
        VDP_clearText(0, panel_rows[i], TEXT_COLS);
        panel_text[i][0] = '\0';
    }
}

void fight_debug_presented(bool stepped) {
    if (page == DEBUG_OFF) {
        return;
    }

    draws++;
    steps += stepped;
    u32 now = platform_genesis_ticks();
    u32 elapsed = now - sample_start;
    if (elapsed >= video_hz / 2) {
        fps = (draws * (u32)video_hz + elapsed / 2) / elapsed;
        sim_fps = (steps * (u32)video_hz + elapsed / 2) / elapsed;
        cpu = platform_genesis_cpu_load();
        vram = SPR_getFreeVRAM();
        sample_start = now;
        draws = steps = 0;
    }
}

static void show_line(u16 row, const char *text) {
    if (!strcmp(text, panel_text[row])) {
        return;
    }
    u16 width = strlen(text);
    u16 previous = strlen(panel_text[row]);
    VDP_drawText(text, 0, panel_rows[row]);
    if (previous > width) {
        VDP_clearText(width, panel_rows[row], previous - width);
    }
    strcpy(panel_text[row], text);
}

static void draw_boxes(const Fighter *fighter, u16 player) {
    s16 camera = fighter_camera();

    for (u16 kind = 0; kind < FIGHT_BOX_COUNT; kind++) {
        Sprite **sprites = corners[player][kind];
        ChBox box;
        bool visible = hit_world_box(fighter, kind, &box);
        if (visible) {
            box.x1 -= camera;
            box.x2 -= camera;
            visible = box.x1 < SCREEN_W && box.x2 >= 0 && box.y1 < 224 && box.y2 >= 0 &&
                      box.x1 < box.x2 && box.y1 < box.y2;
        }
        if (!visible) {
            release_box(sprites);
            continue;
        }
        if (box.x1 < 0) { box.x1 = 0; }
        if (box.x2 >= SCREEN_W) { box.x2 = SCREEN_W - 1; }
        if (box.y1 < 0) { box.y1 = 0; }
        if (box.y2 >= 224) { box.y2 = 223; }
        for (u16 i = 0; i < CORNERS; i++) {
            s16 x = (i & 1) && box.x2 - box.x1 >= 7 ? box.x2 - 7 : box.x1;
            s16 y = (i & 2) && box.y2 - box.y1 >= 7 ? box.y2 - 7 : box.y1;
            if (sprites[i]) {
                SPR_setPosition(sprites[i], x, y);
            } else {
                sprites[i] = SPR_addSpriteEx(&debug_corner, x, y,
                    TILE_ATTR_FULL(PAL0, TRUE, i >= 2, i & 1, corner_tile + kind),
                    SPR_FLAG_INSERT_HEAD);
            }
        }
    }
}

static void player_status(char *line, const Fighter *fighter, u16 player) {
    sprintf(line, "P%u S%u F%u PAUSE%u X%i Y%i",
        player, fighter->state, fighter->frame + 1, fighter->hitpause,
        fighter->x, fighter->y_tenth / 10);
}

static void player_inputs(char *line, const Fighter *fighter, u16 player) {
    static const char buttons[] = "-ABCXYZ";
    line[0] = 'P';
    line[1] = '0' + player;
    line += 2;
    for (u16 i = 1; i <= 8; i++) {
        *line++ = ' ';
        *line++ = fighter->dir_slot[i] ? '0' + fighter->dir_slot[i] : '-';
        *line++ = buttons[fighter->bt_slot[i]];
    }
    *line = '\0';
}

static void player_frames(char *line, const Fighter *fighter, u16 player) {
    u16 startup = 0;
    u16 active = 0;
    u16 recovery = 0;
    for (u16 i = 0; i < fighter->move->frames; i++) {
        u16 duration = fighter_frame_duration(fighter, i);
        if (duration == 255) {
            break;
        }
        const FightBox *pose = fighter_box(fighter, fighter->state, (u8)i);
        if (pose && pose->hit_on) {
            active += duration;
            recovery = 0;
        } else if (active) {
            recovery += duration;
        } else {
            startup += duration;
        }
    }
    if (active) {
        sprintf(line, "P%u S%u F%u  %u / %u / %u", player, fighter->state,
            fighter->frame + 1, startup, active, recovery);
    } else {
        sprintf(line, "P%u S%u F%u  -- / -- / --", player, fighter->state, fighter->frame + 1);
    }
}

void fight_debug_draw(const Fighter *p1, const Fighter *p2) {
    if (page == DEBUG_OFF) {
        return;
    }
    if (page == DEBUG_BOXES) {
        show_line(0, "BLUE HURT  RED HIT  GOLD PROJECTILE");
        draw_boxes(p1, 0);
        draw_boxes(p2, 1);
        return;
    }
    if (text_delay) {
        text_delay--;
        return;
    }
    /* Format one line at a time so the monitor leaves time for the fight loop. */
    text_delay = 2;
    u16 row = text_row;
    text_row = (text_row + 1) % 3;
    const Fighter *fighter = row == 1 ? p1 : p2;
    char line[TEXT_COLS + 1];
    switch (page) {
    case DEBUG_STATUS:
        if (row == 0) {
            sprintf(line, "FPS:%u SIM:%u CPU:%u VRAM:%uT", fps, sim_fps, cpu, vram);
        } else {
            player_status(line, fighter, row);
        }
        break;
    case DEBUG_INPUTS:
        if (row == 0) {
            strcpy(line, "INPUT HISTORY  NEWEST FIRST");
        } else {
            player_inputs(line, fighter, row);
        }
        break;
    case DEBUG_FRAMES:
        if (row == 0) {
            strcpy(line, "FRAME DATA  START / ACTIVE / RECOVER");
        } else {
            player_frames(line, fighter, row);
        }
        break;
    default:
        return;
    }
    show_line(row, line);
}
