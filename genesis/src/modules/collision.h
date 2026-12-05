#ifndef HAMOOPI_COLLISION_H
#define HAMOOPI_COLLISION_H

/* The desktop collision.h pulls the SDL platform. The ROM compiles the
   real chbox.c against this smaller header. The marks stay -5555 and +5555. */

typedef struct ChBox {
    int x1;
    int y1;
    int x2;
    int y2;
} ChBox;

enum {
    CHBOX_MARK_P1 = -5555,
    CHBOX_MARK_P2 = 5555
};

int chbox_mark(int player);
int chbox_usable(const ChBox *box, int mark);
int chbox_count_present(const ChBox *boxes, int count, int mark);
void chbox_order_x(ChBox *box, int clamp_left);
int chbox_overlap(const ChBox *hurt, const ChBox *hit);

#endif
