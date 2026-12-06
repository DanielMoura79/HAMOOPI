#include "../../src/backend/genesis/platform_genesis.h"
#include "../../src/backend/genesis/fight_audio.h"

#include "select.h"
#include "select_mini.h"
#include "../../src/core/combat/selection.h"
#include "../../src/game_data/combat/rom_roster.h"
#include "../../src/presentation/match_options.h"

#define VERSUS_FADE 57

/* Desktop uses eight 64x64 slots starting at (64, 400). */
#define SLOT_COUNT 8
#define SLOT_X 32
#define SLOT_STEP 32
#define SLOT_ROW 23
#define SLOT_Y (SLOT_ROW * 8)
#define NAME_ROW 22
#define SELECT_SPRITE_TILES 96

#define FIGHTER_MINI(name, kind, mini, portrait, hud) &mini,
static const SpriteDefinition *const roster_mini[] = { CATALOG_FIGHTERS(FIGHTER_MINI) };
#undef FIGHTER_MINI
#define FIGHTER_PORTRAIT(name, kind, mini, portrait, hud) &portrait,
static const SpriteDefinition *const roster_portrait[] = { CATALOG_FIGHTERS(FIGHTER_PORTRAIT) };
#undef FIGHTER_PORTRAIT
static const u16 roster_pal[] = { PAL1, PAL2, PAL3 };

#define STAGE_MAP(name, art, x, y, snes_x, snes_y) {x, y},
static const s16 stage_map[][2] = { CATALOG_STAGES(STAGE_MAP) };
#undef STAGE_MAP

typedef struct {
    Sprite *portrait;
    Sprite *cursor;
    Sprite *mark;
} PlayerArt;

static u8 select_input(u16 joy) {
    return (joy & BUTTON_LEFT ? SELECT_LEFT : 0) |
           (joy & BUTTON_RIGHT ? SELECT_RIGHT : 0) |
           (joy & BUTTON_DOWN ? SELECT_CANCEL : 0) |
           (joy & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_START) ?
            SELECT_CONFIRM : 0);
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
    const char *name = console_fighter_names[slot];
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

static void show_options(MatchSettings *settings) {
    MatchSettings draft = *settings;
    MatchSetting field = SETTING_ROUNDS;
    u16 previous = platform_genesis_pad(JOY_1);
    u16 pressed = 0;
    char line[MATCH_OPTION_LINE_SIZE];
    u8 bytes[MATCH_SETTINGS_SAVE_SIZE];

    platform_genesis_begin_scene(FALSE, FALSE);
    draw_centered("MATCH SETTINGS", 3);
    draw_centered("START: SAVE   B: CANCEL", 23);
    do {
        if (pressed & (BUTTON_UP | BUTTON_DOWN)) {
            field = match_option_move(field, pressed & BUTTON_UP ? -1 : 1);
        }
        if (pressed & (BUTTON_LEFT | BUTTON_RIGHT)) {
            match_settings_adjust(&draft, field, pressed & BUTTON_LEFT ? -1 : 1);
        }
        for (u16 i = 0; i < MATCH_SETTING_COUNT; i++) {
            match_option_line(&draft, i, i == field, line);
            draw_centered(line, 6 + i * 2);
        }
        do {
            platform_genesis_idle();
            u16 pad = platform_genesis_pad(JOY_1);
            pressed = pad & ~previous;
            previous = pad;
        } while (!pressed);
    } while (!(pressed & (BUTTON_START | BUTTON_B)));

    if (pressed & BUTTON_START) {
        match_settings_encode(&draft, bytes);
        platform_genesis_save_sram(bytes, sizeof(bytes));
        *settings = draft;
    }
    while (platform_genesis_pad(JOY_1) & (BUTTON_START | BUTTON_B)) {
        platform_genesis_idle();
    }
}

