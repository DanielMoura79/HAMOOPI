#include <genesis.h>

#include "fighter.h"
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

int main(bool hard) {
    Sprite *ryu;
    char line[16];
    const RyuMove *idle = &ryu_moves[0];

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
    ryu = SPR_addSprite(idle->sprite,
                        160 - (s16)idle->anchor_x,
                        168 - (s16)idle->anchor_y,
                        TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    fighter_init(ryu);
    SYS_enableInts();

    while (TRUE) {
        u16 joy = JOY_readJoypad(JOY_1);
        fighter_update(joy);
        sprintf(line, "P1 %03d", fighter_state());
        VDP_drawText(line, 2, 2);
        draw_pad("P1", joy, 24);
        draw_pad("P2", JOY_readJoypad(JOY_2), 26);
        SPR_update();
        SYS_doVBlankProcess();
    }

    return 0;
}
