#include "play.h"
#include "../modules/collision.h"
#include "../core/combat/match.h"
#include "../desktop/utils.h"
#include "../desktop/combat.h"
#include "../presentation/match_display.h"

void gameplay_release_hud_alias(void) {
    if (!Present_HudAliased || !LayerHUDa) {
        return;
    }
    LayerHUDa->surface = Present_HudSavedSurface;
    LayerHUDa->w = Present_HudSavedW;
    LayerHUDa->h = Present_HudSavedH;
    Present_HudAliased = 0;
    Present_HudSavedSurface = NULL;
}

static void gameplay_alias_hud(void) {
    gameplay_release_hud_alias();
    if (!LayerHUDa || !bufferx || !bufferx->surface) {
        return;
    }
    Present_HudSavedSurface = LayerHUDa->surface;
    Present_HudSavedW = LayerHUDa->w;
    Present_HudSavedH = LayerHUDa->h;
    LayerHUDa->surface = bufferx->surface;
    LayerHUDa->w = bufferx->w;
    LayerHUDa->h = bufferx->h;
    Present_HudAliased = 1;
}

static void gameplay_intro_visuals(void) {
    //inicio de round
    if (timer_rounds == 0) {
        players_disabled = 1;
        FadeCtr = 255;
        FadeIN = 0;
        FadeOUT = 1;
        //P1 miniatura da foto ingame
        char P1_1s[40] = "";
        sprintf(P1_1s, "data/chars/%s/000_01.png", P[1].Name);
        P1_1 = load_bitmap(P1_1s, NULL);
        if (!P1_1) { P1_1 = load_bitmap("data/system/000_01.png", NULL); }
        //P2 miniatura da foto ingame
        char P2_1s[40] = "";
        sprintf(P2_1s, "data/chars/%s/000_01.png", P[2].Name);
        P2_1 = load_bitmap(P2_1s, NULL);
        if (!P2_1) { P2_1 = load_bitmap("data/system/000_01.png", NULL); }
        if (P2_1_flip && P2_1) {
            clear_to_color(P2_1_flip, makecol(255, 0, 255));
            draw_sprite_h_flip(P2_1_flip, P2_1, 0, 0);
        }
    }

}

static void gameplay_system_keys(void) {
    /*TECLAS DE SISTEMA*/
    if (timermenus == 15) {
        if (key[KEY_ESC]) {
            play_sample(back, 255, 128, 1000, 0);
            Ctrl_FPS = 60;
            //install_int_ex(tempo, BPS_TO_TIMER(60));
            players_disabled = 0;
            timermenus = 0;
            scene = SCENE_SELECT_CHAR;
            if (ModoHistoria == 0) { strcpy(ChoiceBG, ""); }
            play_midi(bgm_select_screen, 1);
            desktop_combat_leave();
            return;
        }
        if (key[KEY_ALT] && key[KEY_F4]) { sair = 1; }
        if (key_F1_status == 1 && Draw_Debug == 0) { Draw_Debug = 1; } else if (key_F1_status == 1 && Draw_Debug == 1) {
            Draw_Debug = 0;
        }
        if (key_F2_status == 1 && Draw_Box == 0) { Draw_Box = 1; } else if (key_F2_status == 1 && Draw_Box == 1) {
            Draw_Box = 0;
        }
        if (key_F3_status == 1 && Draw_Input == 0) { Draw_Input = 1; } else if (key_F3_status == 1 && Draw_Input == 1) {
            Draw_Input = 0;
        }
        if (key_F4_status == 1 && op_ShowFrameData == 0) { op_ShowFrameData = 1; } else if (
            key_F4_status == 1 && op_ShowFrameData == 1) { op_ShowFrameData = 0; }
        if (key[KEY_F5]) {
            desktop_combat_adjust_gauges(1, -10);
        }
        if (key[KEY_F6]) {
            desktop_combat_adjust_gauges(1, 10);
        }
        if (key[KEY_F7]) {
            desktop_combat_adjust_gauges(2, -10);
        }
        if (key[KEY_F8]) {
            desktop_combat_adjust_gauges(2, 10);
        }
        if (key[KEY_F9]) {
            Ctrl_FPS = 1;
            //install_int_ex(tempo, BPS_TO_TIMER( 1));
        }
        if (key[KEY_F10]) {
            Ctrl_FPS += -1;
            if (Ctrl_FPS < 1) { Ctrl_FPS = 1; }
            //install_int_ex(tempo, BPS_TO_TIMER(Ctrl_FPS));
        }
        if (key[KEY_F11]) {
            Ctrl_FPS += +1;
            if (Ctrl_FPS > 60) { Ctrl_FPS = 60; }
            //install_int_ex(tempo, BPS_TO_TIMER(Ctrl_FPS));
        }
        if (key[KEY_F12]) {
            Ctrl_FPS = 60;
            //install_int_ex(tempo, BPS_TO_TIMER(60));
        }
    }
}

static void gameplay_frame_camera(void) {
    ///////////////////////////////////////////////////////////////////////////
    // DESENHA PERSONAGENS NA TELA --------------------------------------------
    ///////////////////////////////////////////////////////////////////////////

    /* Camera against full 2x stage; compose only the visible rect into bufferx. */
    const int stage_w = bg_test_2x->w;
    const int stage_h = bg_test_2x->h;

    //---VScreen+Zoom---//

    if (op_Zoom == 1) {
        if ((VScreen_h - VScreen_y) / stage_h < 1) {
            ZoomMaximoAtingido = 0;
        } else {
            if (ZoomMaximoAtingido == 0) {
                Zoom_eixo = (VScreen_w - VScreen_x) / 2;
            }
            ZoomMaximoAtingido = 1; //limite max do zoom atingido
        }
    }

    if (P[1].x < MeioDaTela) { VScreen_FatorZoom = abs((P[1].x - 80) - (P[2].x + 80)); }
    //no inicio do round o valor é 320 }
    else { VScreen_FatorZoom = abs((P[2].x - 80) - (P[1].x + 80)); } //no inicio do round o valor é 320 }
    if (VScreen_FatorZoom <= 250) { VScreen_FatorZoom = 250; } //limita a diminuicao do zoom

    if (ZoomMaximoAtingido == 0) {
        //VS_x
        VScreen_x = MeioDaTela * 2 - VScreen_FatorZoom;
        if (VScreen_x > stage_w - VScreen_FatorZoom * 2) VScreen_x = stage_w - VScreen_FatorZoom * 2;
        if (VScreen_x < 0) { VScreen_x = 0; }
        //VS_y
        VScreen_y = bg_test->h * 2 - (480 * VScreen_FatorZoom / 320);
        VScreen_y += P[1].ConstanteY + P[2].ConstanteY;
        if (VScreen_y < 0) { VScreen_y = 0; }
        //VS_w, VS_h
        VScreen_w = VScreen_x + VScreen_FatorZoom * 2;
        if (VScreen_w > stage_w) { VScreen_w = stage_w; }
        VScreen_h = VScreen_y + (480 * VScreen_FatorZoom / 320);
        //VS_x2
        VScreen_x2 = VScreen_w - VScreen_x;
        if (VScreen_x2 > stage_w) { VScreen_x2 = stage_w; }
        //VS_y2
        VScreen_y2 = VScreen_h - VScreen_y;
        if (VScreen_y2 > stage_h) { VScreen_y2 = stage_h; }
    }

    //desliga o efeito de zoom
    if (op_Zoom == 0) {
        if (ZoomMaximoAtingido == 0) { Zoom_eixo = (VScreen_w - VScreen_x) / 2; }
        ZoomMaximoAtingido = 1;
    }

    if (ZoomMaximoAtingido == 1) {
        VScreen_x = MeioDaTela * 2 - Zoom_eixo;
        if (VScreen_x < 0) { VScreen_x = 0; }
        if ((VScreen_x + Zoom_eixo * 2) > stage_w) { VScreen_x = stage_w - Zoom_eixo * 2; }
        if (op_Zoom == 1) {
            //calcular a reentrada do zoom
            int ZVScreen_y;
            int ZVScreen_h;
            //VS_y
            ZVScreen_y = bg_test->h * 2 - (480 * VScreen_FatorZoom / 320);
            ZVScreen_y += P[1].ConstanteY + P[2].ConstanteY;
            if (ZVScreen_y < 0) { ZVScreen_y = 0; }
            //VS_h
            ZVScreen_h = ZVScreen_y + (480 * VScreen_FatorZoom / 320);
            //ativa o zoom in
            if ((ZVScreen_h - ZVScreen_y) / stage_h < 1) {
                ZoomMaximoAtingido = 0;
                VScreen_h = ZVScreen_h;
                VScreen_y = ZVScreen_y;
            }
        }
    }
    //---fim de VScreen+Zoom---//

    const int cam_x = (int)VScreen_x;
    const int cam_y = (int)VScreen_y;
    int cam_w = (int)VScreen_x2;
    int cam_h = (int)VScreen_y2;
    if (cam_w < 1) {
        cam_w = 1;
    }
    if (cam_h < 1) {
        cam_h = 1;
    }
    if (cam_x + cam_w > stage_w) {
        cam_w = stage_w - cam_x;
    }
    if (cam_y + cam_h > stage_h) {
        cam_h = stage_h - cam_y;
    }
    if (cam_w < 1) {
        cam_w = 1;
    }
    if (cam_h < 1) {
        cam_h = 1;
    }

    /* Compose camera-sized frame (avoids full-stage memcpy every frame).
     * Desktop can leave the stage on the GPU. Switch stays on this blit. */
    bufferx->w = cam_w;
    bufferx->h = cam_h;
    Present_Cam_x = cam_x;
    Present_Cam_y = cam_y;
    Present_Cam_w = cam_w;
    Present_Cam_h = cam_h;
    Present_GpuSpriteCount = 0;
    Present_UseGpuStage = (platform_stage_gpu_available() &&
                           cam_w == LayerHUDa->w && cam_h == LayerHUDa->h &&
                           op_desenhar_sombras == 0) ? 1 : 0;
    if (Present_UseGpuStage) {
        clear_to_color(bufferx, makecol(255, 0, 255));
    } else {
        blit_opaque(bg_test_2x, bufferx, cam_x, cam_y, 0, 0, cam_w, cam_h);
    }
}

