#include <genesis.h>

#include "fighter.h"
#include "hit.h"
#include "ryu_moves.h"

static char mark(u16 joy, u16 button) {
    return (joy & button) ? '*' : '-';
}

static void draw_pad(const char *name, u16 joy, u16 row) {
    char line[40];

    sprintf(line, "%s U%c D%c L%c R%c A%c B%c C%c S%c",
            name,
            mark(joy, BUTTON_UP),
            mark(joy, BUTTON_DOWN),
            mark(joy, BUTTON_LEFT),
            mark(joy, BUTTON_RIGHT),
            mark(joy, BUTTON_A),
            mark(joy, BUTTON_B),
            mark(joy, BUTTON_C),
            mark(joy, BUTTON_START));
    VDP_drawText(line, 2, row);
}

static void draw_energy(const char *name, s16 energy, u16 column) {
    char line[16];

    sprintf(line, "%s %4d", name, energy);
    VDP_drawText(line, column, 2);
}

int main(bool hard) {
    Fighter p1;
    Fighter p2;
    Sprite *s1;
    Sprite *s2;
    const RyuMove *idle = &ryu_moves[0];
    u16 joy1;
    u16 joy2;

    (void)hard;

    SYS_disableInts();
    VDP_init();
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    SPR_init();
    PAL_setPalette(PAL2, idle->sprite->palette->data, DMA);
    s1 = SPR_addSprite(idle->sprite, 0, 0, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    s2 = SPR_addSprite(idle->sprite, 0, 0, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    fighter_init(&p1, s1, 80, 1);
    fighter_init(&p2, s2, 240, -1);
    SYS_enableInts();

    while (TRUE) {
        joy1 = JOY_readJoypad(JOY_1);
        joy2 = JOY_readJoypad(JOY_2);
        hit_resolve(&p1, &p2);
        if (hit_ko()) {
            joy1 = 0;
            joy2 = 0;
        }
        fighter_update(&p1, joy1);
        fighter_update(&p2, joy2);
        draw_energy("P1", p1.energy, 2);
        draw_energy("P2", p2.energy, 24);
        if (hit_ko() && hit_winner() == 1) {
            VDP_drawText("P1 KO", 15, 4);
        }
        if (hit_ko() && hit_winner() == 2) {
            VDP_drawText("P2 KO", 15, 4);
        }
        if (hit_ko() && hit_winner() == 0) {
            VDP_drawText("DRAW", 16, 4);
        }
        if (hit_perfect()) {
            VDP_drawText("PERFECT", 16, 6);
        }
        draw_pad("P1", JOY_readJoypad(JOY_1), 24);
        draw_pad("P2", JOY_readJoypad(JOY_2), 26);
        SPR_update();
        SYS_doVBlankProcess();
    }

    return 0;
}