static void draw_stage(Sprite *marker, u16 slot) {
    VDP_clearText(0, 26, 40);
    draw_centered(console_stage_names[slot], 26);
    SPR_setPosition(marker, stage_map[slot][0] - 8, stage_map[slot][1] - 8);
}

static void show_versus(u16 slot_a, u16 slot_b) {
    const SpriteDefinition *left = roster_portrait[slot_a];
    const SpriteDefinition *right = roster_portrait[slot_b];
    u16 emblem_tile = TILE_USER_INDEX + versus_backdrop.tileset->numTile;

    platform_genesis_begin_scene(TRUE, TRUE);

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
    VDP_drawText(console_fighter_names[slot_a], (20 - strlen(console_fighter_names[slot_a])) / 2, 25);
    VDP_drawText(console_fighter_names[slot_b], (60 - strlen(console_fighter_names[slot_b])) / 2, 25);
    platform_genesis_end_setup();
    platform_genesis_show();

    u16 start = (platform_genesis_pad(JOY_1) | platform_genesis_pad(JOY_2)) & BUTTON_START;
    for (u16 frame = 0; frame < SELECT_VERSUS_TICKS - VERSUS_FADE; frame++) {
        platform_genesis_idle();
        u16 next_start = (platform_genesis_pad(JOY_1) | platform_genesis_pad(JOY_2)) & BUTTON_START;
        if (frame >= SELECT_READY_TICKS && next_start && !start) {
            break;
        }
        start = next_start;
    }
    PAL_fadeOutAll(VERSUS_FADE, FALSE);
    SPR_end();
}

