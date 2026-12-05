#include "special_input.h"

int special_input_mirror_step(int step) {
    int down_left = 0;
    int side = 0;
    int up_left = 0;

    if (step == 1) {
        step = 3;
        down_left = 1;
    }
    if (step == 4) {
        step = 6;
        side = 1;
    }
    if (step == 7) {
        step = 9;
        up_left = 1;
    }
    if (down_left == 0 && step == 3) {
        step = 1;
    }
    if (side == 0 && step == 6) {
        step = 4;
    }
    if (up_left == 0 && step == 9) {
        step = 7;
    }
    return step;
}

int special_input_step_matches(int direction, int button, int pattern) {
    int accept_a = -999;
    int accept_b = -999;
    int accept_c = -999;

    if (pattern >= -6 && pattern <= 1) {
        accept_a = pattern;
        accept_b = accept_a;
        accept_c = accept_a;
    }
    if (pattern == -7) {
        accept_a = -1;
        accept_b = -2;
        accept_c = -3;
    }
    if (pattern == -8) {
        accept_a = -4;
        accept_b = -5;
        accept_c = -6;
    }

    if (direction != pattern) {
        if (button * -1 != accept_a) {
            if (button * -1 != accept_b) {
                if (button * -1 != accept_c) {
                    return 0;
                }
            }
        }
    }
    return 1;
}
