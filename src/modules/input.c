#include "input.h"

static void shift_input_row(int *row) {
    int i;
    for (i = 16; i >= 2; i--) {
        row[i] = row[i - 1];
    }
    row[1] = 0;
}

static void mov_slots(int player) {
    shift_input_row(P[player].bt_slot);
    shift_input_row(P[player].slot);
    shift_input_row(P[player].t_slot);
}

void MovSlots_P1() {
    mov_slots(1);
}

void MovSlots_P2() {
    mov_slots(2);
}


void zeraListaDeInputs() {
    int i;
    for (i = 0; i < 17; i++) {
        // Fixed: changed i<=17 to i<17 to avoid array out-of-bounds
        P[1].slot[i] = 0;
        P[1].bt_slot[i] = 0;
        P[1].t_slot[i] = 0;
        P[1].ticks_4slot = 0;
        P[2].slot[i] = 0;
        P[2].bt_slot[i] = 0;
        P[2].t_slot[i] = 0;
        P[2].ticks_4slot = 0;
    }
    for (i = 1; i <= 2; i++) {
        P[i].key_UP_pressed = 0;
        P[i].key_UP_released = 0;
        P[i].key_UP_hold = 0;
        P[i].key_UP_status = 0;
        P[i].key_DOWN_pressed = 0;
        P[i].key_DOWN_released = 0;
        P[i].key_DOWN_hold = 0;
        P[i].key_DOWN_status = 0;
        P[i].key_LEFT_pressed = 0;
        P[i].key_LEFT_released = 0;
        P[i].key_LEFT_hold = 0;
        P[i].key_LEFT_status = 0;
        P[i].key_RIGHT_pressed = 0;
        P[i].key_RIGHT_released = 0;
        P[i].key_RIGHT_hold = 0;
        P[i].key_RIGHT_status = 0;
        P[i].key_BT1_pressed = 0;
        P[i].key_BT1_released = 0;
        P[i].key_BT1_hold = 0;
        P[i].key_BT1_status = 0;
        P[i].key_BT2_pressed = 0;
        P[i].key_BT2_released = 0;
        P[i].key_BT2_hold = 0;
        P[i].key_BT2_status = 0;
        P[i].key_BT3_pressed = 0;
        P[i].key_BT3_released = 0;
        P[i].key_BT3_hold = 0;
        P[i].key_BT3_status = 0;
        P[i].key_BT4_pressed = 0;
        P[i].key_BT4_released = 0;
        P[i].key_BT4_hold = 0;
        P[i].key_BT4_status = 0;
        P[i].key_BT5_pressed = 0;
        P[i].key_BT5_released = 0;
        P[i].key_BT5_hold = 0;
        P[i].key_BT5_status = 0;
        P[i].key_BT6_pressed = 0;
        P[i].key_BT6_released = 0;
        P[i].key_BT6_hold = 0;
        P[i].key_BT6_status = 0;
        P[i].key_SELECT_pressed = 0;
        P[i].key_SELECT_released = 0;
        P[i].key_SELECT_hold = 0;
        P[i].key_SELECT_status = 0;
        P[i].key_START_pressed = 0;
        P[i].key_START_released = 0;
        P[i].key_START_hold = 0;
        P[i].key_START_status = 0;
    }
}

static int pad_down(int player, int control) {
    if (player == 1) {
        switch (control) {
        case 0: return P1_UP;
        case 1: return P1_DOWN;
        case 2: return P1_LEFT;
        case 3: return P1_RIGHT;
        case 4: return P1_BT1;
        case 5: return P1_BT2;
        case 6: return P1_BT3;
        case 7: return P1_BT4;
        case 8: return P1_BT5;
        case 9: return P1_BT6;
        case 10: return P1_SELECT;
        case 11: return P1_START;
        default: return 0;
        }
    }
    switch (control) {
    case 0: return P2_UP;
    case 1: return P2_DOWN;
    case 2: return P2_LEFT;
    case 3: return P2_RIGHT;
    case 4: return P2_BT1;
    case 5: return P2_BT2;
    case 6: return P2_BT3;
    case 7: return P2_BT4;
    case 8: return P2_BT5;
    case 9: return P2_BT6;
    case 10: return P2_SELECT;
    case 11: return P2_START;
    default: return 0;
    }
}

static void poll_button(int *pressed, int *hold, int *released, int *status, int down) {
    if (down) {
        if (*pressed == 1 && *hold == 0) {
            *hold = 1;
            *pressed = 0;
        }
        if (*pressed == 0 && *hold == 0) {
            *pressed = 1;
        }
    }
    if (!down) {
        if (*released == 1) {
            *released = 0;
            *pressed = 0;
            *hold = 0;
        }
        if (*pressed > 0 || *hold > 0) {
            *released = 1;
        }
    }
    if (*pressed == 0 && *hold == 0 && *released == 0) {
        *status = 0;
    }
    if (*pressed == 1) {
        *status = 1;
    }
    if (*hold == 1) {
        *status = 2;
    }
    if (*released == 1) {
        *status = 3;
    }
}