static void gameplay_frame_world(void) {
    const int cam_x = Present_Cam_x;
    const int cam_y = Present_Cam_y;
    const int cam_w = Present_Cam_w;
    const int cam_h = Present_Cam_h;
    int ShakeTemp1 = ShakeDist;
    int ShakeTemp2 = ShakeDist;
    if (P2HitPause == 0) { ShakeTemp1 = 0; }
    if (P1HitPause == 0) { ShakeTemp2 = 0; }
    int carga; //indexador para o SprAtlas

    //define a prioridade de desenho, quem ataca é desenhado por cima do oponente
    for (int ind = 1; ind <= 2; ind++) {
        if (
            P[ind].State == 101 || P[ind].State == 102 || P[ind].State == 103 ||
            P[ind].State == 104 || P[ind].State == 105 || P[ind].State == 106 ||
            P[ind].State == 151 || P[ind].State == 152 || P[ind].State == 153 ||
            P[ind].State == 154 || P[ind].State == 155 || P[ind].State == 156 ||
            P[ind].State == 201 || P[ind].State == 202 || P[ind].State == 203 ||
            P[ind].State == 204 || P[ind].State == 205 || P[ind].State == 206 ||
            P[ind].State == 211 || P[ind].State == 212 || P[ind].State == 213 ||
            P[ind].State == 214 || P[ind].State == 215 || P[ind].State == 216 ||
            P[ind].State == 221 || P[ind].State == 222 || P[ind].State == 223 ||
            P[ind].State == 224 || P[ind].State == 225 || P[ind].State == 226 ||
            P[ind].State == 201 || P[ind].State == 202 || P[ind].State == 203 ||
            P[ind].State == 204 || P[ind].State == 205 || P[ind].State == 206 ||
            P[ind].State == 211 || P[ind].State == 212 || P[ind].State == 213 ||
            P[ind].State == 214 || P[ind].State == 215 || P[ind].State == 216 ||
            P[ind].State == 221 || P[ind].State == 222 || P[ind].State == 223 ||
            P[ind].State == 224 || P[ind].State == 225 || P[ind].State == 226 ||
            P[ind].State == 301 || P[ind].State == 302 || P[ind].State == 303 ||
            P[ind].State == 304 || P[ind].State == 305 || P[ind].State == 306 ||
            P[ind].State == 311 || P[ind].State == 312 || P[ind].State == 313 ||
            P[ind].State == 314 || P[ind].State == 315 || P[ind].State == 316 ||
            P[ind].State == 321 || P[ind].State == 322 || P[ind].State == 323 ||
            P[ind].State == 324 || P[ind].State == 325 || P[ind].State == 326 ||
            P[ind].State == 411 || P[ind].State == 412 || P[ind].State == 413 ||
            P[ind].State == 414 || P[ind].State == 415 || P[ind].State == 416 ||
            P[ind].State == 421 || P[ind].State == 422 || P[ind].State == 423 ||
            P[ind].State == 424 || P[ind].State == 425 || P[ind].State == 426 || P[ind].State == 480 ||
            P[ind].State == 611 || P[ind].State == 612 || P[ind].State == 613 ||
            P[ind].State == 701 || P[ind].State == 702 || P[ind].State == 703 ||
            P[ind].State == 704 || P[ind].State == 705 || P[ind].State == 706 ||
            P[ind].State == 707 || P[ind].State == 708 || P[ind].State == 709 || P[ind].State == 710 ||
            P[ind].State == 711 || P[ind].State == 712 || P[ind].State == 713 ||
            P[ind].State == 714 || P[ind].State == 715 || P[ind].State == 716 ||
            P[ind].State == 717 || P[ind].State == 718 || P[ind].State == 719 || P[ind].State == 720 ||
            P[ind].State == 721 || P[ind].State == 722 || P[ind].State == 723 ||
            P[ind].State == 724 || P[ind].State == 725 || P[ind].State == 726 ||
            P[ind].State == 727 || P[ind].State == 728 || P[ind].State == 729 || P[ind].State == 730
        ) { P[ind].Prioridade = 1; } else { P[ind].Prioridade = 0; }
    }

    /* CARREGA SPRITE */
    for (int indx = 1; indx <= 2; indx++) {
        //primeiro, encontra na TableAtlas o indexador correspondente a imagem que vai ser carregada
        //relembrando os Valores do TableAtlas...
        //[ind][0] State
        //[ind][1] Anim
        //[ind][2] TotalDeImagensUtilizadas (numero desta imagem no total de imagens do char)
        carga = FindAtlasLine(indx, P[indx].State, P[indx].IndexAnim);
        if (carga < 0) {
            carga = 0;
        }
        if (!P[indx].SprAtlas[carga] || !P[indx].Spr) {
            continue;
        }
        // copia do atlas apenas quando o frame muda
        if (carga != P[indx].SprCacheIndex) {
            blit(P[indx].SprAtlas[carga], P[indx].Spr, 0, 0, 0, 0,
                 P[indx].SprAtlas[carga]->w, P[indx].SprAtlas[carga]->h);
            P[indx].SprCacheIndex = carga;
        }
        P[indx].Spr->w = P[indx].SprAtlas[carga]->w;
        P[indx].Spr->h = P[indx].SprAtlas[carga]->h;
        P[indx].Altura = P[indx].Spr->h;
        P[indx].Largura = P[indx].Spr->w;
        if (P[indx].State == 100) {
            P[indx].Altura_100 = P[indx].Altura;
            P[indx].Largura_100 = P[indx].Largura;
        }
    }

    if (op_desenhar_sombras == 1 && P[1].Spr && P[2].Spr) {
        const int magenta = makecol(255, 0, 255);
        const int black = makecol(0, 0, 0);
        static int p1_sh_key = -1;
        static int p1_sh_flip = -2;
        static int p2_sh_key = -1;
        static int p2_sh_flip = -2;
        const int flip1 = (P[1].Lado == -1);
        /* P2's shadow bitmap follows P1's side, same as the previous branch. */
        const int flip2 = (P[1].Lado == 1);

        if (p1_sh_key != P[1].SprCacheIndex || p1_sh_flip != flip1) {
            clear_to_color(P1_Sombra, magenta);
            clear_to_color(P1_Sombra_Aux, magenta);
            P1_Sombra->w = P[1].Spr->w;
            P1_Sombra->h = P[1].Spr->h / 5;
            if (P1_Sombra->h < 1) {
                P1_Sombra->h = 1;
            }
            stretch_sprite(P1_Sombra, P[1].Spr, 0, 0, P[1].Spr->w, P1_Sombra->h);
            silhouette_nontransparent(P1_Sombra, magenta, black);
            P1_Sombra_Aux->w = P1_Sombra->w;
            P1_Sombra_Aux->h = P1_Sombra->h;
            if (flip1) {
                draw_sprite_h_flip(P1_Sombra_Aux, P1_Sombra, 0, 0);
            } else {
                draw_sprite(P1_Sombra_Aux, P1_Sombra, 0, 0);
            }
            p1_sh_key = P[1].SprCacheIndex;
            p1_sh_flip = flip1;
        }

        if (p2_sh_key != P[2].SprCacheIndex || p2_sh_flip != flip2) {
            clear_to_color(P2_Sombra, magenta);
            clear_to_color(P2_Sombra_Aux, magenta);
            P2_Sombra->w = P[2].Spr->w;
            P2_Sombra->h = P[2].Spr->h / 5;
            if (P2_Sombra->h < 1) {
                P2_Sombra->h = 1;
            }
            stretch_sprite(P2_Sombra, P[2].Spr, 0, 0, P[2].Spr->w, P2_Sombra->h);
            silhouette_nontransparent(P2_Sombra, magenta, black);
            P2_Sombra_Aux->w = P2_Sombra->w;
            P2_Sombra_Aux->h = P2_Sombra->h;
            if (flip2) {
                draw_sprite_h_flip(P2_Sombra_Aux, P2_Sombra, 0, 0);
            } else {
                draw_sprite(P2_Sombra_Aux, P2_Sombra, 0, 0);
            }
            p2_sh_key = P[2].SprCacheIndex;
            p2_sh_flip = flip2;
        }

        drawing_mode(DRAW_MODE_TRANS, NULL, 0, 0);
        set_trans_blender(0, 0, 0, 100);
        /* sombra <P2> no bufferx */
        if (P[2].Visible == 1) {
            if (P[2].Lado == 1) {
                draw_trans_sprite(bufferx, P2_Sombra_Aux, (P[2].x*2+ShakeTemp2*2)-P[2].XAlign*2 - cam_x,
                                  AlturaPiso*2-P2_Sombra_Aux->h+P[2].ConstanteY/3 - cam_y);
            }
            if (P[2].Lado == -1) {
                draw_trans_sprite(bufferx, P2_Sombra_Aux, ((P[2].x*2+ShakeTemp2*2)-P[2].Spr->w)+P[2].XAlign*2 - cam_x,
                                  AlturaPiso*2-P2_Sombra_Aux->h+P[2].ConstanteY/3 - cam_y);
            }
        }
        /* sombra <P1> no bufferx */
        if (P[1].Visible == 1) {
            if (P[1].Lado == 1) {
                draw_trans_sprite(bufferx, P1_Sombra_Aux, (P[1].x*2+ShakeTemp1*2)-P[1].XAlign*2 - cam_x,
                                  AlturaPiso*2-P1_Sombra_Aux->h+P[1].ConstanteY/3 - cam_y);
            }
            if (P[1].Lado == -1) {
                draw_trans_sprite(bufferx, P1_Sombra_Aux, ((P[1].x*2+ShakeTemp1*2)-P[1].Spr->w)+P[1].XAlign*2 - cam_x,
                                  AlturaPiso*2-P1_Sombra_Aux->h+P[1].ConstanteY/3 - cam_y);
            }
        }
        solid_mode();
    }

    static int p1_flip_cache = -1;
    static int p2_flip_cache = -1;
    static int fb1_flip_cache = -1;
    static int fb2_flip_cache = -1;

    for (int indp = 0; indp <= 1; indp++) {
        /* <P2> desenhado no bufferx (ou na lista GPU) */
        if (P[2].Visible == 1 && P[2].Spr) {
            if (P[2].Prioridade == indp) {
                const int flip2 = P[2].Flipped;
                int dx2;
                int dy2 = P[2].y*2-P[2].YAlign*2 - cam_y;
                BITMAP *spr2 = P[2].Spr;
                if (flip2) {
                    ensure_hflip_index(P2_Spr_Aux, P[2].Spr, P[2].SprCacheIndex, &p2_flip_cache);
                    spr2 = P2_Spr_Aux;
                    dx2 = ((P[2].x*2+ShakeTemp2*2)-P[2].Spr->w)+P[2].XAlign*2 - cam_x;
                } else {
                    dx2 = (P[2].x*2+ShakeTemp2*2)-P[2].XAlign*2 - cam_x;
                }
                if (Present_UseGpuStage) {
                    if (Present_GpuSpriteCount < PLATFORM_GPU_SPRITE_SLOTS && spr2) {
                        PlatformGpuSprite *gs = &Present_GpuSprites[Present_GpuSpriteCount++];
                        gs->bmp = spr2;
                        gs->slot = 1;
                        gs->cache_key = P[2].SprCacheIndex + (flip2 ? 10000 : 0);
                        gs->x = dx2;
                        gs->y = dy2;
                        gs->flip_h = 0;
                        gs->visible = 1;
                    }
                } else {
                    draw_sprite(bufferx, spr2, dx2, dy2);
                }
            }
        }

        /* <P1> desenhado no bufferx (ou na lista GPU) */
        if (P[1].Visible == 1 && P[1].Spr) {
            if (P[1].Prioridade == indp) {
                const int flip1 = P[1].Flipped;
                int dx1;
                int dy1 = P[1].y*2-P[1].YAlign*2 - cam_y;
                BITMAP *spr1 = P[1].Spr;
                if (flip1) {
                    ensure_hflip_index(P1_Spr_Aux, P[1].Spr, P[1].SprCacheIndex, &p1_flip_cache);
                    spr1 = P1_Spr_Aux;
                    dx1 = ((P[1].x*2+ShakeTemp1*2)-P[1].Spr->w)+P[1].XAlign*2 - cam_x;
                } else {
                    dx1 = (P[1].x*2+ShakeTemp1*2)-P[1].XAlign*2 - cam_x;
                }
                if (Present_UseGpuStage) {
                    if (Present_GpuSpriteCount < PLATFORM_GPU_SPRITE_SLOTS && spr1) {
                        PlatformGpuSprite *gs = &Present_GpuSprites[Present_GpuSpriteCount++];
                        gs->bmp = spr1;
                        gs->slot = 0;
                        gs->cache_key = P[1].SprCacheIndex + (flip1 ? 10000 : 0);
                        gs->x = dx1;
                        gs->y = dy1;
                        gs->flip_h = 0;
                        gs->visible = 1;
                    }
                } else {
                    draw_sprite(bufferx, spr1, dx1, dy1);
                }
            }
        }
    }

    //Controle de Fireball´s
    for (int ind = 1; ind <= 2; ind++) {
        if (P[ind].QtdeMagias > 0) {
            //primeiro, encontra na TableAtlas o indexador correspondente a imagem que vai ser carregada
            carga = FindAtlasLine(ind, Fireball[ind].State, Fireball[ind].IndexAnim);
            if (carga < 0) {
                carga = 0;
            }
            //blit apenas quando o frame da fireball muda
            if (carga != Fireball[ind].SprCacheIndex) {
                if (P[ind].SprAtlas[carga] && Fireball[ind].Spr) {
                    blit(P[ind].SprAtlas[carga], Fireball[ind].Spr, 0, 0, 0, 0, P[ind].SprAtlas[carga]->w,
                         P[ind].SprAtlas[carga]->h);
                    Fireball[ind].SprCacheIndex = carga;
                }
            }
            if (P[ind].SprAtlas[carga] && Fireball[ind].Spr) {
                Fireball[ind].Spr->w = P[ind].SprAtlas[carga]->w;
                Fireball[ind].Spr->h = P[ind].SprAtlas[carga]->h;
            }
        }

        if (Fireball[ind].Ativa >= PROJECTILE_FLIGHT) {
            //desenha a Fireball na tela (bufferx ou GPU)
            if (Fireball[ind].Spr) {
                const int fb_x = (Fireball[ind].x*2)-Fireball[ind].XAlign*2 - cam_x;
                const int fb_y = Fireball[ind].y*2-Fireball[ind].YAlign*2 - cam_y;
                const int fb_flip = (Fireball[ind].Direcao == -1);
                BITMAP *fb_spr = Fireball[ind].Spr;
                if (fb_flip) {
                    int *fc = (ind == 1) ? &fb1_flip_cache : &fb2_flip_cache;
                    ensure_hflip_index(ED_Spr_Aux, Fireball[ind].Spr, Fireball[ind].SprCacheIndex + ind * 1000, fc);
                    fb_spr = ED_Spr_Aux;
                }
                if (Present_UseGpuStage) {
                    if (Present_GpuSpriteCount < PLATFORM_GPU_SPRITE_SLOTS && fb_spr) {
                        PlatformGpuSprite *gs = &Present_GpuSprites[Present_GpuSpriteCount++];
                        gs->bmp = fb_spr;
                        gs->slot = (ind == 1) ? 2 : 3;
                        gs->cache_key = Fireball[ind].SprCacheIndex + ind * 1000 + (fb_flip ? 10000 : 0);
                        gs->x = fb_x;
                        gs->y = fb_y;
                        gs->flip_h = 0;
                        gs->visible = 1;
                    }
                } else {
                    draw_sprite(bufferx, fb_spr, fb_x, fb_y);
                }
            }
        }
    }

    //desenha / anima hitboxes

    if (Qtde_HitBox > 0) {
        for (int ind = 1; ind <= Qtde_HitBox; ind++) {
            if (HitSpark[ind].IndexAnim == 0) {
                if (frame_count > HitSpark[ind].StartFrame + HitSpark[ind].FrameTime) {
                    HitSpark[ind].IndexAnim++;
                    HitSpark[ind].StartFrame = frame_count;
                }
            }
            if (HitSpark[ind].IndexAnim == 1) {
                if (frame_count > HitSpark[ind].StartFrame + HitSpark[ind].FrameTime) {
                    HitSpark[ind].IndexAnim++;
                    HitSpark[ind].StartFrame = frame_count;
                }
            }
            if (HitSpark[ind].IndexAnim == 2) {
                if (frame_count > HitSpark[ind].StartFrame + HitSpark[ind].FrameTime) {
                    HitSpark[ind].IndexAnim++;
                    HitSpark[ind].StartFrame = frame_count;
                }
            }
            if (HitSpark[ind].IndexAnim == 3) {
                if (frame_count > HitSpark[ind].StartFrame + HitSpark[ind].FrameTime) {
                    HitSpark[ind].IndexAnim++;
                    HitSpark[ind].StartFrame = frame_count;
                }
            }
            if (HitSpark[ind].IndexAnim == 4) {
                if (frame_count > HitSpark[ind].StartFrame + HitSpark[ind].FrameTime) {
                    HitSpark[ind].IndexAnim++;
                    HitSpark[ind].StartFrame = frame_count;
                }
            }
            if (HitSpark[ind].IndexAnim == 5) {
                if (frame_count > HitSpark[ind].StartFrame + HitSpark[ind].FrameTime) {
                    HitSpark[ind].IndexAnim++;
                    HitSpark[ind].StartFrame = frame_count;
                }
            }
            if (HitSpark[ind].IndexAnim == 6) {
                Qtde_HitBox--;
            }

            if (HitSpark[ind].Type == 991 && HitSpark[ind].IndexAnim == 0) { HitSpark_Aux = spr991_00; }
            if (HitSpark[ind].Type == 991 && HitSpark[ind].IndexAnim == 1) { HitSpark_Aux = spr991_01; }
            if (HitSpark[ind].Type == 991 && HitSpark[ind].IndexAnim == 2) { HitSpark_Aux = spr991_02; }
            if (HitSpark[ind].Type == 991 && HitSpark[ind].IndexAnim == 3) { HitSpark_Aux = spr991_03; }
            if (HitSpark[ind].Type == 991 && HitSpark[ind].IndexAnim == 4) { HitSpark_Aux = spr991_04; }
            if (HitSpark[ind].Type == 991 && HitSpark[ind].IndexAnim == 5) { HitSpark_Aux = spr991_05; }
            if (HitSpark[ind].Type == 992 && HitSpark[ind].IndexAnim == 0) { HitSpark_Aux = spr992_00; }
            if (HitSpark[ind].Type == 992 && HitSpark[ind].IndexAnim == 1) { HitSpark_Aux = spr992_01; }
            if (HitSpark[ind].Type == 992 && HitSpark[ind].IndexAnim == 2) { HitSpark_Aux = spr992_02; }
            if (HitSpark[ind].Type == 992 && HitSpark[ind].IndexAnim == 3) { HitSpark_Aux = spr992_03; }
            if (HitSpark[ind].Type == 992 && HitSpark[ind].IndexAnim == 4) { HitSpark_Aux = spr992_04; }
            if (HitSpark[ind].Type == 992 && HitSpark[ind].IndexAnim == 5) { HitSpark_Aux = spr992_05; }
            if (HitSpark[ind].Type == 993 && HitSpark[ind].IndexAnim == 0) { HitSpark_Aux = spr993_00; }
            if (HitSpark[ind].Type == 993 && HitSpark[ind].IndexAnim == 1) { HitSpark_Aux = spr993_01; }
            if (HitSpark[ind].Type == 993 && HitSpark[ind].IndexAnim == 2) { HitSpark_Aux = spr993_02; }
            if (HitSpark[ind].Type == 993 && HitSpark[ind].IndexAnim == 3) { HitSpark_Aux = spr993_03; }
            if (HitSpark[ind].Type == 993 && HitSpark[ind].IndexAnim == 4) { HitSpark_Aux = spr993_04; }
            if (HitSpark[ind].Type == 993 && HitSpark[ind].IndexAnim == 5) { HitSpark_Aux = spr993_05; }
            if (HitSpark[ind].Type == 994 && HitSpark[ind].IndexAnim == 0) { HitSpark_Aux = spr994_00; }
            if (HitSpark[ind].Type == 994 && HitSpark[ind].IndexAnim == 1) { HitSpark_Aux = spr994_01; }
            if (HitSpark[ind].Type == 994 && HitSpark[ind].IndexAnim == 2) { HitSpark_Aux = spr994_02; }
            if (HitSpark[ind].Type == 994 && HitSpark[ind].IndexAnim == 3) { HitSpark_Aux = spr994_03; }
            if (HitSpark[ind].Type == 994 && HitSpark[ind].IndexAnim == 4) { HitSpark_Aux = spr994_04; }
            if (HitSpark[ind].Type == 994 && HitSpark[ind].IndexAnim == 5) { HitSpark_Aux = spr994_05; }

            static BITMAP *spark_src_cache = NULL;
            if (HitSpark_Aux && HitSparkspr && spark_src_cache != HitSpark_Aux) {
                clear_to_color(HitSparkspr, makecol(255, 0, 255));
                stretch_blit(HitSpark_Aux, HitSparkspr, 0, 0, HitSpark_Aux->w, HitSpark_Aux->h, 0, 0,
                             HitSpark_Aux->w * 2, HitSpark_Aux->h * 2);
                HitSparkspr->w = HitSpark_Aux->w * 2;
                HitSparkspr->h = HitSpark_Aux->h * 2;
                spark_src_cache = HitSpark_Aux;
            }
            if (HitSparkspr && HitSpark_Aux) {
                draw_sprite(bufferx, HitSparkspr, HitSpark[ind].x+HitSpark[ind].XAlign*2 - cam_x,
                            HitSpark[ind].y+HitSpark[ind].YAlign*2 - cam_y);
            }
        }
    }

    if (Draw_Box == 1) {
        draw_player_chboxes(bufferx, 1, cam_x, cam_y, 0);
        draw_player_chboxes(bufferx, 2, cam_x, cam_y, 0);
    }

    if (Draw_Box == 1) {
        drawing_mode(DRAW_MODE_TRANS, 0, 0, 0);
        set_trans_blender(0, 0, 0, 77);
        draw_player_chboxes(bufferx, 1, cam_x, cam_y, 1);
        draw_player_chboxes(bufferx, 2, cam_x, cam_y, 1);
        drawing_mode(DRAW_MODE_SOLID, 0, 0, 0);
    }


    if (Draw_Debug == 1) {
        line(bufferx, 0, AlturaPiso*2 - cam_y, bufferx->w, AlturaPiso*2 - cam_y, makecol(020,020,020));
        circlefill(bufferx, P[1].x*2 - cam_x, P[1].y*2 - cam_y, 3, makecol(000,000,000));
        circlefill(bufferx, P[1].x*2 - cam_x, P[1].y*2 - cam_y, 1, makecol(255,255,255));
        circlefill(bufferx, P[2].x*2 - cam_x, P[2].y*2 - cam_y, 3, makecol(000,000,000));
        circlefill(bufferx, P[2].x*2 - cam_x, P[2].y*2 - cam_y, 1, makecol(255,255,255));
        textprintf_centre_ex(bufferx, font_debug, MeioDaTela * 2 - cam_x + 1, AlturaPiso * 2 - cam_y - 20 + 1, makecol(000, 000, 000),
                             -1, "%i", abs(P[1].x - P[2].x));
        textprintf_centre_ex(bufferx, font_debug, MeioDaTela * 2 - cam_x, AlturaPiso * 2 - cam_y - 20, makecol(255, 255, 255), -1, "%i",
                             abs(P[1].x - P[2].x));
        circlefill(bufferx, MeioDaTela*2 - cam_x, AlturaPiso*2 - cam_y, 3, makecol(255,000,000));
        circlefill(bufferx, MeioDaTela*2 - cam_x, AlturaPiso*2 - cam_y, 1, makecol(255,255,255));
    }

    /*
                // debug de Spark´s
                if(Qtde_HitBox>0){
                textprintf_centre_ex(LayerHUD, font_debug, 320,  50, makecol(255,255,255), -1, "HitSpark[1].x: %i", HitSpark[1].x);
                textprintf_centre_ex(LayerHUD, font_debug, 320,  60, makecol(255,255,255), -1, "HitSpark[1].y: %i", HitSpark[1].y);
                circlefill (bufferx, HitSpark[1].x, HitSpark[1].y, 5, makecol(000,000,255));
                circlefill (bufferx, HitSpark[1].x, HitSpark[1].y, 3, makecol(255,255,255));
                rect(bufferx, (HitSpark[1].x-HitSpark[1].XAlign*2) - cam_x, (HitSpark[1].y-HitSpark[1].YAlign*2) - cam_y, (HitSpark[1].x+HitSpark[1].XAlign*2) - cam_x, (HitSpark[1].y+HitSpark[1].YAlign*2) - cam_y, 0);
                }
            */

    /////////////////////////////////
    // DESENHA BUFFERX em LAYERHUD //
    /////////////////////////////////

    /* Same-size camera: draw the HUD onto bufferx and skip the second full copy.
     * GPU path keeps LayerHUDa as a transparent overlay (sparks + HUD). */
    if (Present_UseGpuStage) {
        gameplay_release_hud_alias();
        blit(bufferx, LayerHUDa, 0, 0, 0, 0, cam_w, cam_h);
    } else if (cam_w == LayerHUDa->w && cam_h == LayerHUDa->h) {
        gameplay_alias_hud();
    } else {
        gameplay_release_hud_alias();
        stretch_blit(bufferx, LayerHUDa, 0, 0, cam_w, cam_h, 0, 0, LayerHUDa->w, LayerHUDa->h);
    }
}

