#include <genesis.h>

#include "ryu.h"
#include "ryu_100.h"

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
    u16 frame = 0;
    u16 timer = 0;
    const s16 sprite_x = 160 - RYU_100_ANCHOR_X;
    const s16 sprite_y = 168 - RYU_100_ANCHOR_Y;

    (void)hard;

    SYS_disableInts();
    VDP_init();
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    SPR_init();
    PAL_setPalette(PAL2, ryu_idle.palette->data, DMA);
    ryu = SPR_addSprite(&ryu_idle, sprite_x, sprite_y, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));
    SPR_setAnim(ryu, 0);
    SPR_setFrame(ryu, 0);
    SYS_enableInts();

    VDP_drawText("RYU IDLE", 15, 2);

    while (TRUE) {
        draw_pad("P1", JOY_readJoypad(JOY_1), 24);
        draw_pad("P2", JOY_readJoypad(JOY_2), 26);
        timer++;
        if (timer >= ryu_100_time[frame]) {
            timer = 0;
            frame++;
            if (frame >= RYU_100_FRAMES) {
                frame = 0;
            }
            SPR_setFrame(ryu, frame);
        }
        SPR_update();
        SYS_doVBlankProcess();
    }

    return 0;
}