static void poll_player(int player) {
    if (desabilita_players == 0 && P[player].Pode_Mexer == 1) {
        poll_button(&P[player].key_UP_pressed, &P[player].key_UP_hold, &P[player].key_UP_released, &P[player].key_UP_status, pad_down(player, 0));
        poll_button(&P[player].key_DOWN_pressed, &P[player].key_DOWN_hold, &P[player].key_DOWN_released, &P[player].key_DOWN_status, pad_down(player, 1));
        poll_button(&P[player].key_LEFT_pressed, &P[player].key_LEFT_hold, &P[player].key_LEFT_released, &P[player].key_LEFT_status, pad_down(player, 2));
        poll_button(&P[player].key_RIGHT_pressed, &P[player].key_RIGHT_hold, &P[player].key_RIGHT_released, &P[player].key_RIGHT_status, pad_down(player, 3));
        poll_button(&P[player].key_BT1_pressed, &P[player].key_BT1_hold, &P[player].key_BT1_released, &P[player].key_BT1_status, pad_down(player, 4));
        poll_button(&P[player].key_BT2_pressed, &P[player].key_BT2_hold, &P[player].key_BT2_released, &P[player].key_BT2_status, pad_down(player, 5));
        poll_button(&P[player].key_BT3_pressed, &P[player].key_BT3_hold, &P[player].key_BT3_released, &P[player].key_BT3_status, pad_down(player, 6));
        poll_button(&P[player].key_BT4_pressed, &P[player].key_BT4_hold, &P[player].key_BT4_released, &P[player].key_BT4_status, pad_down(player, 7));
        poll_button(&P[player].key_BT5_pressed, &P[player].key_BT5_hold, &P[player].key_BT5_released, &P[player].key_BT5_status, pad_down(player, 8));
        poll_button(&P[player].key_BT6_pressed, &P[player].key_BT6_hold, &P[player].key_BT6_released, &P[player].key_BT6_status, pad_down(player, 9));
        poll_button(&P[player].key_SELECT_pressed, &P[player].key_SELECT_hold, &P[player].key_SELECT_released, &P[player].key_SELECT_status, pad_down(player, 10));
        poll_button(&P[player].key_START_pressed, &P[player].key_START_hold, &P[player].key_START_released, &P[player].key_START_status, pad_down(player, 11));

        /*ABASTECE SLOTS*/
        if (P[player].key_UP_status == 1 || P[player].key_DOWN_status == 1 || P[player].key_LEFT_status == 1 || P[player].key_RIGHT_status
            == 1
            || P[player].key_BT1_status == 1 || P[player].key_BT2_status == 1 || P[player].key_BT3_status == 1
            || P[player].key_BT4_status == 1 || P[player].key_BT5_status == 1 || P[player].key_BT6_status == 1
            || P[player].key_SELECT_status == 1 || P[player].key_START_status == 1) {
            char StrBotoes[8] = "";
            int a = 0;
            int b = 0;
            int c = 0;
            int d = 0;
            int e = 0;
            int f = 0;
            int g = 0;
            int h = 0;
            mov_slots(player);
            if (P[player].key_UP_status == 1 && P[player].key_LEFT_status == 0 && P[player].key_RIGHT_status == 0) {
                P[player].slot[1] = 8;
            }
            if (P[player].key_DOWN_status == 1 && P[player].key_LEFT_status == 0 && P[player].key_RIGHT_status == 0) {
                P[player].slot[1] = 2;
            }
            if (P[player].key_LEFT_status == 1 && P[player].key_DOWN_status == 0 && P[player].key_UP_status == 0) { P[player].slot[1] = 4; }
            if (P[player].key_RIGHT_status == 1 && P[player].key_DOWN_status == 0 && P[player].key_UP_status == 0) {
                P[player].slot[1] = 6;
            }
            if (P[player].key_BT1_status == 1) {
                P[player].bt_slot[1] = 1;
                a = 1;
            }
            if (P[player].key_BT2_status == 1) {
                P[player].bt_slot[1] = 2;
                b = 1;
            }
            if (P[player].key_BT3_status == 1) {
                P[player].bt_slot[1] = 3;
                c = 1;
            }
            if (P[player].key_BT4_status == 1) {
                P[player].bt_slot[1] = 4;
                d = 1;
            }
            if (P[player].key_BT5_status == 1) {
                P[player].bt_slot[1] = 5;
                e = 1;
            }
            if (P[player].key_BT6_status == 1) {
                P[player].bt_slot[1] = 6;
                f = 1;
            }
            if (P[player].key_SELECT_status == 1) {
                P[player].bt_slot[1] = 7;
                g = 1;
            }
            if (P[player].key_START_status == 1) {
                P[player].bt_slot[1] = 8;
                h = 1;
            }
            if (P[player].key_BT1_status == 1 || P[player].key_BT2_status == 1 || P[player].key_BT3_status == 1 || P[player].key_BT4_status
                == 1
                || P[player].key_BT5_status == 1 || P[player].key_BT6_status == 1 || P[player].key_SELECT_status == 1 || P[player].
                key_START_status == 1) {
                if (a == 1) { strcat(StrBotoes, "1"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (b == 1) { strcat(StrBotoes, "2"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (c == 1) { strcat(StrBotoes, "3"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (d == 1) { strcat(StrBotoes, "4"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (e == 1) { strcat(StrBotoes, "5"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (f == 1) { strcat(StrBotoes, "6"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (g == 1) { strcat(StrBotoes, "7"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
                if (h == 1) { strcat(StrBotoes, "8"); }
                P[player].bt_slot[1] = atoi(StrBotoes);
            }
            if (P[player].key_LEFT_status == 1 && P[player].key_UP_status == 1) { P[player].slot[1] = 7; }
            if (P[player].key_UP_status == 1 && P[player].key_RIGHT_status == 1) { P[player].slot[1] = 9; }
            if (P[player].key_RIGHT_status == 1 && P[player].key_DOWN_status == 1) { P[player].slot[1] = 3; }
            if (P[player].key_DOWN_status == 1 && P[player].key_LEFT_status == 1) { P[player].slot[1] = 1; }
            if (P[player].key_DOWN_status > 1 && P[player].key_RIGHT_status == 1) { P[player].slot[1] = 3; }
            if (P[player].key_RIGHT_status > 1 && P[player].key_DOWN_status == 1) { P[player].slot[1] = 3; }
            if (P[player].key_DOWN_status > 1 && P[player].key_LEFT_status == 1) { P[player].slot[1] = 1; }
            if (P[player].key_LEFT_status > 1 && P[player].key_DOWN_status == 1) { P[player].slot[1] = 1; }
            if (P[player].key_UP_status > 1 && P[player].key_RIGHT_status == 1) { P[player].slot[1] = 9; }
            if (P[player].key_RIGHT_status > 1 && P[player].key_UP_status == 1) { P[player].slot[1] = 9; }
            if (P[player].key_UP_status > 1 && P[player].key_LEFT_status == 1) { P[player].slot[1] = 7; }
            if (P[player].key_LEFT_status > 1 && P[player].key_UP_status == 1) { P[player].slot[1] = 7; }
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_DOWN_status == 3 && P[player].key_RIGHT_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 6;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_DOWN_status == 3 && P[player].key_LEFT_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 4;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_RIGHT_status == 3 && P[player].key_DOWN_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 2;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_LEFT_status == 3 && P[player].key_DOWN_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 2;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_UP_status == 3 && P[player].key_RIGHT_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 6;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_UP_status == 3 && P[player].key_LEFT_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 4;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_RIGHT_status == 3 && P[player].key_UP_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 8;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].key_LEFT_status == 3 && P[player].key_UP_status > 1) {
            mov_slots(player);
            P[player].slot[1] = 8;
            P[player].t_slot[1] = P[player].ticks_4slot;
            P[player].ticks_4slot = 0;
        }
        if (P[player].t_slot[1] > 999) { P[player].t_slot[1] = 999; }
    }
}

void check_keys_P1() {
    poll_button(&key_Mouse_L_pressed, &key_Mouse_L_hold, &key_Mouse_L_released, &key_Mouse_L_status, mouse_b & 1);
    poll_button(&key_Mouse_R_pressed, &key_Mouse_R_hold, &key_Mouse_R_released, &key_Mouse_R_status, mouse_b & 2);
    poll_button(&key_F1_pressed, &key_F1_hold, &key_F1_released, &key_F1_status, key[KEY_F1]);
    poll_button(&key_F2_pressed, &key_F2_hold, &key_F2_released, &key_F2_status, key[KEY_F2]);
    poll_button(&key_F3_pressed, &key_F3_hold, &key_F3_released, &key_F3_status, key[KEY_F3]);
    poll_button(&key_F4_pressed, &key_F4_hold, &key_F4_released, &key_F4_status, key[KEY_F4]);
    //WASD sao utilizados no editor
    poll_button(&P[1].key_W_pressed, &P[1].key_W_hold, &P[1].key_W_released, &P[1].key_W_status, key[KEY_W]);
    poll_button(&P[1].key_S_pressed, &P[1].key_S_hold, &P[1].key_S_released, &P[1].key_S_status, key[KEY_S]);
    poll_button(&P[1].key_A_pressed, &P[1].key_A_hold, &P[1].key_A_released, &P[1].key_A_status, key[KEY_A]);
    poll_button(&P[1].key_D_pressed, &P[1].key_D_hold, &P[1].key_D_released, &P[1].key_D_status, key[KEY_D]);

    poll_player(1);

}

void check_keys_P2() {
    poll_player(2);
}

