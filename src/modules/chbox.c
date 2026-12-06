#include "collision.h"

/* A caixa só entra no teste se nenhum canto carrega a marca de ausência. */
int chbox_usable(const ChBox *box, int mark) {
    return box->x1 != mark && box->y1 != mark && box->x2 != mark && box->y2 != mark;
}

/* O código antigo só ordenava X. Y permanece como veio do ini. */
void chbox_order_x(ChBox *box, int clamp_left) {
    if (box->x1 > box->x2) {
        int swap = box->x1;
        box->x1 = box->x2;
        box->x2 = swap;
    }
    if (clamp_left && box->x1 < 0) {
        box->x1 = 0;
    }
}

int chbox_overlap(const ChBox *hurt, const ChBox *hit) {
    return (hurt->x2 > hit->x1) &&
           (hurt->x1 < hit->x2) &&
           (hurt->y2 > hit->y1) &&
           (hurt->y1 < hit->y2);
}

int chbox_mark(int player) {
    return (player == 1) ? CHBOX_MARK_P1 : CHBOX_MARK_P2;
}

int chbox_count_present(const ChBox *boxes, int count, int mark) {
    int total = 0;
    int i;
    for (i = 0; i < count; i++) {
        if (boxes[i].x1 != mark) {
            total++;
        }
    }
    return total;
}
