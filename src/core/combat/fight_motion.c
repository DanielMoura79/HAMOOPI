#include "fight_motion.h"
#include "fight_limits.h"

const FightArena fight_default_arena = {
    STAGE_W, FLOOR_Y, FIGHT_STAGE_MARGIN, STAGE_W - FIGHT_STAGE_MARGIN,
    {STAGE_W / 2 - 80, STAGE_W / 2 + 80}
};

int fight_stage_clamp_x(int x, int left_edge, int right_edge) {
    return x < left_edge ? left_edge : x > right_edge ? right_edge : x;
}

static void separate(int *left, int *right, int left_edge, int right_edge) {
    (*left)--;
    (*right)++;
    if (*left <= left_edge) {
        *left = left_edge;
        (*right)++;
    }
    if (*right >= right_edge) {
        (*left)--;
        *right = right_edge;
    }
    *left = fight_stage_clamp_x(*left, left_edge, right_edge);
}

void fight_separate_x(int *a, int *b, int left_edge, int right_edge) {
    if (*a <= *b) {
        separate(a, b, left_edge, right_edge);
    } else {
        separate(b, a, left_edge, right_edge);
    }
}
