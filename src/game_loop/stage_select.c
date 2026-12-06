#include "stage_select.h"
#include "../desktop/utils.h"

void GameLoop_ModoMapa() {
    if (timermenus == 0) { play_midi(bgm_versus_mode, 0); } //bgm
    if (key[KEY_ESC]) {
        play_sample(back, 255, 128, 1000, 0);
        timermenus = 0;
        menu_op = 1;
        scene = SCENE_SELECT_CHAR;
        ModoHistoria = 1;
        strcpy(ChoiceP1, "");
        strcpy(ChoiceP2, "-P2CPU-");
        NumPersonagensEscolhidos = 1;
        SelectCharTimerAnim = 0;
        play_midi(bgm_select_screen, 1); //bgm
    }

    ModoMapaTimerAnim++;
    if (ModoMapaTimerAnim > 5) { ModoMapaTimerAnim = 0; } //usado para animar elementos da tela

    /* Load P2 portrait only when the name changes (was every frame). */
    static char cached_p2_name[50] = "";
    static BITMAP *p2_inv_src = NULL;
    static BITMAP *p2_2x_src = NULL;
    if (timermenus == 0 || strcmp(cached_p2_name, P[2].Name) != 0) {
        safe_copy_name(cached_p2_name, P[2].Name, sizeof(cached_p2_name));
        snprintf(P2BIGDisplaystring, sizeof(P2BIGDisplaystring), "data/chars/%s/000_00.png", P[2].Name);
        load_bitmap_into(P2BIGDisplay, P2BIGDisplaystring, "data/system/000_00.png");
        p2_inv_src = NULL;
        p2_2x_src = NULL;
        ensure_hflip_cache(P2BIGDisplayInv, P2BIGDisplay, &p2_inv_src);
    }

    draw_sprite(bufferx, SELECT_CHARS, 0, 0); //bg
    {
        static BITMAP *map_title = NULL;
        if (!map_title) {
            map_title = create_bitmap(640, 36);
            if (map_title) {
                clear_to_color(map_title, makecol(255, 0, 255));
                if (platform_host_menu_text_shadows()) {
                    textprintf_centre_ex(map_title, font_20, 323, 5, makecol(000, 000, 000), -1, "Proximo Oponente");
                }
                textprintf_centre_ex(map_title, font_20, 320, 2, makecol(255, 255, 255), -1, "Proximo Oponente");
            }
        }
        if (map_title) {
            draw_sprite(bufferx, map_title, 0, 0);
        }
    }
    //miniaturas
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*0), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*1), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*2), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*3), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*4), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*5), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*6), 400);
    draw_sprite(bufferx, spr_cursor_vazio, 64+(64*7), 400);
    if (strcmp(Lista_de_Personagens_ArcadeMode[1], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[1], 64+(64*0), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[2], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[2], 64+(64*1), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[3], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[3], 64+(64*2), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[4], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[4], 64+(64*3), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[5], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[5], 64+(64*4), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[6], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[6], 64+(64*5), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[7], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[7], 64+(64*6), 400);
    }
    if (strcmp(Lista_de_Personagens_ArcadeMode[8], "") != 0) {
        draw_sprite(bufferx, MINIsprDisplayArcadeMode[8], 64+(64*7), 400);
    }

    //A animacao [spr_cursor_historia] esta desligada no momento
    //if (ModoMapaTimerAnim>=0 && ModoMapaTimerAnim<=4){
    if (Estagio_Atual == 1) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*0), 400); }
    if (Estagio_Atual == 2) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*1), 400); }
    if (Estagio_Atual == 3) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*2), 400); }
    if (Estagio_Atual == 4) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*3), 400); }
    if (Estagio_Atual == 5) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*4), 400); }
    if (Estagio_Atual == 6) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*5), 400); }
    if (Estagio_Atual == 7) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*6), 400); }
    if (Estagio_Atual == 8) { draw_sprite(bufferx, spr_cursor_historia, 64+(64*7), 400); }
    //}

    //desenha gps do mapa
    if (timermenus == 0) {
        char bg_choice_string[40];
        sprintf(bg_choice_string, "data/backgrounds/%s/config.ini", ChoiceBG);
        set_config_file(bg_choice_string);
        MapPosX = get_config_int("DATA", "MapPosX", 0);
        MapPosY = get_config_int("DATA", "MapPosY", 0);
    }
    if (ModoMapaTimerAnim >= 0 && ModoMapaTimerAnim <= 2) {
        draw_sprite(bufferx, spr_ponteiro, MapCenterX+MapPosX-16, MapCenterY+MapPosY-16); //16 pq o ponteiro tem 32x32px
    }

    //P1
    static BITMAP *p1_2x_src = NULL;
    ensure_scaled_portrait(P1BIGDisplay2x, P1BIGDisplay, P1BIGDisplay, &p1_2x_src);
    draw_sprite(bufferx, P1BIGDisplay2x, 5, 140);
    //P2
    if (strcmp(ChoiceP2, "-P2CPU-") != 0) {
        ensure_hflip_cache(P2BIGDisplayInv, P2BIGDisplay, &p2_inv_src);
        ensure_scaled_portrait(P2BIGDisplay2x, P2BIGDisplayInv, P2BIGDisplay, &p2_2x_src);
        draw_sprite(bufferx, P2BIGDisplay2x, 379, 140);
    }
}
