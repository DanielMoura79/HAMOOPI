#include "versus.h"
#include "../desktop/utils.h"
#include "../desktop/combat.h"

void GameLoop_TelaDeVersus() {
    if (timermenus == 0) { play_midi(bgm_versus_mode, 0); } //bgm
    int iniciaRound = 0;
    if (key[KEY_ESC]) {
        play_sample(back, 255, 128, 1000, 0);
        timermenus = 0;
        scene = SCENE_SELECT_CHAR;
        if (ModoHistoria == 0) { strcpy(ChoiceBG, ""); }
        play_midi(bgm_select_screen, 1); //bgm
    }

    TelaDeVersusTimer++;

    int numtemp = 57;

    if ((P[1].key_START_pressed == 1 || P[2].key_START_pressed == 1) && timermenus >= 15) {
        TelaDeVersusTimer = 350 - numtemp;
        zeraListaDeInputs();
        players_disabled = 1;
    }

    if (TelaDeVersusTimer == 350 - numtemp) {
        FadeIN = 1;
        FadeOUT = 0;
        AnimTransTimer = 0;
    }
    if (TelaDeVersusTimer > 350) {
        iniciaRound = 1;
        players_disabled = 0;
    }

    if (iniciaRound == 1) {
        iniciaRound = 0;
        timermenus = 0;
        scene = SCENE_GAMEPLAY;
        RoundAtual = 1;
        zeraListaDeInputs();
        load_players();
        //carrega dados
        set_config_file("SETUP.ini");
        RoundTotal = get_config_int("CONFIG", "rounds", 3);
        RoundTime = round_clock_start(get_config_int("CONFIG", "time", 99));
        P[1].Energy = get_config_int("CONFIG", "P1_Energy", MAX_ENERGY);
        P[2].Energy = get_config_int("CONFIG", "P2_Energy", MAX_ENERGY);
        P[1].Special = get_config_int("CONFIG", "P1_Special", MAX_SPECIAL);
        P[2].Special = get_config_int("CONFIG", "P2_Special", MAX_SPECIAL);
        desktop_combat_start();
    }

    static BITMAP *p2_inv_src = NULL;
    static BITMAP *p1_2x_src = NULL;
    static BITMAP *p2_2x_src = NULL;

    //bg
    draw_sprite(bufferx, VS_SCREEN, 0, 0);
    //P1 / P2 portraits (pre-scaled 256 caches)
    ensure_scaled_portrait(P1BIGDisplay2x, P1BIGDisplay, P1BIGDisplay, &p1_2x_src);
    draw_sprite(bufferx, P1BIGDisplay2x, 5, 140);
    ensure_hflip_cache(P2BIGDisplayInv, P2BIGDisplay, &p2_inv_src);
    ensure_scaled_portrait(P2BIGDisplay2x, P2BIGDisplayInv, P2BIGDisplay, &p2_2x_src);
    draw_sprite(bufferx, P2BIGDisplay2x, 379, 140);
    //VS
    draw_sprite(bufferx, vs_icon, 195, 20);

    /* Stats text is expensive TTF; bake until the record changes. */
    if (platform_host_menu_text_shadows()) {
        static BITMAP *vs_text = NULL;
        static unsigned vs_fp = 0;
        if (!vs_text) {
            vs_text = create_bitmap(640, 80);
        }
        unsigned fp = 2166136261u;
        fp = (fp ^ (unsigned)P[1].Wins) * 16777619u;
        fp = (fp ^ (unsigned)P[1].Loses) * 16777619u;
        fp = (fp ^ (unsigned)P[1].Draws) * 16777619u;
        fp = (fp ^ (unsigned)P[1].Perfects) * 16777619u;
        fp = (fp ^ (unsigned)P[2].Wins) * 16777619u;
        fp = (fp ^ (unsigned)P[2].Loses) * 16777619u;
        fp = (fp ^ (unsigned)P[2].Draws) * 16777619u;
        fp = (fp ^ (unsigned)P[2].Perfects) * 16777619u;
        if (vs_text && fp != vs_fp) {
            vs_fp = fp;
            clear_to_color(vs_text, makecol(255, 0, 255));
            textprintf_centre_ex(vs_text, font_debug, 152, 5, makecol(000, 000, 000), -1, "P1 WINS: %i", P[1].Wins);
            textprintf_centre_ex(vs_text, font_debug, 152, 20, makecol(000, 000, 000), -1, "P1 LOSES: %i", P[1].Loses);
            textprintf_centre_ex(vs_text, font_debug, 152, 35, makecol(000, 000, 000), -1, "P1 DRAWS: %i", P[1].Draws);
            textprintf_centre_ex(vs_text, font_debug, 152, 50, makecol(000, 000, 000), -1, "P1 PERFECTS: %i", P[1].Perfects);
            textprintf_centre_ex(vs_text, font_debug, 492, 5, makecol(000, 000, 000), -1, "P2 WINS: %i", P[2].Wins);
            textprintf_centre_ex(vs_text, font_debug, 492, 20, makecol(000, 000, 000), -1, "P2 LOSES: %i", P[2].Loses);
            textprintf_centre_ex(vs_text, font_debug, 492, 35, makecol(000, 000, 000), -1, "P2 DRAWS: %i", P[2].Draws);
            textprintf_centre_ex(vs_text, font_debug, 492, 50, makecol(000, 000, 000), -1, "P2 PERFECTS: %i", P[2].Perfects);
            textprintf_centre_ex(vs_text, font_debug, 150, 3, makecol(255, 255, 255), -1, "P1 WINS: %i", P[1].Wins);
            textprintf_centre_ex(vs_text, font_debug, 150, 18, makecol(255, 255, 255), -1, "P1 LOSES: %i", P[1].Loses);
            textprintf_centre_ex(vs_text, font_debug, 150, 33, makecol(255, 255, 255), -1, "P1 DRAWS: %i", P[1].Draws);
            textprintf_centre_ex(vs_text, font_debug, 150, 48, makecol(255, 255, 255), -1, "P1 PERFECTS: %i", P[1].Perfects);
            textprintf_centre_ex(vs_text, font_debug, 490, 3, makecol(255, 255, 255), -1, "P2 WINS: %i", P[2].Wins);
            textprintf_centre_ex(vs_text, font_debug, 490, 18, makecol(255, 255, 255), -1, "P2 LOSES: %i", P[2].Loses);
            textprintf_centre_ex(vs_text, font_debug, 490, 33, makecol(255, 255, 255), -1, "P2 DRAWS: %i", P[2].Draws);
            textprintf_centre_ex(vs_text, font_debug, 490, 48, makecol(255, 255, 255), -1, "P2 PERFECTS: %i", P[2].Perfects);
        }
        if (vs_text) {
            draw_sprite(bufferx, vs_text, 0, 400);
        }
    }
}
