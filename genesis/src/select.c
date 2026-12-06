#include <genesis.h>

#include "select.h"
#include "select_mini.h"

/* SETUP.ini order. Desktop starts P1 on the first and P2 on the last. */
#define ROSTER 3
/* Desktop waits until timermenus reaches 15 before the cursors move. */
#define SELECT_READY 15
/* Both locks hold this long so the choice mark stays on screen. */
#define SELECT_HOLD 30
/* Desktop holds the matchup for 350 frames, or until a fresh Start press. */
#define VERSUS_FRAMES 350
#define VERSUS_FADE 57

static const char *const roster_name[ROSTER] = {
    "Char Template!",
    "Ryu",
    "RyuSSF2T",
};
/* Desktop uses eight 64x64 slots starting at (64, 400). */
#define SLOT_COUNT 8
#define SLOT_X 32
#define SLOT_STEP 32
#define SLOT_ROW 23
#define SLOT_Y (SLOT_ROW * 8)
#define NAME_ROW 22
#define SELECT_SPRITE_TILES 96

static const SpriteDefinition *const roster_mini[ROSTER] = {
    &select_mini1, &select_mini2, &select_mini3
};
static const SpriteDefinition *const roster_portrait[ROSTER] = {
    &select_portrait1, &select_portrait2, &select_portrait3
};
static const u16 roster_pal[ROSTER] = { PAL1, PAL2, PAL3 };

/* SETUP.ini order. Marker centers are the desktop map coordinates at 320x224. */
#define STAGE_COUNT 3
static const char *const stage_name[STAGE_COUNT] = {
    "Background1", "Background2", "GuileHD"
};
static const s16 stage_x[STAGE_COUNT] = { 127, 237, 107 };
static const s16 stage_y[STAGE_COUNT] = { 57, 29, 32 };

typedef struct {
    Sprite *portrait;
    Sprite *cursor;
    Sprite *mark;
} PlayerArt;

static u16 confirm_buttons(u16 joy) {
    return joy & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_START);
}

