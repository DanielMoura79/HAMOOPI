#include "fight_state.h"

int fight_damage(int tier, int override) {
    if (override) {
        return override;
    }
    return tier == 3 ? 150 : tier == 2 ? 100 : 50;
}

int fight_state_after_animation(int state) {
    if ((state >= 101 && state <= 106) || (state >= 151 && state <= 156)
        || (state >= 501 && state <= 503) || (state >= 511 && state <= 513)) {
        return 100;
    }
    if ((state >= 201 && state <= 206) || (state >= 504 && state <= 506)) {
        return 200;
    }

    switch (state) {
    case 601:
    case 608:
        return 200;
    case 603:
        return 310;
    case 604:
        return 300;
    case 605:
        return 320;
    case 552:
    case 602:
    case 606:
    case 607:
    case 700:
    case 710:
    case 720:
    case 730:
    case 740:
    case 750:
    case 760:
    case 770:
    case 780:
    case 790:
        return 100;
    default:
        return state;
    }
}

int fight_state_walk_speed(int state) {
    if (state == 410) {
        return -2;
    }
    return state == 420 ? 2 : 0;
}

int fight_state_standing_attack(int state, int button, int distance, int has_close_move) {
    if (button < 1 || button > 6) {
        return 0;
    }
    if (state == 101 && button == 1 && distance >= 60) {
        return 101;
    }
    if (state != 100 && state != 410 && state != 420 && state != 602) {
        return 0;
    }
    return (distance < 60 && has_close_move ? 150 : 100) + button;
}

int fight_state_launch(int state, int has_vertical_motion, FightLaunch *launch) {
    launch->keep_horizontal = 0;
    if (state == 570 || state == 571) {
        launch->horizontal = state == 570 ? -2 : -1;
        launch->vertical_tenths = state == 570 ? -60 : -10;
        launch->gravity_tenths = state == 570 ? 3 : 1;
        return 1;
    }
    if (has_vertical_motion) {
        return 0;
    }

    switch (state) {
    case 300:
    case 310:
    case 320:
        launch->keep_horizontal = state == 300;
        launch->horizontal = state == 310 ? -3 : state == 320 ? 3 : 0;
        launch->vertical_tenths = -120;
        launch->gravity_tenths = 6;
        return 1;
    case 507:
    case 550:
        launch->horizontal = state == 507 ? -4 : -1;
        launch->vertical_tenths = -80;
        launch->gravity_tenths = 5;
        return 1;
    case 551:
        launch->horizontal = -1;
        launch->vertical_tenths = -10;
        launch->gravity_tenths = 3;
        return 1;
    default:
        return 0;
    }
}
