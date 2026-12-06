#ifndef HAMOOPI_FIGHT_MOTION_H
#define HAMOOPI_FIGHT_MOTION_H

enum { FIGHT_STAGE_MARGIN = 30, FIGHT_DEFAULT_GAP = 250 };

int fight_stage_clamp_x(int x, int stage_width);
void fight_separate_x(int *a, int *b, int stage_width);

#endif