static void copy_name(char *dst, const char *src) {
    u16 i = 0;
    while (i < 15 && src[i] != 0) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static s16 slot_x(u16 slot) {
    return SLOT_X + SLOT_STEP * slot;
}

static void draw_player(const PlayerArt *art, u16 slot, bool right) {
    const char *name = roster_name[slot];
    u16 col = right ? 39 - strlen(name) : 1;
    SPR_setDefinition(art->portrait, roster_portrait[slot]);
    SPR_setPalette(art->portrait, roster_pal[slot]);
    SPR_setPosition(art->cursor, slot_x(slot), SLOT_Y);
    SPR_setPosition(art->mark, slot_x(slot) + (right ? 16 : 0), SLOT_Y + (right ? 26 : 0));
    VDP_clearText(right ? 21 : 1, NAME_ROW, 18);
    VDP_drawText(name, col, NAME_ROW);
}

static void draw_centered(const char *label, u16 row) {
    VDP_drawText(label, (40 - strlen(label)) / 2, row);
}

static void draw_stage(Sprite *marker, u16 slot) {
    VDP_clearText(0, 26, 40);
    draw_centered(stage_name[slot], 26);
    SPR_setPosition(marker, stage_x[slot] - 8, stage_y[slot] - 8);
}

static void show_versus(u16 slot_a, u16 slot_b) {
    const SpriteDefinition *left = roster_portrait[slot_a];
    const SpriteDefinition *right = roster_portrait[slot_b];
    u16 emblem_tile = TILE_USER_INDEX + versus_backdrop.tileset->numTile;

    SYS_disableInts();
    VDP_init();
    VDP_setEnable(FALSE);
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(TRUE);
    VDP_setBackgroundColor(0);

    SPR_initEx(left->maxNumTile + right->maxNumTile);
    if (emblem_tile + versus_emblem.tileset->numTile > TILE_SPRITE_INDEX) {
        SYS_die("Versus art exceeds VRAM");
    }
    VDP_drawImageEx(BG_B, &versus_backdrop,
                    TILE_ATTR_FULL(PAL1, FALSE, FALSE, FALSE, TILE_USER_INDEX), 0, 0, FALSE, FALSE);
    VDP_drawImageEx(BG_A, &versus_emblem,
                    TILE_ATTR_FULL(PAL0, TRUE, FALSE, FALSE, emblem_tile), 12, 1, FALSE, FALSE);
    /* ResComp pads IMAGE palettes to 64 entries. Copy only the assigned bank. */
    PAL_setPalette(PAL1, versus_backdrop.palette->data, CPU);
    PAL_setPalette(PAL0, versus_emblem.palette->data, CPU);
    PAL_setPalette(PAL2, left->palette->data, CPU);
    PAL_setPalette(PAL3, right->palette->data, CPU);
    SPR_addSprite(left, 2, 65, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    SPR_addSprite(right, 189, 65, TILE_ATTR(PAL3, FALSE, FALSE, TRUE));

    /* The ROM starts at selection and has no match history yet. */
    VDP_drawText(roster_name[slot_a], (20 - strlen(roster_name[slot_a])) / 2, 25);
    VDP_drawText(roster_name[slot_b], (60 - strlen(roster_name[slot_b])) / 2, 25);
    SYS_enableInts();
    SPR_update();
    SYS_doVBlankProcess();
    SPR_update();
    SYS_doVBlankProcess();
    VDP_setEnable(TRUE);

    u16 start = (JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START;
    for (u16 frame = 0; frame < VERSUS_FRAMES - VERSUS_FADE; frame++) {
        SYS_doVBlankProcess();
        u16 next_start = (JOY_readJoypad(JOY_1) | JOY_readJoypad(JOY_2)) & BUTTON_START;
        if (frame >= SELECT_READY && next_start && !start) {
            break;
        }
        start = next_start;
    }
    PAL_fadeOutAll(VERSUS_FADE, FALSE);
    SPR_end();
}

void select_run(char *name_a, char *name_b, u16 *picked_a, u16 *picked_b, u16 *stage) {
    PlayerArt p1;
    PlayerArt p2;
    Sprite *mini[ROSTER];
    Sprite *marker;
    u16 portrait_tiles = 0;
    u16 blink = 0;
    u16 slot_a = 0;
    u16 slot_b = ROSTER - 1;
    u16 lock_a = 0;
    u16 lock_b = 0;
    u16 prev_a = 0;
    u16 prev_b = 0;
    u16 ready = 0;
    u16 hold = 0;
    u16 stage_slot = 0;
    u16 stage_on = 0;
    u16 stage_ready = 0;
    u16 stage_lock = 0;
    u16 stage_hold = 0;
    u16 prev_stage = 0;
    u16 i;

    VDP_init();
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setPlaneSize(64, 32, TRUE);
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setTextPriority(TRUE);
    VDP_setBackgroundColor(0);
    Z80_loadDriver(Z80_DRIVER_PCM4, TRUE);

    u16 slot_tile = TILE_USER_INDEX + select_backdrop.tileset->numTile;
    u16 banner_tile = slot_tile + select_slot.tileset->numTile;
    u16 portrait_tile = banner_tile + select_stage_banner.tileset->numTile;
    for (i = 0; i < ROSTER; i++) {
        if (roster_portrait[i]->maxNumTile > portrait_tiles) {
            portrait_tiles = roster_portrait[i]->maxNumTile;
        }
    }
    SPR_initEx(SELECT_SPRITE_TILES);
    if (portrait_tile + 2 * portrait_tiles > TILE_SPRITE_INDEX) {
        SYS_die("Selection art exceeds VRAM");
    }
    VDP_drawImageEx(BG_B, &select_backdrop, TILE_USER_INDEX, 0, 0, TRUE, FALSE);
    VDP_loadTileSet(select_slot.tileset, slot_tile, CPU);
    for (i = 0; i < SLOT_COUNT; i++) {
        VDP_setTileMapEx(BG_A, select_slot.tilemap, slot_tile, slot_x(i) / 8, SLOT_ROW,
                         0, 0, select_slot.tilemap->w, select_slot.tilemap->h, CPU);
    }

    p1.mark = SPR_addSprite(&select_mark_a, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    p2.mark = SPR_addSprite(&select_mark_b, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    p1.cursor = SPR_addSprite(&select_cursor_a, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    p2.cursor = SPR_addSprite(&select_cursor_b, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    for (i = 0; i < ROSTER; i++) {
        PAL_setPalette(roster_pal[i], roster_portrait[i]->palette->data, CPU);
        mini[i] = SPR_addSprite(roster_mini[i], slot_x(i), SLOT_Y,
                                TILE_ATTR(roster_pal[i], TRUE, FALSE, FALSE));
    }
    marker = SPR_addSprite(&select_map_marker, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    SPR_setVisibility(marker, HIDDEN);

    /* Keep one fixed VRAM block per player across portrait changes. */
    p1.portrait = SPR_addSpriteEx(roster_portrait[slot_a], 2, 65,
        TILE_ATTR_FULL(roster_pal[slot_a], FALSE, FALSE, FALSE, portrait_tile),
        SPR_FLAG_AUTO_TILE_UPLOAD);
    p2.portrait = SPR_addSpriteEx(roster_portrait[slot_b], 189, 65,
        TILE_ATTR_FULL(roster_pal[slot_b], FALSE, FALSE, TRUE, portrait_tile + portrait_tiles),
        SPR_FLAG_AUTO_TILE_UPLOAD);
    draw_centered("Escolha seu Personagem", 0);
    draw_player(&p1, slot_a, FALSE);
    draw_player(&p2, slot_b, TRUE);

    while (TRUE) {
        u16 joy_a = JOY_readJoypad(JOY_1);
        u16 joy_b = JOY_readJoypad(JOY_2);
        /* One pad picks both. After P1 locks, that pad drives P2. Port 2 stays P2. */
        if (lock_a && !lock_b) {
            joy_b |= joy_a;
        }
        u16 edge_a = joy_a & (u16)~prev_a;
        u16 edge_b = joy_b & (u16)~prev_b;
        prev_a = joy_a;
        prev_b = joy_b;
        if (ready < SELECT_READY) {
            ready++;
        } else if (!lock_a || !lock_b) {
            if (!lock_a && (edge_a & BUTTON_RIGHT)) {
                slot_a = (u16)((slot_a + 1) % ROSTER);
                draw_player(&p1, slot_a, FALSE);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if (!lock_a && (edge_a & BUTTON_LEFT)) {
                slot_a = slot_a == 0 ? (u16)(ROSTER - 1) : (u16)(slot_a - 1);
                draw_player(&p1, slot_a, FALSE);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if (!lock_b && (edge_b & BUTTON_RIGHT)) {
                slot_b = (u16)((slot_b + 1) % ROSTER);
                draw_player(&p2, slot_b, TRUE);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH2, FALSE);
            }
            if (!lock_b && (edge_b & BUTTON_LEFT)) {
                slot_b = slot_b == 0 ? (u16)(ROSTER - 1) : (u16)(slot_b - 1);
                draw_player(&p2, slot_b, TRUE);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH2, FALSE);
            }
            if (!lock_a && confirm_buttons(edge_a)) {
                lock_a = 1;
                /* The button still held is not a P2 confirm. */
                prev_b |= joy_a;
                SND_PCM4_startPlay(choice, sizeof(choice), SOUND_PCM_CH1, FALSE);
            }
            if (!lock_b && confirm_buttons(edge_b)) {
                lock_b = 1;
                SND_PCM4_startPlay(choice, sizeof(choice), SOUND_PCM_CH2, FALSE);
            }
        } else if (!stage_on) {
            hold++;
            if (hold >= SELECT_HOLD) {
                stage_on = 1;
                prev_stage = (u16)(joy_a | joy_b);
                VDP_clearText(0, 0, 40);
                VDP_clearTileMapRect(BG_A, SLOT_X / 8, SLOT_ROW, SLOT_COUNT * SLOT_STEP / 8, 4);
                for (i = 0; i < ROSTER; i++) {
                    SPR_setVisibility(mini[i], HIDDEN);
                }
                VDP_drawImageEx(BG_B, &select_stage_banner, banner_tile, 1, SLOT_ROW, FALSE, FALSE);
                draw_centered("Escolha o Cenario", 24);
                draw_stage(marker, stage_slot);
            }
        } else if (stage_ready < SELECT_READY) {
            stage_ready++;
            prev_stage = (u16)(joy_a | joy_b);
        } else if (!stage_lock) {
            u16 joy = (u16)(joy_a | joy_b);
            u16 edge = joy & (u16)~prev_stage;
            prev_stage = joy;
            if ((edge & BUTTON_RIGHT) && stage_slot + 1 < STAGE_COUNT) {
                stage_slot++;
                draw_stage(marker, stage_slot);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if ((edge & BUTTON_LEFT) && stage_slot > 0) {
                stage_slot--;
                draw_stage(marker, stage_slot);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if (confirm_buttons(edge)) {
                stage_lock = 1;
                SND_PCM4_startPlay(choice, sizeof(choice), SOUND_PCM_CH1, FALSE);
            }
        } else {
            stage_hold++;
            if (stage_hold >= SELECT_HOLD) {
                break;
            }
        }
        SPR_setVisibility(p1.cursor, !lock_a && blink < 3 ? VISIBLE : HIDDEN);
        SPR_setVisibility(p2.cursor, !lock_b && blink >= 3 ? VISIBLE : HIDDEN);
        SPR_setVisibility(p1.mark, !lock_a ? VISIBLE : HIDDEN);
        SPR_setVisibility(p2.mark, !lock_b ? VISIBLE : HIDDEN);
        SPR_setVisibility(marker, stage_on && (stage_lock || blink < 3) ? VISIBLE : HIDDEN);
        blink = (blink + 1) % 6;

        SPR_update();
        SYS_doVBlankProcess();
    }

    copy_name(name_a, roster_name[slot_a]);
    copy_name(name_b, roster_name[slot_b]);
    *picked_a = slot_a;
    *picked_b = slot_b;
    *stage = stage_slot;
    SPR_end();
    show_versus(slot_a, slot_b);
}
