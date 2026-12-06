#include "fight_motion.h"

int fight_stage_clamp_x(int x, int stage_width) {
    int right = stage_width - FIGHT_STAGE_MARGIN;
    if (x < FIGHT_STAGE_MARGIN) {
        x = FIGHT_STAGE_MARGIN;
    }
    return x > right ? right : x;
}

static void separate(int *left, int *right, int right_edge) {
    (*left)--;
    (*right)++;
    if (*left <= FIGHT_STAGE_MARGIN) {
        *left = FIGHT_STAGE_MARGIN;
        (*right)++;
    }
    if (*right >= right_edge) {
        (*left)--;
        *right = right_edge;
    }
}

void fight_separate_x(int *a, int *b, int stage_width) {
    int right_edge = stage_width - FIGHT_STAGE_MARGIN;
    if (*a <= *b) {
        separate(a, b, right_edge);
    }
    if (*a > *b) {
        separate(b, a, right_edge);
    }
}
