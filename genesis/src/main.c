#include <genesis.h>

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
    (void)hard;

    SYS_disableInts();
    VDP_init();
    VDP_setScreenWidth320();
    VDP_setScreenHeight224();
    VDP_setTextPlane(BG_A);
    VDP_setTextPalette(PAL0);
    VDP_setBackgroundColor(0);
    SYS_enableInts();

    VDP_drawText("HAMOOPI", 16, 8);
    VDP_drawText("GENESIS", 16, 10);

    while (TRUE) {
        draw_pad("P1", JOY_readJoypad(JOY_1), 14);
        draw_pad("P2", JOY_readJoypad(JOY_2), 16);
        SYS_doVBlankProcess();
    }

    return 0;
}
