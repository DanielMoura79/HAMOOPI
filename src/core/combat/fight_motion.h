#ifndef HAMOOPI_FIGHT_MOTION_H
#define HAMOOPI_FIGHT_MOTION_H

#include "fight_types.h"

enum { FIGHT_STAGE_MARGIN = 30, FIGHT_DEFAULT_GAP = 250 };

typedef struct {
    FightS16 width, floor_y;
    FightS16 left_x, right_x;
    FightS16 spawn_x[2];
} FightArena;

extern const FightArena fight_default_arena;

int fight_stage_clamp_x(int x, int left_edge, int right_edge);
void fight_separate_x(int *a, int *b, int left_edge, int right_edge);

#endif