bool select_run(char *name_a, char *name_b, u16 *picked_a, u16 *picked_b, u16 *stage, MatchSettings *settings) {
    PlayerArt p1;
    PlayerArt p2;
    Sprite *mini[CONSOLE_FIGHTER_COUNT];
    Sprite *marker;
    u16 portrait_tiles = 0;
    u16 blink = 0;
    Selection selection;
    u16 i;
    selection_start(&selection, CONSOLE_FIGHTER_COUNT, CONSOLE_STAGE_COUNT);

    platform_genesis_begin_scene(FALSE, FALSE);
    platform_genesis_audio_init();

    u16 slot_tile = TILE_USER_INDEX + select_backdrop.tileset->numTile;
    u16 banner_tile = slot_tile + select_slot.tileset->numTile;
    u16 portrait_tile = banner_tile + select_stage_banner.tileset->numTile;
    for (i = 0; i < CONSOLE_FIGHTER_COUNT; i++) {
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
    for (i = 0; i < CONSOLE_FIGHTER_COUNT; i++) {
        PAL_setPalette(roster_pal[i], roster_portrait[i]->palette->data, CPU);
        mini[i] = SPR_addSprite(roster_mini[i], slot_x(i), SLOT_Y,
                                TILE_ATTR(roster_pal[i], TRUE, FALSE, FALSE));
    }
    marker = SPR_addSprite(&select_map_marker, 0, 0, TILE_ATTR(PAL0, TRUE, FALSE, FALSE));
    SPR_setVisibility(marker, HIDDEN);

    /* Keep one fixed VRAM block per player across portrait changes. */
    p1.portrait = SPR_addSpriteEx(roster_portrait[selection.fighters[0]], 2, 65,
        TILE_ATTR_FULL(roster_pal[selection.fighters[0]], FALSE, FALSE, FALSE, portrait_tile),
        SPR_FLAG_AUTO_TILE_UPLOAD);
    p2.portrait = SPR_addSpriteEx(roster_portrait[selection.fighters[1]], 189, 65,
        TILE_ATTR_FULL(roster_pal[selection.fighters[1]], FALSE, FALSE, TRUE, portrait_tile + portrait_tiles),
        SPR_FLAG_AUTO_TILE_UPLOAD);
    draw_centered("Escolha seu Personagem", 0);
    draw_centered("P1 UP+START: MATCH SETTINGS", 27);
    draw_player(&p1, selection.fighters[0], FALSE);
    draw_player(&p2, selection.fighters[1], TRUE);

    u16 previous_a = platform_genesis_pad(JOY_1);
    while (TRUE) {
        u16 joy_a = platform_genesis_pad(JOY_1);
        u16 joy_b = platform_genesis_pad(JOY_2);
        SelectionPhase previous = selection.phase;
        if (previous == SELECT_FIGHTERS && !selection.locked[0] && !selection.locked[1] &&
            (joy_a & (BUTTON_UP | BUTTON_START)) == (BUTTON_UP | BUTTON_START) &&
            !(previous_a & BUTTON_START)) {
            SPR_end();
            show_options(settings);
            return FALSE;
        }
        previous_a = joy_a;
        u8 events = selection_step(&selection, select_input(joy_a), select_input(joy_b));
        if (selection.phase == SELECT_COMPLETE) {
            break;
        }
        if (events & SELECT_P1_MOVED) {
            draw_player(&p1, selection.fighters[0], FALSE);
            fight_play_sound(SOUND_CUE_CURSOR, SOUND_PCM_CH1);
        }
        if (events & SELECT_P2_MOVED) {
            draw_player(&p2, selection.fighters[1], TRUE);
            fight_play_sound(SOUND_CUE_CURSOR, SOUND_PCM_CH2);
        }
        if (events & SELECT_P1_LOCKED) {
            fight_play_sound(SOUND_CUE_CHOICE, SOUND_PCM_CH1);
        }
        if (events & SELECT_P2_LOCKED) {
            fight_play_sound(SOUND_CUE_CHOICE, SOUND_PCM_CH2);
        }
        if (selection.phase == SELECT_STAGE && previous != SELECT_STAGE) {
            VDP_clearText(0, 0, 40);
            VDP_clearText(0, 27, 40);
            VDP_clearTileMapRect(BG_A, SLOT_X / 8, SLOT_ROW, SLOT_COUNT * SLOT_STEP / 8, 4);
            for (i = 0; i < CONSOLE_FIGHTER_COUNT; i++) {
                SPR_setVisibility(mini[i], HIDDEN);
            }
            VDP_drawImageEx(BG_B, &select_stage_banner, banner_tile, 1, SLOT_ROW, FALSE, FALSE);
            draw_centered("Escolha o Cenario", 24);
            draw_stage(marker, selection.stage);
        }
        if (events & SELECT_STAGE_MOVED) {
            draw_stage(marker, selection.stage);
            fight_play_sound(SOUND_CUE_CURSOR, SOUND_PCM_CH1);
        }
        if (events & SELECT_STAGE_CONFIRMED) {
            fight_play_sound(SOUND_CUE_CHOICE, SOUND_PCM_CH1);
        }
        SPR_setVisibility(p1.cursor, !selection.locked[0] && blink < 3 ? VISIBLE : HIDDEN);
        SPR_setVisibility(p2.cursor, !selection.locked[1] && blink >= 3 ? VISIBLE : HIDDEN);
        SPR_setVisibility(p1.mark, !selection.locked[0] ? VISIBLE : HIDDEN);
        SPR_setVisibility(p2.mark, !selection.locked[1] ? VISIBLE : HIDDEN);
        SPR_setVisibility(marker, selection.phase == SELECT_STAGE_LOCKED ||
                          (selection.phase == SELECT_STAGE && blink < 3) ? VISIBLE : HIDDEN);
        blink = (blink + 1) % 6;
        platform_genesis_present();
    }

    copy_name(name_a, console_fighter_names[selection.fighters[0]]);
    copy_name(name_b, console_fighter_names[selection.fighters[1]]);
    *picked_a = selection.fighters[0];
    *picked_b = selection.fighters[1];
    *stage = selection.stage;
    SPR_end();
    show_versus(*picked_a, *picked_b);
    return TRUE;
}