static void gameplay_frame_overlay(void) {
    /////////////////////////////////////////////////////////////////////////////
    // DEBUG --------------------------------------------------------------[**08]
    /////////////////////////////////////////////////////////////////////////////

    // DEBUG DICAS DE CODIGO --------------------------------------------------------------------------------------------------------------------------
    // exibir um numero inteiro -> textprintf_centre_ex(LayerHUDa, font_debug, 320,  50, makecol(255,255,255), -1, "Texto: %i", variavel_int);
    // exibir um texto / string -> textprintf_centre_ex(LayerHUDa, font_debug, 320,  60, makecol(255,255,255), -1, "Texto: %s", variavel_char);
    // exibir caixa de mensagem -> allegro_message("SUA MENSAGEM AQUI!");
    // exibir caixa de mensagem c/ variaveis numero inteiro -> allegro_message("SUA MENSAGEM AQUI! x: %i y: %i", variavelx, variavely);
    //-------------------------------------------------------------------------------------------------------------------------------------------------

    /*
                //DEBUG TABLEATLAS
                //Use as teclas + e - para visualizar a TableAtlas do P1
                if (key[KEY_PLUS_PAD]) { navAtlas++; if(navAtlas>P[1].TotalDeImagensUtilizadas){navAtlas=P[1].TotalDeImagensUtilizadas;} }
                if (key[KEY_MINUS_PAD]) { navAtlas--; if(navAtlas<0) {navAtlas=0;} }
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 0, 0xff0000, -1, "[%i][%i]", P[1].TableAtlas[navAtlas].state, P[1].TableAtlas[navAtlas].anim);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 1, 0xffffff, -1, "NUM_IMG: %i",	P[1].TableAtlas[navAtlas].image);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 2, 0xffffff, -1, "Frame_Time: %i",	P[1].TableAtlas[navAtlas].frame_time);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 3, 0xffffff, -1, "XAlign: %i, YAlign: %i",	P[1].TableAtlas[navAtlas].x_align, P[1].TableAtlas[navAtlas].y_align);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 4, 0xffffff, -1, "X: %i, Y: %i",	P[1].TableAtlas[navAtlas].x, P[1].TableAtlas[navAtlas].y);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 5, 0xffffff, -1, "VSpeed: %i, HSpeed: %i",	P[1].TableAtlas[navAtlas].vspeed, P[1].TableAtlas[navAtlas].hspeed);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 6, 0xffffff, -1, "Gravity: %i, Friction: %i",	P[1].TableAtlas[navAtlas].gravity, P[1].TableAtlas[navAtlas].friction);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 7, 0xffffff, -1, "EnergyChange: %i, SpecialChange: %i",	P[1].TableAtlas[navAtlas].energy_change, P[1].TableAtlas[navAtlas].special_change);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 8, 0xffffff, -1, "Visible: %i, RoomLimit: %i",	P[1].TableAtlas[navAtlas].visible, P[1].TableAtlas[navAtlas].room_limit);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15* 9, 0xffffff, -1, "HitType: %i, ChangeState: %i",	P[1].TableAtlas[navAtlas].hit_type, P[1].TableAtlas[navAtlas].change_state);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15*10, 0xffffff, -1, "Freeze: %i, Color: %i",	P[1].TableAtlas[navAtlas].freeze, P[1].TableAtlas[navAtlas].color);
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15*11, 0xffffff, -1, "HitStack: %i",	P[1].TableAtlas[navAtlas].hit_stack);

                if (strcmp (P[1].HitStack,"Multi")==0){	textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15*15, 0xffffff, -1, "P[1].HitStack: MULTI");	}
                if (strcmp (P[1].HitStack,"Single")==0){ textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15*15, 0xffffff, -1, "P[1].HitStack: SINGLE"); }
                textprintf_centre_ex(LayerHUDa, font_debug, 320, 50+15*17, 0xffffff, -1, "AHitP1: %i", AHitP1);
            */

    //mostra a lista de especiais na tela
    if (Draw_Debug == 1) {
        for (int indp = 1; indp <= 2; indp++) {
            for (int ind2 = 0; ind2 <= 9; ind2++) {
                for (int ind1 = 1; ind1 <= 16; ind1++) {
                    int espacamentox = 20;
                    int espacamentoy = 20;
                    int mxalign = 70;
                    int myalign = 50;
                    int correcao;
                    if (indp == 2) {
                        correcao = 480;
                        espacamentox = espacamentox * -1;
                    } else { correcao = 0; }
                    if (indp == 1) {
                        if (P[indp].Special_Inputs[ind2][ind1] == 8) {
                            draw_sprite(LayerHUDa, spr_input_0, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 9) {
                            draw_sprite(LayerHUDa, spr_input_1, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 6) {
                            draw_sprite(LayerHUDa, spr_input_2, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 3) {
                            draw_sprite(LayerHUDa, spr_input_3, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 2) {
                            draw_sprite(LayerHUDa, spr_input_4, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 1) {
                            draw_sprite(LayerHUDa, spr_input_5, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 4) {
                            draw_sprite(LayerHUDa, spr_input_6, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 7) {
                            draw_sprite(LayerHUDa, spr_input_7, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -1) {
                            draw_sprite(LayerHUDa, spr_input_8, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -2) {
                            draw_sprite(LayerHUDa, spr_input_9, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -3) {
                            draw_sprite(LayerHUDa, spr_input_10, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -4) {
                            draw_sprite(LayerHUDa, spr_input_11, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -5) {
                            draw_sprite(LayerHUDa, spr_input_12, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -6) {
                            draw_sprite(LayerHUDa, spr_input_13, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -7) {
                            draw_sprite(LayerHUDa, spr_input_16, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -8) {
                            draw_sprite(LayerHUDa, spr_input_17, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                    }
                    if (indp == 2) {
                        if (P[indp].Special_Inputs[ind2][ind1] == 8) {
                            draw_sprite(LayerHUDa, spr_input_0, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 7) {
                            draw_sprite(LayerHUDa, spr_input_1, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 4) {
                            draw_sprite(LayerHUDa, spr_input_2, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 1) {
                            draw_sprite(LayerHUDa, spr_input_3, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 2) {
                            draw_sprite(LayerHUDa, spr_input_4, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 3) {
                            draw_sprite(LayerHUDa, spr_input_5, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 6) {
                            draw_sprite(LayerHUDa, spr_input_6, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == 9) {
                            draw_sprite(LayerHUDa, spr_input_7, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -1) {
                            draw_sprite(LayerHUDa, spr_input_8, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -2) {
                            draw_sprite(LayerHUDa, spr_input_9, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -3) {
                            draw_sprite(LayerHUDa, spr_input_10, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -4) {
                            draw_sprite(LayerHUDa, spr_input_11, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -5) {
                            draw_sprite(LayerHUDa, spr_input_12, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -6) {
                            draw_sprite(LayerHUDa, spr_input_13, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -7) {
                            draw_sprite(LayerHUDa, spr_input_16, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                        if (P[indp].Special_Inputs[ind2][ind1] == -8) {
                            draw_sprite(LayerHUDa, spr_input_17, mxalign+ind1*espacamentox+correcao,
                                        myalign+ind2*espacamentoy);
                        }
                    }
                }
            }
        }
    }

    //FrameData//
    if (op_ShowFrameData == 1) {
        //inicializacao
        rectfill(LayerHUDa, 10, 10, 630, 140, makecol(040,040,040)); //fundo
        FightFrameData frame_data[2];
        desktop_combat_read_frame_data(1, &frame_data[0]);
        desktop_combat_read_frame_data(2, &frame_data[1]);
        FD_P1_Startup = frame_data[0].startup;
        FD_P1_Active = frame_data[0].active;
        FD_P1_Recovery = frame_data[0].recovery;
        FD_P2_Startup = frame_data[1].startup;
        FD_P2_Active = frame_data[1].active;
        FD_P2_Recovery = frame_data[1].recovery;
        int FD_P1_MovFramesTot = FD_P1_Startup + FD_P1_Active + FD_P1_Recovery;
        int FD_P2_MovFramesTot = FD_P2_Startup + FD_P2_Active + FD_P2_Recovery;

        //define o status do P1
        if (frame_count - P[1].MovStartFrame < FD_P1_Startup) { FD_P1_Status = 1; }
        if (((frame_count - P[1].MovStartFrame) >= FD_P1_Startup) && (
                (frame_count - P[1].MovStartFrame) < FD_P1_MovFramesTot - FD_P1_Recovery)) { FD_P1_Status = 2; }
        if (frame_count - P[1].MovStartFrame >= FD_P1_MovFramesTot - FD_P1_Recovery) { FD_P1_Status = 3; }
        if (frame_count - P[1].MovStartFrame >= FD_P1_MovFramesTot) {
            FD_P1_Status = 0;
            FD_P1_Startup = 0;
            FD_P1_Active = 0;
            FD_P1_Recovery = 0;
            FD_P1_MovFramesTot = 0;
        }
        //desenha retangulos: Startup P1
        if (FD_P1_Status == 1) {
            for (int ind = 0; ind <= FD_P1_Startup - 1; ind++) {
                if ((frame_count - P[1].MovStartFrame) >= ind) {
                    rectfill(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(000,255,000)); //verde
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 51, makecol(050, 050, 050), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 51, makecol(050, 050, 050), -1, "%d", ind + 1);
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 50, makecol(255, 255, 255), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 50, makecol(255, 255, 255), -1, "%d", ind + 1);
                }
                rect(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(255,255,255));
            }
        }
        //desenha retangulos: Active P1
        if (FD_P1_Status == 2) {
            for (int ind = 0; ind <= FD_P1_Active - 1; ind++) {
                if ((frame_count - P[1].MovStartFrame - FD_P1_Startup) >= ind) {
                    rectfill(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(255,000,000)); //vermelho
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 51, makecol(050, 050, 050), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 51, makecol(050, 050, 050), -1, "%d", ind + 1);
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 50, makecol(255, 255, 255), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 50, makecol(255, 255, 255), -1, "%d", ind + 1);
                }
                rect(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(255,255,255));
            }
        }
        //desenha retangulos: Recovery P1
        if (FD_P1_Status == 3) {
            for (int ind = 0; ind <= FD_P1_Recovery - 1; ind++) {
                if ((frame_count - P[1].MovStartFrame - FD_P1_Startup - FD_P1_Active) >= ind) {
                    rectfill(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(255,255,000)); //amarelo
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 51, makecol(050, 050, 050), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 51, makecol(050, 050, 050), -1, "%d", ind + 1);
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 50, makecol(255, 255, 255), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 50, makecol(255, 255, 255), -1, "%d", ind + 1);
                }
                rect(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(255,255,255));
            }
        }

        //define o status do P2
        if (frame_count - P[2].MovStartFrame < FD_P2_Startup) { FD_P2_Status = 1; }
        if (((frame_count - P[2].MovStartFrame) >= FD_P2_Startup) && (
                (frame_count - P[2].MovStartFrame) < FD_P2_MovFramesTot - FD_P2_Recovery)) { FD_P2_Status = 2; }
        if (frame_count - P[2].MovStartFrame >= FD_P2_MovFramesTot - FD_P2_Recovery) { FD_P2_Status = 3; }
        if (frame_count - P[2].MovStartFrame >= FD_P2_MovFramesTot) {
            FD_P2_Status = 0;
            FD_P2_Startup = 0;
            FD_P2_Active = 0;
            FD_P2_Recovery = 0;
            FD_P2_MovFramesTot = 0;
        }
        //desenha retangulos: Startup P2
        if (FD_P2_Status == 1) {
            for (int ind = 0; ind <= FD_P2_Startup - 1; ind++) {
                if ((frame_count - P[2].MovStartFrame) >= ind) {
                    rectfill(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(000,255,000)); //verde
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 66, makecol(050, 050, 050), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 66, makecol(050, 050, 050), -1, "%d", ind + 1);
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 65, makecol(255, 255, 255), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 65, makecol(255, 255, 255), -1, "%d", ind + 1);
                }
                rect(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(255,255,255));
            }
        }
        //desenha retangulos: Active P2
        if (FD_P2_Status == 2) {
            for (int ind = 0; ind <= FD_P2_Active - 1; ind++) {
                if ((frame_count - P[2].MovStartFrame - FD_P2_Startup) >= ind) {
                    rectfill(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(255,000,000)); //vermelho
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 66, makecol(050, 050, 050), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 66, makecol(050, 050, 050), -1, "%d", ind + 1);
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 65, makecol(255, 255, 255), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 65, makecol(255, 255, 255), -1, "%d", ind + 1);
                }
                rect(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(255,255,255));
            }
        }
        //desenha retangulos: Recovery P2
        if (FD_P2_Status == 3) {
            for (int ind = 0; ind <= FD_P2_Recovery - 1; ind++) {
                if ((frame_count - P[2].MovStartFrame - FD_P2_Startup - FD_P2_Active) >= ind) {
                    rectfill(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(255,255,000)); //amarelo
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 66, makecol(050, 050, 050), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 88 + ind * 15, 66, makecol(050, 050, 050), -1, "%d", ind + 1);
                }
                if (ind < 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 65, makecol(255, 255, 255), -1, "0%d", ind + 1);
                }
                if (ind >= 9) {
                    textprintf_ex(LayerHUDa, font_10, 87 + ind * 15, 65, makecol(255, 255, 255), -1, "%d", ind + 1);
                }
                rect(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(255,255,255));
            }
        }

        //desenha moldura grande
        for (int ind = 0; ind <= 30; ind++) {
            rect(LayerHUDa, 86+ 15*ind, 50, 86+ 15+15*ind, 50+15, makecol(255,255,255));
            rect(LayerHUDa, 86+ 15*ind, 65, 86+ 15+15*ind, 65+15, makecol(255,255,255));
        }

        //exibe o status
        //txt sombra P1
        if (FD_P1_Status == 0) { textprintf_ex(LayerHUDa, font_10, 88, 81, makecol(0, 0, 0), -1, "P1 STATUS: ---"); }
        if (FD_P1_Status == 1) {
            textprintf_ex(LayerHUDa, font_10, 88, 81, makecol(0, 0, 0), -1, "P1 STATUS: STARTUP");
        }
        if (FD_P1_Status == 2) { textprintf_ex(LayerHUDa, font_10, 88, 81, makecol(0, 0, 0), -1, "P1 STATUS: ACTIVE"); }
        if (FD_P1_Status == 3) {
            textprintf_ex(LayerHUDa, font_10, 88, 81, makecol(0, 0, 0), -1, "P1 STATUS: RECOVERY");
        }
        textprintf_ex(LayerHUDa, font_10, 88, 91, makecol(0, 0, 0), -1, "P1_Startup: %d", FD_P1_Startup);
        textprintf_ex(LayerHUDa, font_10, 88, 101, makecol(0, 0, 0), -1, "P1_Active: %d", FD_P1_Active);
        textprintf_ex(LayerHUDa, font_10, 88, 111, makecol(0, 0, 0), -1, "P1_Recovery: %d", FD_P1_Recovery);
        textprintf_ex(LayerHUDa, font_10, 88, 121, makecol(0, 0, 0), -1, "P1_FramesTot: %d", FD_P1_MovFramesTot);
        //txt P1
        if (FD_P1_Status == 0) {
            textprintf_ex(LayerHUDa, font_10, 87, 80, makecol(255, 255, 255), -1, "P1 STATUS: ---");
        }
        if (FD_P1_Status == 1) {
            textprintf_ex(LayerHUDa, font_10, 87, 80, makecol(255, 255, 255), -1, "P1 STATUS: STARTUP");
        }
        if (FD_P1_Status == 2) {
            textprintf_ex(LayerHUDa, font_10, 87, 80, makecol(255, 255, 255), -1, "P1 STATUS: ACTIVE");
        }
        if (FD_P1_Status == 3) {
            textprintf_ex(LayerHUDa, font_10, 87, 80, makecol(255, 255, 255), -1, "P1 STATUS: RECOVERY");
        }
        textprintf_ex(LayerHUDa, font_10, 87, 90, makecol(255, 255, 255), -1, "P1_Startup: %d", FD_P1_Startup);
        textprintf_ex(LayerHUDa, font_10, 87, 100, makecol(255, 255, 255), -1, "P1_Active: %d", FD_P1_Active);
        textprintf_ex(LayerHUDa, font_10, 87, 110, makecol(255, 255, 255), -1, "P1_Recovery: %d", FD_P1_Recovery);
        textprintf_ex(LayerHUDa, font_10, 87, 120, makecol(255, 255, 255), -1, "P1_FramesTot: %d", FD_P1_MovFramesTot);
        //txt sombra P2
        if (FD_P2_Status == 0) { textprintf_ex(LayerHUDa, font_10, 448, 81, makecol(0, 0, 0), -1, "P2 STATUS: ---"); }
        if (FD_P2_Status == 1) {
            textprintf_ex(LayerHUDa, font_10, 448, 81, makecol(0, 0, 0), -1, "P2 STATUS: STARTUP");
        }
        if (FD_P2_Status == 2) {
            textprintf_ex(LayerHUDa, font_10, 448, 81, makecol(0, 0, 0), -1, "P2 STATUS: ACTIVE");
        }
        if (FD_P2_Status == 3) {
            textprintf_ex(LayerHUDa, font_10, 448, 81, makecol(0, 0, 0), -1, "P2 STATUS: RECOVERY");
        }
        textprintf_ex(LayerHUDa, font_10, 448, 91, makecol(0, 0, 0), -1, "P2_Startup: %d", FD_P2_Startup);
        textprintf_ex(LayerHUDa, font_10, 448, 101, makecol(0, 0, 0), -1, "P2_Active: %d", FD_P2_Active);
        textprintf_ex(LayerHUDa, font_10, 448, 111, makecol(0, 0, 0), -1, "P2_Recovery: %d", FD_P2_Recovery);
        textprintf_ex(LayerHUDa, font_10, 448, 121, makecol(0, 0, 0), -1, "P2_FramesTot: %d", FD_P2_MovFramesTot);
        //txt P2
        if (FD_P2_Status == 0) {
            textprintf_ex(LayerHUDa, font_10, 447, 80, makecol(255, 255, 255), -1, "P2 STATUS: ---");
        }
        if (FD_P2_Status == 1) {
            textprintf_ex(LayerHUDa, font_10, 447, 80, makecol(255, 255, 255), -1, "P2 STATUS: STARTUP");
        }
        if (FD_P2_Status == 2) {
            textprintf_ex(LayerHUDa, font_10, 447, 80, makecol(255, 255, 255), -1, "P2 STATUS: ACTIVE");
        }
        if (FD_P2_Status == 3) {
            textprintf_ex(LayerHUDa, font_10, 447, 80, makecol(255, 255, 255), -1, "P2 STATUS: RECOVERY");
        }
        textprintf_ex(LayerHUDa, font_10, 447, 90, makecol(255, 255, 255), -1, "P2_Startup: %d", FD_P2_Startup);
        textprintf_ex(LayerHUDa, font_10, 447, 100, makecol(255, 255, 255), -1, "P2_Active: %d", FD_P2_Active);
        textprintf_ex(LayerHUDa, font_10, 447, 110, makecol(255, 255, 255), -1, "P2_Recovery: %d", FD_P2_Recovery);
        textprintf_ex(LayerHUDa, font_10, 447, 120, makecol(255, 255, 255), -1, "P2_FramesTot: %d", FD_P2_MovFramesTot);
    } //<-end ShowFrameData

    //Nomes dos Personagens ingame — baked until the display name changes
    {
        static BITMAP *hud_names = NULL;
        static char cached_n1[50] = "";
        static char cached_n2[50] = "";
        if (!hud_names) {
            hud_names = create_bitmap(640, 32);
        }
        if (hud_names && (strcmp(cached_n1, P[1].Name_Display) != 0 || strcmp(cached_n2, P[2].Name_Display) != 0)) {
            strncpy(cached_n1, P[1].Name_Display, sizeof(cached_n1) - 1);
            cached_n1[sizeof(cached_n1) - 1] = '\0';
            strncpy(cached_n2, P[2].Name_Display, sizeof(cached_n2) - 1);
            cached_n2[sizeof(cached_n2) - 1] = '\0';
            clear_to_color(hud_names, makecol(255, 0, 255));
            textprintf_ex(hud_names, font_debug, 49, 6, makecol(000, 000, 000), -1, "%s", P[1].Name_Display);
            textprintf_right_ex(hud_names, font_debug, 593, 6, makecol(000, 000, 000), -1, "%s", P[2].Name_Display);
            textprintf_ex(hud_names, font_debug, 47, 4, makecol(000, 000, 000), -1, "%s", P[1].Name_Display);
            textprintf_right_ex(hud_names, font_debug, 591, 4, makecol(000, 000, 000), -1, "%s", P[2].Name_Display);
            textprintf_ex(hud_names, font_debug, 47, 6, makecol(000, 000, 000), -1, "%s", P[1].Name_Display);
            textprintf_right_ex(hud_names, font_debug, 591, 6, makecol(000, 000, 000), -1, "%s", P[2].Name_Display);
            textprintf_ex(hud_names, font_debug, 49, 4, makecol(000, 000, 000), -1, "%s", P[1].Name_Display);
            textprintf_right_ex(hud_names, font_debug, 593, 4, makecol(000, 000, 000), -1, "%s", P[2].Name_Display);
            textprintf_ex(hud_names, font_debug, 48, 5, makecol(255, 255, 255), -1, "%s", P[1].Name_Display);
            textprintf_right_ex(hud_names, font_debug, 592, 5, makecol(255, 255, 255), -1, "%s", P[2].Name_Display);
        }
        if (hud_names) {
            draw_sprite(LayerHUDa, hud_names, 0, 20);
        }
    }

    if (Draw_Input == 1) {
        //INPUT SLOTS sombra
        if (P[1].bt_slot[1] > 0 || P[1].slot[1] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 71 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[1],
                                P[1].slot[1], P[1].bt_slot[1]);
        }
        if (P[1].bt_slot[2] > 0 || P[1].slot[2] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 91 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[2],
                                P[1].slot[2], P[1].bt_slot[2]);
        }
        if (P[1].bt_slot[3] > 0 || P[1].slot[3] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 111 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[3],
                                P[1].slot[3], P[1].bt_slot[3]);
        }
        if (P[1].bt_slot[4] > 0 || P[1].slot[4] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 131 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[4],
                                P[1].slot[4], P[1].bt_slot[4]);
        }
        if (P[1].bt_slot[5] > 0 || P[1].slot[5] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 151 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[5],
                                P[1].slot[5], P[1].bt_slot[5]);
        }
        if (P[1].bt_slot[6] > 0 || P[1].slot[6] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 171 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[6],
                                P[1].slot[6], P[1].bt_slot[6]);
        }
        if (P[1].bt_slot[7] > 0 || P[1].slot[7] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 191 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[7],
                                P[1].slot[7], P[1].bt_slot[7]);
        }
        if (P[1].bt_slot[8] > 0 || P[1].slot[8] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 211 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[8],
                                P[1].slot[8], P[1].bt_slot[8]);
        }
        if (P[1].bt_slot[9] > 0 || P[1].slot[9] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 231 + 20, makecol(000, 000, 000), -1, "[%i]", P[1].t_slot[9],
                                P[1].slot[9], P[1].bt_slot[9]);
        }
        if (P[1].bt_slot[10] > 0 || P[1].slot[10] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 251 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[10], P[1].slot[10], P[1].bt_slot[10]);
        }
        if (P[1].bt_slot[11] > 0 || P[1].slot[11] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 271 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[11], P[1].slot[11], P[1].bt_slot[11]);
        }
        if (P[1].bt_slot[12] > 0 || P[1].slot[12] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 291 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[12], P[1].slot[12], P[1].bt_slot[12]);
        }
        if (P[1].bt_slot[13] > 0 || P[1].slot[13] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 311 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[13], P[1].slot[13], P[1].bt_slot[13]);
        }
        if (P[1].bt_slot[14] > 0 || P[1].slot[14] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 331 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[14], P[1].slot[14], P[1].bt_slot[14]);
        }
        if (P[1].bt_slot[15] > 0 || P[1].slot[15] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 351 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[15], P[1].slot[15], P[1].bt_slot[15]);
        }
        if (P[1].bt_slot[16] > 0 || P[1].slot[16] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 38, 371 + 20, makecol(000, 000, 000), -1, "[%i]",
                                P[1].t_slot[16], P[1].slot[16], P[1].bt_slot[16]);
        }
        //INPUT SLOTS
        if (P[1].bt_slot[1] > 0 || P[1].slot[1] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 70 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[1],
                                P[1].slot[1], P[1].bt_slot[1]);
        }
        if (P[1].bt_slot[2] > 0 || P[1].slot[2] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 90 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[2],
                                P[1].slot[2], P[1].bt_slot[2]);
        }
        if (P[1].bt_slot[3] > 0 || P[1].slot[3] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 110 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[3],
                                P[1].slot[3], P[1].bt_slot[3]);
        }
        if (P[1].bt_slot[4] > 0 || P[1].slot[4] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 130 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[4],
                                P[1].slot[4], P[1].bt_slot[4]);
        }
        if (P[1].bt_slot[5] > 0 || P[1].slot[5] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 150 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[5],
                                P[1].slot[5], P[1].bt_slot[5]);
        }
        if (P[1].bt_slot[6] > 0 || P[1].slot[6] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 170 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[6],
                                P[1].slot[6], P[1].bt_slot[6]);
        }
        if (P[1].bt_slot[7] > 0 || P[1].slot[7] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 190 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[7],
                                P[1].slot[7], P[1].bt_slot[7]);
        }
        if (P[1].bt_slot[8] > 0 || P[1].slot[8] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 210 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[8],
                                P[1].slot[8], P[1].bt_slot[8]);
        }
        if (P[1].bt_slot[9] > 0 || P[1].slot[9] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 230 + 20, makecol(255, 255, 255), -1, "[%i]", P[1].t_slot[9],
                                P[1].slot[9], P[1].bt_slot[9]);
        }
        if (P[1].bt_slot[10] > 0 || P[1].slot[10] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 250 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[10], P[1].slot[10], P[1].bt_slot[10]);
        }
        if (P[1].bt_slot[11] > 0 || P[1].slot[11] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 270 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[11], P[1].slot[11], P[1].bt_slot[11]);
        }
        if (P[1].bt_slot[12] > 0 || P[1].slot[12] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 290 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[12], P[1].slot[12], P[1].bt_slot[12]);
        }
        if (P[1].bt_slot[13] > 0 || P[1].slot[13] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 310 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[13], P[1].slot[13], P[1].bt_slot[13]);
        }
        if (P[1].bt_slot[14] > 0 || P[1].slot[14] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 330 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[14], P[1].slot[14], P[1].bt_slot[14]);
        }
        if (P[1].bt_slot[15] > 0 || P[1].slot[15] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 350 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[15], P[1].slot[15], P[1].bt_slot[15]);
        }
        if (P[1].bt_slot[16] > 0 || P[1].slot[16] > 0) {
            textprintf_right_ex(LayerHUDa, font_debug, 37, 370 + 20, makecol(255, 255, 255), -1, "[%i]",
                                P[1].t_slot[16], P[1].slot[16], P[1].bt_slot[16]);
        }

        for (int i = 0; i <= 16; i++) {
            //Desenha slots usando sprites
            if (P[1].slot[i] == 8) { draw_sprite(LayerHUDa, spr_input_0, 40, 50+i*20+20); }
            if (P[1].slot[i] == 9) { draw_sprite(LayerHUDa, spr_input_1, 40, 50+i*20+20); }
            if (P[1].slot[i] == 6) { draw_sprite(LayerHUDa, spr_input_2, 40, 50+i*20+20); }
            if (P[1].slot[i] == 3) { draw_sprite(LayerHUDa, spr_input_3, 40, 50+i*20+20); }
            if (P[1].slot[i] == 2) { draw_sprite(LayerHUDa, spr_input_4, 40, 50+i*20+20); }
            if (P[1].slot[i] == 1) { draw_sprite(LayerHUDa, spr_input_5, 40, 50+i*20+20); }
            if (P[1].slot[i] == 4) { draw_sprite(LayerHUDa, spr_input_6, 40, 50+i*20+20); }
            if (P[1].slot[i] == 7) { draw_sprite(LayerHUDa, spr_input_7, 40, 50+i*20+20); }
            int a = P[1].bt_slot[i] % 10;
            int b = ((P[1].bt_slot[i] / 10) % 10) % 10;
            int c = ((((P[1].bt_slot[i] / 10) / 10) % 10) % 10) % 10;
            if (a != 0 || b != 0 || c != 0) {
                while (a == 0) {
                    a = b;
                    b = c;
                }
            }
            if (a == b && b == c) {
                b = 0;
                c = 0;
            }
            if (b == c) { c = 0; }
            if (a == 1) { draw_sprite(LayerHUDa, spr_input_8, 60+0*20, 50+i*20+20); }
            if (a == 2) { draw_sprite(LayerHUDa, spr_input_9, 60+0*20, 50+i*20+20); }
            if (a == 3) { draw_sprite(LayerHUDa, spr_input_10, 60+0*20, 50+i*20+20); }
            if (a == 4) { draw_sprite(LayerHUDa, spr_input_11, 60+0*20, 50+i*20+20); }
            if (a == 5) { draw_sprite(LayerHUDa, spr_input_12, 60+0*20, 50+i*20+20); }
            if (a == 6) { draw_sprite(LayerHUDa, spr_input_13, 60+0*20, 50+i*20+20); }
            if (a == 7) { draw_sprite(LayerHUDa, spr_input_14, 60+0*20, 50+i*20+20); }
            if (a == 8) { draw_sprite(LayerHUDa, spr_input_15, 60+0*20, 50+i*20+20); }
            if (b == 1) { draw_sprite(LayerHUDa, spr_input_8, 60+1*20, 50+i*20+20); }
            if (b == 2) { draw_sprite(LayerHUDa, spr_input_9, 60+1*20, 50+i*20+20); }
            if (b == 3) { draw_sprite(LayerHUDa, spr_input_10, 60+1*20, 50+i*20+20); }
            if (b == 4) { draw_sprite(LayerHUDa, spr_input_11, 60+1*20, 50+i*20+20); }
            if (b == 5) { draw_sprite(LayerHUDa, spr_input_12, 60+1*20, 50+i*20+20); }
            if (b == 6) { draw_sprite(LayerHUDa, spr_input_13, 60+1*20, 50+i*20+20); }
            if (b == 7) { draw_sprite(LayerHUDa, spr_input_14, 60+1*20, 50+i*20+20); }
            if (b == 8) { draw_sprite(LayerHUDa, spr_input_15, 60+1*20, 50+i*20+20); }
            if (c == 1) { draw_sprite(LayerHUDa, spr_input_8, 60+2*20, 50+i*20+20); }
            if (c == 2) { draw_sprite(LayerHUDa, spr_input_9, 60+2*20, 50+i*20+20); }
            if (c == 3) { draw_sprite(LayerHUDa, spr_input_10, 60+2*20, 50+i*20+20); }
            if (c == 4) { draw_sprite(LayerHUDa, spr_input_11, 60+2*20, 50+i*20+20); }
            if (c == 5) { draw_sprite(LayerHUDa, spr_input_12, 60+2*20, 50+i*20+20); }
            if (c == 6) { draw_sprite(LayerHUDa, spr_input_13, 60+2*20, 50+i*20+20); }
            if (c == 7) { draw_sprite(LayerHUDa, spr_input_14, 60+2*20, 50+i*20+20); }
            if (c == 8) { draw_sprite(LayerHUDa, spr_input_15, 60+2*20, 50+i*20+20); }
        }

        //INPUT SLOTS P2 sombra
        if (P[2].bt_slot[1] > 0 || P[2].slot[1] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 71 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[1],
                          P[2].slot[1], P[2].bt_slot[1]);
        }
        if (P[2].bt_slot[2] > 0 || P[2].slot[2] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 91 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[2],
                          P[2].slot[2], P[2].bt_slot[2]);
        }
        if (P[2].bt_slot[3] > 0 || P[2].slot[3] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 111 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[3],
                          P[2].slot[3], P[2].bt_slot[3]);
        }
        if (P[2].bt_slot[4] > 0 || P[2].slot[4] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 131 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[4],
                          P[2].slot[4], P[2].bt_slot[4]);
        }
        if (P[2].bt_slot[5] > 0 || P[2].slot[5] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 151 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[5],
                          P[2].slot[5], P[2].bt_slot[5]);
        }
        if (P[2].bt_slot[6] > 0 || P[2].slot[6] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 171 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[6],
                          P[2].slot[6], P[2].bt_slot[6]);
        }
        if (P[2].bt_slot[7] > 0 || P[2].slot[7] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 191 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[7],
                          P[2].slot[7], P[2].bt_slot[7]);
        }
        if (P[2].bt_slot[8] > 0 || P[2].slot[8] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 211 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[8],
                          P[2].slot[8], P[2].bt_slot[8]);
        }
        if (P[2].bt_slot[9] > 0 || P[2].slot[9] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 231 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[9],
                          P[2].slot[9], P[2].bt_slot[9]);
        }
        if (P[2].bt_slot[10] > 0 || P[2].slot[10] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 251 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[10],
                          P[2].slot[10], P[2].bt_slot[10]);
        }
        if (P[2].bt_slot[11] > 0 || P[2].slot[11] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 271 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[11],
                          P[2].slot[11], P[2].bt_slot[11]);
        }
        if (P[2].bt_slot[12] > 0 || P[2].slot[12] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 291 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[12],
                          P[2].slot[12], P[2].bt_slot[12]);
        }
        if (P[2].bt_slot[13] > 0 || P[2].slot[13] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 311 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[13],
                          P[2].slot[13], P[2].bt_slot[13]);
        }
        if (P[2].bt_slot[14] > 0 || P[2].slot[14] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 331 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[14],
                          P[2].slot[14], P[2].bt_slot[14]);
        }
        if (P[2].bt_slot[15] > 0 || P[2].slot[15] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 351 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[15],
                          P[2].slot[15], P[2].bt_slot[15]);
        }
        if (P[2].bt_slot[16] > 0 || P[2].slot[16] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 603, 371 + 20, makecol(000, 000, 000), -1, "[%i]", P[2].t_slot[16],
                          P[2].slot[16], P[2].bt_slot[16]);
        }
        //INPUT SLOTS P2
        if (P[2].bt_slot[1] > 0 || P[2].slot[1] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 70 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[1],
                          P[2].slot[1], P[2].bt_slot[1]);
        }
        if (P[2].bt_slot[2] > 0 || P[2].slot[2] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 90 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[2],
                          P[2].slot[2], P[2].bt_slot[2]);
        }
        if (P[2].bt_slot[3] > 0 || P[2].slot[3] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 110 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[3],
                          P[2].slot[3], P[2].bt_slot[3]);
        }
        if (P[2].bt_slot[4] > 0 || P[2].slot[4] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 130 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[4],
                          P[2].slot[4], P[2].bt_slot[4]);
        }
        if (P[2].bt_slot[5] > 0 || P[2].slot[5] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 150 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[5],
                          P[2].slot[5], P[2].bt_slot[5]);
        }
        if (P[2].bt_slot[6] > 0 || P[2].slot[6] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 170 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[6],
                          P[2].slot[6], P[2].bt_slot[6]);
        }
        if (P[2].bt_slot[7] > 0 || P[2].slot[7] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 190 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[7],
                          P[2].slot[7], P[2].bt_slot[7]);
        }
        if (P[2].bt_slot[8] > 0 || P[2].slot[8] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 210 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[8],
                          P[2].slot[8], P[2].bt_slot[8]);
        }
        if (P[2].bt_slot[9] > 0 || P[2].slot[9] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 230 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[9],
                          P[2].slot[9], P[2].bt_slot[9]);
        }
        if (P[2].bt_slot[10] > 0 || P[2].slot[10] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 250 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[10],
                          P[2].slot[10], P[2].bt_slot[10]);
        }
        if (P[2].bt_slot[11] > 0 || P[2].slot[11] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 270 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[11],
                          P[2].slot[11], P[2].bt_slot[11]);
        }
        if (P[2].bt_slot[12] > 0 || P[2].slot[12] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 290 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[12],
                          P[2].slot[12], P[2].bt_slot[12]);
        }
        if (P[2].bt_slot[13] > 0 || P[2].slot[13] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 310 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[13],
                          P[2].slot[13], P[2].bt_slot[13]);
        }
        if (P[2].bt_slot[14] > 0 || P[2].slot[14] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 330 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[14],
                          P[2].slot[14], P[2].bt_slot[14]);
        }
        if (P[2].bt_slot[15] > 0 || P[2].slot[15] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 350 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[15],
                          P[2].slot[15], P[2].bt_slot[15]);
        }
        if (P[2].bt_slot[16] > 0 || P[2].slot[16] > 0) {
            textprintf_ex(LayerHUDa, font_debug, 602, 370 + 20, makecol(255, 255, 255), -1, "[%i]", P[2].t_slot[16],
                          P[2].slot[16], P[2].bt_slot[16]);
        }

        for (int i = 0; i <= 16; i++) {
            //Desenha slots usando sprites
            if (P[2].slot[i] == 8) { draw_sprite(LayerHUDa, spr_input_0, 580, 50+i*20+20); }
            if (P[2].slot[i] == 9) { draw_sprite(LayerHUDa, spr_input_1, 580, 50+i*20+20); }
            if (P[2].slot[i] == 6) { draw_sprite(LayerHUDa, spr_input_2, 580, 50+i*20+20); }
            if (P[2].slot[i] == 3) { draw_sprite(LayerHUDa, spr_input_3, 580, 50+i*20+20); }
            if (P[2].slot[i] == 2) { draw_sprite(LayerHUDa, spr_input_4, 580, 50+i*20+20); }
            if (P[2].slot[i] == 1) { draw_sprite(LayerHUDa, spr_input_5, 580, 50+i*20+20); }
            if (P[2].slot[i] == 4) { draw_sprite(LayerHUDa, spr_input_6, 580, 50+i*20+20); }
            if (P[2].slot[i] == 7) { draw_sprite(LayerHUDa, spr_input_7, 580, 50+i*20+20); }
            int a = P[2].bt_slot[i] % 10;
            int b = ((P[2].bt_slot[i] / 10) % 10) % 10;
            int c = ((((P[2].bt_slot[i] / 10) / 10) % 10) % 10) % 10;
            if (a != 0 || b != 0 || c != 0) {
                while (a == 0) {
                    a = b;
                    b = c;
                }
            }
            if (a == b && b == c) {
                b = 0;
                c = 0;
            }
            if (b == c) { c = 0; }
            if (a == 1) { draw_sprite(LayerHUDa, spr_input_8, 560-0*20, 50+i*20+20); }
            if (a == 2) { draw_sprite(LayerHUDa, spr_input_9, 560-0*20, 50+i*20+20); }
            if (a == 3) { draw_sprite(LayerHUDa, spr_input_10, 560-0*20, 50+i*20+20); }
            if (a == 4) { draw_sprite(LayerHUDa, spr_input_11, 560-0*20, 50+i*20+20); }
            if (a == 5) { draw_sprite(LayerHUDa, spr_input_12, 560-0*20, 50+i*20+20); }
            if (a == 6) { draw_sprite(LayerHUDa, spr_input_13, 560-0*20, 50+i*20+20); }
            if (a == 7) { draw_sprite(LayerHUDa, spr_input_14, 560-0*20, 50+i*20+20); }
            if (a == 8) { draw_sprite(LayerHUDa, spr_input_15, 560-0*20, 50+i*20+20); }
            if (b == 1) { draw_sprite(LayerHUDa, spr_input_8, 560-1*20, 50+i*20+20); }
            if (b == 2) { draw_sprite(LayerHUDa, spr_input_9, 560-1*20, 50+i*20+20); }
            if (b == 3) { draw_sprite(LayerHUDa, spr_input_10, 560-1*20, 50+i*20+20); }
            if (b == 4) { draw_sprite(LayerHUDa, spr_input_11, 560-1*20, 50+i*20+20); }
            if (b == 5) { draw_sprite(LayerHUDa, spr_input_12, 560-1*20, 50+i*20+20); }
            if (b == 6) { draw_sprite(LayerHUDa, spr_input_13, 560-1*20, 50+i*20+20); }
            if (b == 7) { draw_sprite(LayerHUDa, spr_input_14, 560-1*20, 50+i*20+20); }
            if (b == 8) { draw_sprite(LayerHUDa, spr_input_15, 560-1*20, 50+i*20+20); }
            if (c == 1) { draw_sprite(LayerHUDa, spr_input_8, 560-2*20, 50+i*20+20); }
            if (c == 2) { draw_sprite(LayerHUDa, spr_input_9, 560-2*20, 50+i*20+20); }
            if (c == 3) { draw_sprite(LayerHUDa, spr_input_10, 560-2*20, 50+i*20+20); }
            if (c == 4) { draw_sprite(LayerHUDa, spr_input_11, 560-2*20, 50+i*20+20); }
            if (c == 5) { draw_sprite(LayerHUDa, spr_input_12, 560-2*20, 50+i*20+20); }
            if (c == 6) { draw_sprite(LayerHUDa, spr_input_13, 560-2*20, 50+i*20+20); }
            if (c == 7) { draw_sprite(LayerHUDa, spr_input_14, 560-2*20, 50+i*20+20); }
            if (c == 8) { draw_sprite(LayerHUDa, spr_input_15, 560-2*20, 50+i*20+20); }
        }
    } //fim Draw_Input

    if (Draw_Debug == 1) {
        rect(LayerHUDa, 320-70, 20+240-115, 320+70, 20+240+135, makecol(255,255,255));
        rect(LayerHUDa, 320-75, 20+240-120, 320+75, 20+240+140, makecol(255,255,255));
        rect(LayerHUDa, 320-75-150, 20+240-120-5, 320+75+150, 20+240+140+5, makecol(255,255,255));
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 131, makecol(000, 000, 000), -1, "[F1] DEBUG");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 151, makecol(000, 000, 000), -1, "[F2] H.BOXES");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 171, makecol(000, 000, 000), -1, "[F3] INPUTS");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 191, makecol(000, 000, 000), -1, "[F4] FRAMEDATA");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 211, makecol(000, 000, 000), -1, "[F5] P1 ENERGY-");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 231, makecol(000, 000, 000), -1, "[F6] P1 ENERGY+");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 251, makecol(000, 000, 000), -1, "[F7] P2 ENERGY-");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 271, makecol(000, 000, 000), -1, "[F8] P2 ENERGY-");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 291, makecol(000, 000, 000), -1, "[F9] FPS1");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 311, makecol(000, 000, 000), -1, "[F10] FPS-");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 331, makecol(000, 000, 000), -1, "[F11] FPS+");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 20 + 351, makecol(000, 000, 000), -1, "[F12] FPS60");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 130, makecol(255, 255, 255), -1, "[F1] DEBUG");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 150, makecol(255, 255, 255), -1, "[F2] H.BOXES");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 170, makecol(255, 255, 255), -1, "[F3] INPUTS");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 190, makecol(255, 255, 255), -1, "[F4] FRAMEDATA");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 210, makecol(255, 255, 255), -1, "[F5] P1 ENERGY-");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 230, makecol(255, 255, 255), -1, "[F6] P1 ENERGY+");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 250, makecol(255, 230, 255), -1, "[F7] P2 ENERGY-");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 270, makecol(255, 230, 255), -1, "[F8] P2 ENERGY-");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 290, makecol(255, 255, 255), -1, "[F9] FPS1");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 310, makecol(255, 255, 255), -1, "[F10] FPS-");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 330, makecol(255, 255, 255), -1, "[F11] FPS+");
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 20 + 350, makecol(255, 255, 255), -1, "[F12] FPS60");
        textprintf_centre_ex(LayerHUDa, font_debug, 321, 86, makecol(000, 000, 000), -1, "FPS[%d] [%d]", Ctrl_FPS,
                             frame_count);
        textprintf_centre_ex(LayerHUDa, font_debug, 320, 85, makecol(255, 255, 000), -1, "FPS[%d] [%d]", Ctrl_FPS,
                             frame_count);
        textprintf_right_ex(LayerHUDa, font_debug, 311, 436, makecol(000, 000, 000), -1,
                            "[P1] x:%i y:%i Vsp:%i Hsp:%i G.:%i TP:%i", P[1].x, P[1].y, abs((int)P[1].Vspeed),
                            abs((int)P[1].Hspeed), abs((int)P[1].Gravity), P[1].TempoPulo); //P1
        textprintf_right_ex(LayerHUDa, font_debug, 310, 435, makecol(255, 255, 255), -1,
                            "[P1] x:%i y:%i Vsp:%i Hsp:%i G.:%i TP:%i", P[1].x, P[1].y, abs((int)P[1].Vspeed),
                            abs((int)P[1].Hspeed), abs((int)P[1].Gravity), P[1].TempoPulo); //P1
        textprintf_ex(LayerHUDa, font_debug, 331, 436, makecol(000, 000, 000), -1,
                      "[P2] x:%i y:%i Vsp:%i Hsp:%i G.:%i TP:%i", P[2].x, P[2].y, abs((int)P[2].Vspeed), abs((int)P[2].Hspeed),
                      abs((int)P[2].Gravity), P[2].TempoPulo); //P2
        textprintf_ex(LayerHUDa, font_debug, 330, 435, makecol(255, 255, 255), -1,
                      "[P2] x:%i y:%i Vsp:%i Hsp:%i G.:%i TP:%i", P[2].x, P[2].y, abs((int)P[2].Vspeed), abs((int)P[2].Hspeed),
                      abs((int)P[2].Gravity), P[2].TempoPulo); //P2

        //-status do -P1- sombra
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 171, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        //-status do -P2- sombra
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[%i/0%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 331, 455, makecol(000, 000, 000), -1, "[%i]-[0%i/0%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }

        //-status do -P1-
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim >= 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames >= 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame >= 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[0%i/%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        if (P[1].IndexAnim < 10 && P[1].TotalFrames < 10 && (frame_count - P[1].StartFrame < 10) && P1_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 170, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[0%i/0%i]",
                          P[1].State, P[1].IndexAnim, P[1].TotalFrames, (frame_count - P[1].StartFrame) + 1,
                          P1_FrameTime + 1);
        }
        //-status do -P2-
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim >= 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[%i/0%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames >= 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame >= 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime >= 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[0%i/%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }
        if (P[2].IndexAnim < 10 && P[2].TotalFrames < 10 && (frame_count - P[2].StartFrame < 10) && P2_FrameTime < 10) {
            textprintf_ex(LayerHUDa, font_debug, 330, 454, makecol(255, 255, 255), -1, "[%i]-[0%i/0%i]-[0%i/0%i]",
                          P[2].State, P[2].IndexAnim, P[2].TotalFrames, frame_count - P[2].StartFrame, P2_FrameTime);
        }

        //exibe relogio sombra
        if (Horas >= 10 && Minutos >= 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[%d:%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas >= 10 && Minutos >= 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[%d:%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas >= 10 && Minutos < 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[%d:0%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas >= 10 && Minutos < 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[%d:0%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos >= 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[0%d:%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos >= 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[0%d:%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos < 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[0%d:0%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos < 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 321, 101, makecol(000, 000, 000), -1, "[0%d:0%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        //exibe relogio
        if (Horas >= 10 && Minutos >= 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[%d:%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas >= 10 && Minutos >= 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[%d:%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas >= 10 && Minutos < 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[%d:0%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas >= 10 && Minutos < 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[%d:0%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos >= 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[0%d:%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos >= 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[0%d:%d:0%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos < 10 && Segundos >= 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[0%d:0%d:%d]", Horas,
                                 Minutos, Segundos);
        }
        if (Horas < 10 && Minutos < 10 && Segundos < 10) {
            textprintf_centre_ex(LayerHUDa, font_debug, 320, 100, makecol(255, 255, 255), -1, "[0%d:0%d:0%d]", Horas,
                                 Minutos, Segundos);
        }

        //exibe joystick virtual
        draw_sprite(LayerHUDa, bt_joystick, 5, 440-400);
        draw_sprite(LayerHUDa, bt_joystick, 605, 440-400);
        if (P[1].key_UP_status == 1) { draw_sprite(LayerHUDa, bt_up_1, 005+5, 227+215-400); }
        if (P[1].key_UP_status == 2) { draw_sprite(LayerHUDa, bt_up_2, 005+5, 227+215-400); }
        if (P[1].key_UP_status == 3) { draw_sprite(LayerHUDa, bt_up_3, 005+5, 227+215-400); }
        if (P[1].key_UP_status == 0) {
        }
        if (P[1].key_DOWN_status == 1) { draw_sprite(LayerHUDa, bt_down_1, 005+5, 233+215-400); }
        if (P[1].key_DOWN_status == 2) { draw_sprite(LayerHUDa, bt_down_2, 005+5, 233+215-400); }
        if (P[1].key_DOWN_status == 3) { draw_sprite(LayerHUDa, bt_down_3, 005+5, 233+215-400); }
        if (P[1].key_DOWN_status == 0) {
        }
        if (P[1].key_LEFT_status == 1) { draw_sprite(LayerHUDa, bt_left_1, 002+5, 230+215-400); }
        if (P[1].key_LEFT_status == 2) { draw_sprite(LayerHUDa, bt_left_2, 002+5, 230+215-400); }
        if (P[1].key_LEFT_status == 3) { draw_sprite(LayerHUDa, bt_left_3, 002+5, 230+215-400); }
        if (P[1].key_LEFT_status == 0) {
        }
        if (P[1].key_RIGHT_status == 1) { draw_sprite(LayerHUDa, bt_right_1, 010+5, 230+215-400); }
        if (P[1].key_RIGHT_status == 2) { draw_sprite(LayerHUDa, bt_right_2, 010+5, 230+215-400); }
        if (P[1].key_RIGHT_status == 3) { draw_sprite(LayerHUDa, bt_right_3, 010+5, 230+215-400); }
        if (P[1].key_RIGHT_status == 0) {
        }
        if (P[1].key_BT1_status == 1) { draw_sprite(LayerHUDa, bt_1, 016+5, 229+215-400); }
        if (P[1].key_BT1_status == 2) { draw_sprite(LayerHUDa, bt_2, 016+5, 229+215-400); }
        if (P[1].key_BT1_status == 3) { draw_sprite(LayerHUDa, bt_3, 016+5, 229+215-400); }
        if (P[1].key_BT1_status == 0) {
        }
        if (P[1].key_BT2_status == 1) { draw_sprite(LayerHUDa, bt_1, 023+5, 229+215-400); }
        if (P[1].key_BT2_status == 2) { draw_sprite(LayerHUDa, bt_2, 023+5, 229+215-400); }
        if (P[1].key_BT2_status == 3) { draw_sprite(LayerHUDa, bt_3, 023+5, 229+215-400); }
        if (P[1].key_BT2_status == 0) {
        }
        if (P[1].key_BT3_status == 1) { draw_sprite(LayerHUDa, bt_1, 030+5, 229+215-400); }
        if (P[1].key_BT3_status == 2) { draw_sprite(LayerHUDa, bt_2, 030+5, 229+215-400); }
        if (P[1].key_BT3_status == 3) { draw_sprite(LayerHUDa, bt_3, 030+5, 229+215-400); }
        if (P[1].key_BT3_status == 0) {
        }
        if (P[1].key_BT4_status == 1) { draw_sprite(LayerHUDa, bt_1, 016+5, 234+215-400); }
        if (P[1].key_BT4_status == 2) { draw_sprite(LayerHUDa, bt_2, 016+5, 234+215-400); }
        if (P[1].key_BT4_status == 3) { draw_sprite(LayerHUDa, bt_3, 016+5, 234+215-400); }
        if (P[1].key_BT4_status == 0) {
        }
        if (P[1].key_BT5_status == 1) { draw_sprite(LayerHUDa, bt_1, 023+5, 234+215-400); }
        if (P[1].key_BT5_status == 2) { draw_sprite(LayerHUDa, bt_2, 023+5, 234+215-400); }
        if (P[1].key_BT5_status == 3) { draw_sprite(LayerHUDa, bt_3, 023+5, 234+215-400); }
        if (P[1].key_BT5_status == 0) {
        }
        if (P[1].key_BT6_status == 1) { draw_sprite(LayerHUDa, bt_1, 030+5, 234+215-400); }
        if (P[1].key_BT6_status == 2) { draw_sprite(LayerHUDa, bt_2, 030+5, 234+215-400); }
        if (P[1].key_BT6_status == 3) { draw_sprite(LayerHUDa, bt_3, 030+5, 234+215-400); }
        if (P[1].key_BT6_status == 0) {
        }
        if (P[1].key_SELECT_status == 1) { draw_sprite(LayerHUDa, bt_ss_1, 020+5, 227+215-400); }
        if (P[1].key_SELECT_status == 2) { draw_sprite(LayerHUDa, bt_ss_2, 020+5, 227+215-400); }
        if (P[1].key_SELECT_status == 3) { draw_sprite(LayerHUDa, bt_ss_3, 020+5, 227+215-400); }
        if (P[1].key_SELECT_status == 0) {
        }
        if (P[1].key_START_status == 1) { draw_sprite(LayerHUDa, bt_ss_1, 026+5, 227+215-400); }
        if (P[1].key_START_status == 2) { draw_sprite(LayerHUDa, bt_ss_2, 026+5, 227+215-400); }
        if (P[1].key_START_status == 3) { draw_sprite(LayerHUDa, bt_ss_3, 026+5, 227+215-400); }
        if (P[1].key_START_status == 0) {
        }
    } //fim Draw_Debug

    if (Draw_Debug == 1) {
        debug_print_chboxes(LayerHUDa, font_10, 1, 241, 131, makecol(0, 0, 0), 1,
                            hit_on_p1 == 1, makecol(0, 0, 0), "COLISAOxP1!!!");
        debug_print_chboxes(LayerHUDa, font_10, 2, 401, 131, makecol(0, 0, 0), 0,
                            hit_on_p2 == 1, makecol(0, 0, 0), "COLISAOxP2!!!");
        debug_print_chboxes(LayerHUDa, font_10, 1, 240, 130, makecol(255, 255, 255), 1,
                            hit_on_p1 == 1, makecol(255, 255, 0), "COLISAOxP1!!!");
        debug_print_chboxes(LayerHUDa, font_10, 2, 400, 130, makecol(255, 255, 255), 0,
                            hit_on_p2 == 1, makecol(255, 255, 0), "COLISAOxP2!!!");

        textprintf_right_ex(LayerHUDa, font_10, 241, 131 + 22 * 10, makecol(000, 000, 000), -1, "MomentoDoP1: %i",
                            MomentoDoP1);
        textprintf_right_ex(LayerHUDa, font_10, 241, 131 + 23 * 10, makecol(000, 000, 000), -1, "ForcaDoGolpe: %i",
                            ForcaDoGolpeP1);
        textprintf_right_ex(LayerHUDa, font_10, 241, 131 + 24 * 10, makecol(000, 000, 000), -1, "P1HitPause: %i",
                            P1HitPause);
        textprintf_right_ex(LayerHUDa, font_10, 240, 131 + 25 * 10, makecol(000, 000, 000), -1, "P1HitType: %s",
                            P[1].HitType_string);
        textprintf_right_ex(LayerHUDa, font_10, 240, 131 + 26 * 10, makecol(000, 000, 000), -1, "P1HitStack: %s",
                            P[1].HitStack_string);
        textprintf_right_ex(LayerHUDa, font_10, 240, 130 + 22 * 10, makecol(255, 255, 255), -1, "MomentoDoP1: %i",
                            MomentoDoP1);
        textprintf_right_ex(LayerHUDa, font_10, 240, 130 + 23 * 10, makecol(255, 255, 255), -1, "ForcaDoGolpe: %i",
                            ForcaDoGolpeP1);
        textprintf_right_ex(LayerHUDa, font_10, 240, 130 + 24 * 10, makecol(255, 255, 255), -1, "P1HitPause: %i",
                            P1HitPause);
        textprintf_right_ex(LayerHUDa, font_10, 240, 130 + 25 * 10, makecol(255, 255, 255), -1, "P1HitType: %s",
                            P[1].HitType_string);
        textprintf_right_ex(LayerHUDa, font_10, 240, 130 + 26 * 10, makecol(255, 255, 255), -1, "P1HitStack: %s",
                            P[1].HitStack_string);
        textprintf_ex(LayerHUDa, font_10, 401, 131 + 22 * 10, makecol(000, 000, 000), -1, "MomentoDoP2: %i",
                      MomentoDoP2);
        textprintf_ex(LayerHUDa, font_10, 401, 131 + 23 * 10, makecol(000, 000, 000), -1, "ForcaDoGolpe: %i",
                      ForcaDoGolpeP2);
        textprintf_ex(LayerHUDa, font_10, 401, 131 + 24 * 10, makecol(000, 000, 000), -1, "P2HitPause: %i", P2HitPause);
        textprintf_ex(LayerHUDa, font_10, 400, 131 + 25 * 10, makecol(000, 000, 000), -1, "P2HitType: %s",
                      P[2].HitType_string);
        textprintf_ex(LayerHUDa, font_10, 400, 131 + 26 * 10, makecol(000, 000, 000), -1, "P2HitStack: %s",
                      P[2].HitStack_string);
        textprintf_ex(LayerHUDa, font_10, 400, 130 + 22 * 10, makecol(255, 255, 255), -1, "MomentoDoP2: %i",
                      MomentoDoP2);
        textprintf_ex(LayerHUDa, font_10, 400, 130 + 23 * 10, makecol(255, 255, 255), -1, "ForcaDoGolpe: %i",
                      ForcaDoGolpeP2);
        textprintf_ex(LayerHUDa, font_10, 400, 130 + 24 * 10, makecol(255, 255, 255), -1, "P2HitPause: %i", P2HitPause);
        textprintf_ex(LayerHUDa, font_10, 400, 130 + 25 * 10, makecol(255, 255, 255), -1, "P2HitType: %s",
                      P[2].HitType_string);
        textprintf_ex(LayerHUDa, font_10, 400, 130 + 26 * 10, makecol(255, 255, 255), -1, "P2HitStack: %s",
                      P[2].HitStack_string);
    }

    /*Barras de energia*/

    draw_sprite(LayerHUDa, spr_bg_bar, 320-(spr_bg_bar->w/2), 0);

    //dica de codigo
    //stretch_blit(BITMAP*source, BITMAP*dest, source_x, source_y, source_width, source_height, dest_x, dest_y, dest_width, dest_height);
    //masked_blit(BITMAP *source, BITMAP *dest, int source_x, int source_y, int dest_x, int dest_y, int width, int height);

    //energia — flipped bars are prepared once at asset load

    /*p1red*/
    masked_blit(P1_energy_red_flip, LayerHUDa, P1_energy_red_flip->w-(P[1].EnergyRedBar*250)/MAX_ENERGY, 0,
                50+(P1_energy_red_flip->w-(P[1].EnergyRedBar*250)/MAX_ENERGY), 0, P1_energy_red_flip->w,
                P1_energy_red_flip->h);
    /*p2red*/
    masked_blit(spr_energy_red_bar_full, LayerHUDa, 0, 0, 320+20, 0, (P[2].EnergyRedBar*250)/MAX_ENERGY,
                spr_energy_red_bar_full->h);
    /*p1*/
    masked_blit(P1_energy_flip, LayerHUDa, P1_energy_flip->w-((((P[1].Energy*100)/MAX_ENERGY)/100)*250), 0,
                50+(P1_energy_flip->w-((((P[1].Energy*100)/MAX_ENERGY)/100)*250)), 0, P1_energy_flip->w, P1_energy_flip->h);
    /*p2*/
    masked_blit(spr_energy_bar_full, LayerHUDa, 0, 0, 320+20, 0, (((P[2].Energy*100)/MAX_ENERGY)/100)*250,
                spr_energy_bar_full->h);

    //Special
    /*p1*/
    stretch_blit(spr_bg_energy_bar_sp, LayerHUDa, 0, 0, spr_bg_energy_bar_sp->w, spr_bg_energy_bar_sp->h, 30, 457,
                 (P[1].Special*250)/2000, spr_bg_energy_bar_sp->h);
    /*p2*/
    stretch_blit(spr_bg_energy_bar_sp, LayerHUDa, 0, 0, spr_bg_energy_bar_sp->w, spr_bg_energy_bar_sp->h,
                 360+(250-((P[2].Special*125)/MAX_SPECIAL)), 457, (P[2].Special*250)/2000, spr_bg_energy_bar_sp->h);
    //molduras barra de Special
    /*p1*/
    draw_sprite(LayerHUDa, spr_bg_bar_sp, 0, 440);
    /*p2*/
    if (spr_bg_bar_sp_flip) {
        draw_sprite(LayerHUDa, spr_bg_bar_sp_flip, 480, 440);
    } else {
        draw_sprite_h_flip(LayerHUDa, spr_bg_bar_sp, 480, 440);
    }

    //mini fotos in game
    draw_sprite(LayerHUDa, P1_1, 5, 5);
    if (P2_1_flip) {
        draw_sprite(LayerHUDa, P2_1_flip, 602, 5);
    } else {
        draw_sprite_h_flip(LayerHUDa, P2_1, 602, 5);
    }

    /*relogio*/
    //calculo de digitos
    float RelogioTimer = RoundTime / ROUND_TICKS_PER_SECOND / 10;
    int RelogioTimerParteInteira;
    int RelogioTimerParteDecimal;
    RelogioTimerParteInteira = abs((int)RelogioTimer);
    RelogioTimerParteDecimal = ((RoundTime / ROUND_TICKS_PER_SECOND) - (RelogioTimerParteInteira * 10));
    //desenha os digitos
    for (int ind = 0; ind <= 9; ind++) {
        if (RelogioTimerParteDecimal == ind) {
            draw_sprite(LayerHUDa, spr_num[ind], 320-10, 0);
        }
        if (RelogioTimerParteInteira == ind) {
            draw_sprite(LayerHUDa, spr_num[ind], 320-30, 0);
        }
    }

    //desenha numero (valor) do Special 1,2,3 — digit sprites, not TTF
    {
        int sp1 = 0;
        int sp2 = 0;
        if (P[1].Special >= 333 && P[1].Special < 666) {
            sp1 = 1;
        } else if (P[1].Special >= 666 && P[1].Special < 999) {
            sp1 = 2;
        } else if (P[1].Special >= 999) {
            sp1 = 3;
        }
        if (P[2].Special >= 333 && P[2].Special < 666) {
            sp2 = 1;
        } else if (P[2].Special >= 666 && P[2].Special < 999) {
            sp2 = 2;
        } else if (P[2].Special >= 999) {
            sp2 = 3;
        }
        if (spr_num[sp1]) {
            draw_sprite(LayerHUDa, spr_num[sp1], 10, 449);
        }
        if (spr_num[sp2]) {
            draw_sprite(LayerHUDa, spr_num[sp2], 614, 449);
        }
    }

    //desenha splash round 1 fight
    if (timer_rounds >= ROUND_BANNER_START && timer_rounds < FIGHT_BANNER_START) {
        if (RoundAtual == 1) {
            draw_sprite(LayerHUDa, spr_splash_round1, 170, 80);
            if (timer_rounds == ROUND_BANNER_START) { play_sample(round1, 255, 128, 1000, 0); }
        }
        if (RoundAtual == 2) {
            draw_sprite(LayerHUDa, spr_splash_round2, 170, 80);
            if (timer_rounds == ROUND_BANNER_START) { play_sample(round2, 255, 128, 1000, 0); }
        }
        if (RoundAtual == 3) {
            draw_sprite(LayerHUDa, spr_splash_round3, 170, 80);
            if (timer_rounds == ROUND_BANNER_START) { play_sample(round3, 255, 128, 1000, 0); }
        }
        if (RoundAtual == 4) { draw_sprite(LayerHUDa, spr_splash_round4, 170, 80); }
        if (RoundAtual == 5) { draw_sprite(LayerHUDa, spr_splash_round5, 170, 80); }
    }
    if (timer_rounds >= FIGHT_BANNER_START && timer_rounds < ROUND_INTRO_TICKS) {
        draw_sprite(LayerHUDa, spr_splash_fight, 120, 100);
        if (timer_rounds == FIGHT_BANNER_START) { play_sample(fight, 255, 128, 1000, 0); }
    }

    //desenha splash de vitoria, derrota, draw
    if (timer_final_de_rounds > 0) {
        RoundOutcome outcome = desktop_round_outcome();
        if (timer_final_de_rounds >= ROUND_END_BANNER_START && timer_final_de_rounds < ROUND_END_BANNER_END) {
            if (P[1].Energy > 0 && P[2].Energy > 0) { draw_sprite(LayerHUDa, spr_splash_time_over, 170, 190); } else
            //time over
            {
                draw_sprite(LayerHUDa, spr_splash_ko, 170, 120);
                if (timer_final_de_rounds == ROUND_END_BANNER_START) { play_sample(ko, 255, 128, 1000, 0); }
            } //KO
        }

        //Splashs de final de round
        if (timer_final_de_rounds >= ROUND_RESULT_BANNER_START && timer_final_de_rounds < ROUND_RESULT_BANNER_END) {
            if (ModoHistoria == 1) {
                if (outcome.winner == 1) { draw_sprite(LayerHUDa, spr_splash_youwin, 170, 190); }
            } //youwin
            if (ModoHistoria == 0) {
                if (outcome.winner == 1) { draw_sprite(LayerHUDa, spr_splash_p1win, 170, 190); }
            } //p1win
            if (ModoHistoria == 1) {
                if (outcome.winner == 2) { draw_sprite(LayerHUDa, spr_splash_youlose, 170, 190); }
            } //youlose
            if (ModoHistoria == 0) {
                if (outcome.winner == 2) { draw_sprite(LayerHUDa, spr_splash_p2win, 170, 190); }
            } //p2win
            if (!outcome.winner) {
                draw_sprite(LayerHUDa, spr_splash_draw, 170, 190); //draw
            }
            if (outcome.perfect) {
                draw_sprite(LayerHUDa, spr_splash_perfect, 170, 100);
                if (timer_final_de_rounds == ROUND_RESULT_BANNER_START) { play_sample(perfect, 255, 128, 1000, 0); }
            }
        }


    }

    //desenha molduras com transparencia
    drawing_mode(DRAW_MODE_TRANS, NULL, 0, 0);
    set_trans_blender(0, 0, 0, 77); //aprox 25% transparente
    if (RoundTotal >= 1) { draw_trans_sprite(LayerHUDa, spr_mold_results, 5+40*0+0, 45); }
    if (RoundTotal >= 2) { draw_trans_sprite(LayerHUDa, spr_mold_results, 5+40*1+1, 45); }
    if (RoundTotal >= 4) { draw_trans_sprite(LayerHUDa, spr_mold_results, 5+40*2+2, 45); }
    if (RoundTotal >= 1) { draw_trans_sprite(LayerHUDa, spr_mold_results, 640-5-40*1-1, 45); }
    if (RoundTotal >= 2) { draw_trans_sprite(LayerHUDa, spr_mold_results, 640-5-40*2-2, 45); }
    if (RoundTotal >= 4) { draw_trans_sprite(LayerHUDa, spr_mold_results, 640-5-40*3-3, 45); }
    solid_mode();
    if (P[1].Round_Wins >= 1) { draw_sprite(LayerHUDa, spr_result_win, 5+40*0+0, 45); }
    if (P[1].Round_Wins >= 2) { draw_sprite(LayerHUDa, spr_result_win, 5+40*1+1, 45); }
    if (P[1].Round_Wins >= 3) { draw_sprite(LayerHUDa, spr_result_win, 5+40*2+2, 45); }
    if (P[2].Round_Wins >= 1) { draw_sprite(LayerHUDa, spr_result_win, 640-5-40*1-1, 45); }
    if (P[2].Round_Wins >= 2) { draw_sprite(LayerHUDa, spr_result_win, 640-5-40*2-2, 45); }
    if (P[2].Round_Wins >= 3) { draw_sprite(LayerHUDa, spr_result_win, 640-5-40*3-3, 45); }
}

static void gameplay_draw_frame(void) {
    gameplay_frame_camera();
    gameplay_frame_world();
    gameplay_frame_overlay();
}

void GameLoop_GamePlayMode() {
    gameplay_system_keys();
    if (scene != SCENE_GAMEPLAY) {
        return;
    }
    gameplay_intro_visuals();
    FightU8 events = desktop_combat_step();
    gameplay_draw_frame();
    if (events & MATCH_FINISHED) {
        int winner = desktop_combat_result();
        if (winner) {
            P[winner].Wins++;
            P[3 - winner].Loses++;
        } else {
            P[1].Draws++;
            P[2].Draws++;
        }
        desktop_combat_leave();
        timermenus = 0;
        scene = SCENE_SELECT_CHAR;
        if (!ModoHistoria) {
            strcpy(ChoiceBG, "");
        }
        play_midi(bgm_select_screen, 1);
    }
}
