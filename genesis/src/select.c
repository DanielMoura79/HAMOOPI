#include <genesis.h>

#include "select.h"
#include "select_mini.h"

/* SETUP.ini order. Desktop starts P1 on the first and P2 on the last. */
#define ROSTER 3
/* Desktop waits until timermenus reaches 15 before the cursors move. */
#define SELECT_READY 15
/* Both locks hold this long so the choice mark stays on screen. */
#define SELECT_HOLD 30

static const char *const roster_name[ROSTER] = {
    "Char Template!",
    "Ryu",
    "RyuSSF2T",
};
/* Halved from draw_sprite(mini, 64 + 64 * slot, 400). The 32x32 face becomes 16x16. */
static const s16 slot_x[ROSTER] = { 32, 64, 96 };
#define SLOT_Y 200
#define MARK_P1_ROW 22
#define MARK_P2_ROW 23
#define NAME_P1_ROW 4
#define NAME_P2_ROW 6

static const SpriteDefinition *const roster_art[ROSTER] = {
    &select_mini1, &select_mini2, &select_mini3
};
/* SETUP.ini order. Desktop starts on bg1 and does not wrap. */
#define STAGE_COUNT 3
static const char *const stage_name[STAGE_COUNT] = {
    "Background1",
    "Background2",
    "GuileHD",
};
static const u16 roster_pal[ROSTER] = { PAL1, PAL2, PAL3 };

static u16 confirm_buttons(u16 joy) {
    return joy & (BUTTON_A | BUTTON_B | BUTTON_C | BUTTON_X | BUTTON_Y | BUTTON_Z | BUTTON_START);
}

static void copy_name(char *dst, const char *src) {
    u16 i = 0;
    while (src[i] != 0 && i < 15) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static void draw_mark(u16 row, u16 slot, const char *label) {
    u16 i;
    for (i = 0; i < ROSTER; i++) {
        VDP_clearText((u16)(4 + 4 * i), row, 2);
    }
    VDP_drawText(label, (u16)(4 + 4 * slot), row);
}

static void draw_side(u16 row, u16 slot, u16 locked) {
    char line[28];
    u16 i = 0;
    const char *name = roster_name[slot];
    const char *prefix = locked ? "OK " : "   ";
    line[0] = prefix[0];
    line[1] = prefix[1];
    line[2] = prefix[2];
    while (name[i] != 0 && i < 20) {
        line[3 + i] = name[i];
        i++;
    }
    line[3 + i] = 0;
    VDP_clearText(2, row, 24);
    VDP_drawText(line, 2, row);
}

static void draw_stages(u16 slot) {
    u16 i;
    VDP_clearText(0, 1, 40);
    VDP_drawText("Escolha o Cenario", 11, 1);
    for (i = 0; i < STAGE_COUNT; i++) {
        char line[20];
        u16 n = 0;
        const char *name = stage_name[i];
        line[0] = i == slot ? '>' : ' ';
        line[1] = ' ';
        while (name[n] != 0 && n < 16) {
            line[2 + n] = name[n];
            n++;
        }
        line[2 + n] = 0;
        VDP_clearText(2, (u16)(10 + 2 * i), 20);
        VDP_drawText(line, 2, (u16)(10 + 2 * i));
    }
}

void select_run(char *name_a, char *name_b, u16 *picked_a, u16 *picked_b, u16 *stage) {
    Sprite *face[ROSTER];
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
    VDP_setBackgroundColor(0);
    Z80_loadDriver(Z80_DRIVER_PCM4, TRUE);
    SPR_initEx(64);
    VDP_drawText("Escolha seu Personagem", 9, 1);
    for (i = 0; i < ROSTER; i++) {
        PAL_setPalette(roster_pal[i], roster_art[i]->palette->data, CPU);
        face[i] = SPR_addSprite(roster_art[i], slot_x[i], SLOT_Y,
                                TILE_ATTR(roster_pal[i], FALSE, FALSE, FALSE));
        if (face[i] == NULL) {
            continue;
        }
    }
    draw_mark(MARK_P1_ROW, slot_a, "P1");
    draw_mark(MARK_P2_ROW, slot_b, "P2");
    draw_side(NAME_P1_ROW, slot_a, 0);
    draw_side(NAME_P2_ROW, slot_b, 0);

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
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if (!lock_a && (edge_a & BUTTON_LEFT)) {
                slot_a = slot_a == 0 ? (u16)(ROSTER - 1) : (u16)(slot_a - 1);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if (!lock_b && (edge_b & BUTTON_RIGHT)) {
                slot_b = (u16)((slot_b + 1) % ROSTER);
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH2, FALSE);
            }
            if (!lock_b && (edge_b & BUTTON_LEFT)) {
                slot_b = slot_b == 0 ? (u16)(ROSTER - 1) : (u16)(slot_b - 1);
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
            draw_mark(MARK_P1_ROW, slot_a, lock_a ? "OK" : "P1");
            draw_mark(MARK_P2_ROW, slot_b, lock_b ? "OK" : "P2");
            draw_side(NAME_P1_ROW, slot_a, lock_a);
            draw_side(NAME_P2_ROW, slot_b, lock_b);
        } else if (!stage_on) {
            hold++;
            if (hold >= SELECT_HOLD) {
                stage_on = 1;
                prev_stage = (u16)(joy_a | joy_b);
                draw_stages(stage_slot);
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
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if ((edge & BUTTON_LEFT) && stage_slot > 0) {
                stage_slot--;
                SND_PCM4_startPlay(cursor, sizeof(cursor), SOUND_PCM_CH1, FALSE);
            }
            if (confirm_buttons(edge)) {
                stage_lock = 1;
                SND_PCM4_startPlay(choice, sizeof(choice), SOUND_PCM_CH1, FALSE);
            }
            draw_stages(stage_slot);
        } else {
            stage_hold++;
            if (stage_hold >= SELECT_HOLD) {
                break;
            }
        }
        SPR_update();
        SYS_doVBlankProcess();
    }

    copy_name(name_a, roster_name[slot_a]);
    copy_name(name_b, roster_name[slot_b]);
    *picked_a = slot_a;
    *picked_b = slot_b;
    *stage = stage_slot;
    SPR_end();
}
