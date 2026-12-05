#include "player.h"
#include "collision.h"

int FindAtlasLine(int player, int state, int anim) {
    if (player < 1 || player > 2) {
        return -1;
    }
    if (state < CHAR_STATE_MIN || state > CHAR_STATE_MAX) {
        return -1;
    }
    if (anim < 0 || anim >= MAX_ANIM_FRAMES) {
        return -1;
    }
    return (int)P[player].AtlasIndex[state - CHAR_STATE_MIN][anim];
}

static void load_chbox_cache_for_player(int ind) {
    char path[128];
    char section[16];
    char ini_key[20];
    int sentinel = (ind == 1) ? -5555 : 5555;
    int n = P[ind].TotalDeImagensUtilizadas;

    if (n < 0) {
        return;
    }

    snprintf(path, sizeof(path), "data/chars/%s/chbox.ini", P[ind].Name);
    set_config_file(path);

    for (int i = 0; i <= n; i++) {
        int state = P[ind].TableAtlas[i].state;
        int anim = P[ind].TableAtlas[i].anim;
        if (anim < 10) {
            snprintf(section, sizeof(section), "%d_0%d", state, anim);
        } else {
            snprintf(section, sizeof(section), "%d_%d", state, anim);
        }

        for (int b = 0; b < MAX_HITBOXES; b++) {
            snprintf(ini_key, sizeof(ini_key), "HitBox%02dx1", b + 1);
            P[ind].ChBoxCache[i][b][0] = get_config_int(section, ini_key, sentinel);
            snprintf(ini_key, sizeof(ini_key), "HitBox%02dy1", b + 1);
            P[ind].ChBoxCache[i][b][1] = get_config_int(section, ini_key, sentinel);
            snprintf(ini_key, sizeof(ini_key), "HitBox%02dx2", b + 1);
            P[ind].ChBoxCache[i][b][2] = get_config_int(section, ini_key, sentinel);
            snprintf(ini_key, sizeof(ini_key), "HitBox%02dy2", b + 1);
            P[ind].ChBoxCache[i][b][3] = get_config_int(section, ini_key, sentinel);
        }
        for (int b = 0; b < MAX_HURTBOXES; b++) {
            int slot = MAX_HITBOXES + b;
            snprintf(ini_key, sizeof(ini_key), "HurtBox%02dx1", b + 1);
            P[ind].ChBoxCache[i][slot][0] = get_config_int(section, ini_key, sentinel);
            snprintf(ini_key, sizeof(ini_key), "HurtBox%02dy1", b + 1);
            P[ind].ChBoxCache[i][slot][1] = get_config_int(section, ini_key, sentinel);
            snprintf(ini_key, sizeof(ini_key), "HurtBox%02dx2", b + 1);
            P[ind].ChBoxCache[i][slot][2] = get_config_int(section, ini_key, sentinel);
            snprintf(ini_key, sizeof(ini_key), "HurtBox%02dy2", b + 1);
            P[ind].ChBoxCache[i][slot][3] = get_config_int(section, ini_key, sentinel);
        }
    }
}

/* One row of char.ini, plus the special.ini overlay for states >= 700.
   player_state used to re-read both files on every state change. */
typedef struct CachedMove {
    int x_align, y_align;
    int x_align_set, y_align_set;
    float vspeed, hspeed, gravity, friction;
    int damage, energy, special;
    int energy_change, special_change;
    int visible, room_limit;
    char hit_type[9];
    char hit_stack[9];
    int hit_pause, change_state, freeze, color;
    int total_frames, total_frames_set;
    int frame_time[30];
    int variant_time[3][30];
    int variant_damage[3];
    float sp_vspeed, sp_hspeed, sp_gravity, sp_friction;
    int sp_energy, sp_special;
    int sp_energy_change, sp_special_change;
    int sp_visible, sp_room_limit;
    char sp_hit_type[9];
    char sp_hit_stack[9];
    int sp_hit_pause, sp_change_state, sp_freeze, sp_color;
    int sp_total_frames, sp_total_frames_set;
    int sp_variant_damage[3];
} CachedMove;

#define CACHED_STATE_LO 100
#define CACHED_STATE_HI 999
#define CACHED_STATE_COUNT (CACHED_STATE_HI - CACHED_STATE_LO + 1)

static CachedMove move_cache[3][CACHED_STATE_COUNT];
static char cached_name[3][50];
static int move_cache_ready[3];

static void copy_config_string(char *dst, size_t n, const char *section, const char *entry, const char *fallback) {
    const char *v = get_config_string(section, entry, fallback);
    snprintf(dst, n, "%s", v ? v : "");
}

static void read_frame_times(int *dest, const char *section, const char *prefix) {
    char entry[32];
    int frame;
    for (frame = 0; frame < 30; frame++) {
        sprintf(entry, "%sFrameTime_%02d", prefix, frame);
        dest[frame] = get_config_int(section, entry, DEFAULT_FRAME_TIME) - 1;
    }
}

static int config_int_if_present(const char *section, const char *entry, int *present) {
    const char *raw = get_config_string(section, entry, "");
    *present = raw && raw[0] != '\0';
    if (!*present) {
        return 0;
    }
    return get_config_int(section, entry, 0);
}

static void load_move_cache(int player) {
    char path[128];
    char section[8];
    int state;

    memset(&move_cache[player], 0, sizeof(move_cache[player]));
    snprintf(cached_name[player], sizeof(cached_name[player]), "-");

    snprintf(path, sizeof(path), "data/chars/%s/char.ini", P[player].Name);
    set_config_file(path);
    copy_config_string(cached_name[player], sizeof(cached_name[player]), "Info", "Name", "-");

    for (state = CACHED_STATE_LO; state <= CACHED_STATE_HI; state++) {
        CachedMove *m = &move_cache[player][state - CACHED_STATE_LO];
        sprintf(section, "%d", state);
        m->x_align = config_int_if_present(section, "XAlign", &m->x_align_set);
        m->y_align = config_int_if_present(section, "YAlign", &m->y_align_set);
        m->vspeed = get_config_float(section, "Vspeed", 0);
        m->hspeed = get_config_float(section, "Hspeed", 0);
        m->gravity = get_config_float(section, "Gravity", 0);
        m->friction = get_config_float(section, "Friction", 0);
        m->damage = get_config_int(section, "Damage", 0);
        m->energy = get_config_int(section, "Energy", 0);
        m->special = get_config_int(section, "Special", 0);
        m->energy_change = get_config_int(section, "EnergyChange", 0);
        m->special_change = get_config_int(section, "SpecialChange", 0);
        m->visible = get_config_int(section, "Visible", 1);
        m->room_limit = get_config_int(section, "RoomLimit", 1);
        copy_config_string(m->hit_type, sizeof(m->hit_type), section, "HitType", "Normal");
        copy_config_string(m->hit_stack, sizeof(m->hit_stack), section, "HitStack", "Multi");
        m->hit_pause = get_config_int(section, "HitPause", 0);
        m->change_state = get_config_int(section, "ChangeState", 0);
        m->freeze = get_config_int(section, "Freeze", 0);
        m->color = get_config_int(section, "Color", -1);
        m->total_frames = config_int_if_present(section, "TotalFrames", &m->total_frames_set);
        read_frame_times(m->frame_time, section, "");
        read_frame_times(m->variant_time[0], section, "V1_");
        read_frame_times(m->variant_time[1], section, "V2_");
        read_frame_times(m->variant_time[2], section, "V3_");
        m->variant_damage[0] = get_config_int(section, "V1_Damage", 0);
        m->variant_damage[1] = get_config_int(section, "V2_Damage", 0);
        m->variant_damage[2] = get_config_int(section, "V3_Damage", 0);
    }

    snprintf(path, sizeof(path), "data/chars/%s/special.ini", P[player].Name);
    set_config_file(path);
    for (state = 700; state <= CACHED_STATE_HI; state++) {
        CachedMove *m = &move_cache[player][state - CACHED_STATE_LO];
        sprintf(section, "%d", state);
        m->sp_vspeed = get_config_float(section, "Vspeed", 0);
        m->sp_hspeed = get_config_float(section, "Hspeed", 0);
        m->sp_gravity = get_config_float(section, "Gravity", 0);
        m->sp_friction = get_config_float(section, "Friction", 0);
        m->sp_energy = get_config_int(section, "Energy", 0);
        m->sp_special = get_config_int(section, "Special", 0);
        m->sp_energy_change = get_config_int(section, "EnergyChange", 0);
        m->sp_special_change = get_config_int(section, "SpecialChange", 0);
        m->sp_visible = get_config_int(section, "Visible", 1);
        m->sp_room_limit = get_config_int(section, "RoomLimit", 1);
        copy_config_string(m->sp_hit_type, sizeof(m->sp_hit_type), section, "HitType", "Normal");
        copy_config_string(m->sp_hit_stack, sizeof(m->sp_hit_stack), section, "HitStack", "Multi");
        m->sp_hit_pause = get_config_int(section, "HitPause", 0);
        m->sp_change_state = get_config_int(section, "ChangeState", 0);
        m->sp_freeze = get_config_int(section, "Freeze", 0);
        m->sp_color = get_config_int(section, "Color", -1);
        m->sp_total_frames = config_int_if_present(section, "TotalFrames", &m->sp_total_frames_set);
        m->sp_variant_damage[0] = get_config_int(section, "V1_Damage", 0);
        m->sp_variant_damage[1] = get_config_int(section, "V2_Damage", 0);
        m->sp_variant_damage[2] = get_config_int(section, "V3_Damage", 0);
    }
    move_cache_ready[player] = 1;
}

static void write_frame_slots(int *slots, const int *src, int total) {
    int last;
    int frame;
    if (total < 0) {
        return;
    }
    last = total > 29 ? 29 : total;
    for (frame = 0; frame <= last; frame++) {
        slots[frame] = src[frame];
    }
}

static void apply_char_move(int ind, int state, int qtde_frames) {
    int *slots = (ind == 1) ? P1_FrameTimes : P2_FrameTimes;
    int *current = (ind == 1) ? &P1_FrameTime : &P2_FrameTime;
    int slot = state - CACHED_STATE_LO;
    int forca = (ind == 1) ? ForcaDoGolpeP1 : ForcaDoGolpeP2;
    CachedMove *m = NULL;

    if (move_cache_ready[ind] && slot >= 0 && slot < CACHED_STATE_COUNT) {
        m = &move_cache[ind][slot];
        snprintf(P[ind].Name_Display, sizeof(P[ind].Name_Display), "%s", cached_name[ind]);
    } else {
        strcpy(P[ind].Name_Display, "-");
    }

    if (m && m->x_align_set) { P[ind].XAlign = m->x_align; }
    else { P[ind].XAlign = P[ind].Largura / 2; }
    if (m && m->y_align_set) { P[ind].YAlign = m->y_align; }
    else { P[ind].YAlign = P[ind].Altura; }

    P[ind].Vspeed = m ? m->vspeed : 0;
    P[ind].Hspeed = m ? m->hspeed : 0;
    P[ind].Gravity = m ? m->gravity : 0;
    P[ind].Friction = m ? m->friction : 0;
    P[ind].ChangeDamage = m ? m->damage : 0;
    P[ind].Energy += m ? m->energy : 0;
    P[ind].Special += m ? m->special : 0;
    P[ind].EnergyChange = m ? m->energy_change : 0;
    P[ind].SpecialChange = m ? m->special_change : 0;
    P[ind].Visible = m ? m->visible : 1;
    P[ind].RoomLimit = m ? m->room_limit : 1;
    strcpy(P[ind].HitType, m ? m->hit_type : "Normal");
    strcpy(P[ind].HitStack, m ? m->hit_stack : "Multi");
    P[ind].HitPause = m ? m->hit_pause : 0;
    P[ind].ChangeState = m ? m->change_state : 0;
    P[ind].Freeze = m ? m->freeze : 0;
    P[ind].Color = m ? m->color : -1;
    P[ind].TotalFrames = (m && m->total_frames_set) ? m->total_frames : qtde_frames;

    if (ind == 1 || ind == 2) {
        if (m) { write_frame_slots(slots, m->frame_time, P[ind].TotalFrames); }
        *current = slots[0];
        if (m && forca >= 1 && forca <= 3) {
            write_frame_slots(slots, m->variant_time[forca - 1], P[ind].TotalFrames);
            *current = slots[0];
        }
    }
}

static void apply_special_move(int ind) {
    int slot = P[ind].State - CACHED_STATE_LO;
    int forca = (ind == 1) ? ForcaDoGolpeP1 : ForcaDoGolpeP2;
    CachedMove *m = NULL;

    if (move_cache_ready[ind] && slot >= 0 && slot < CACHED_STATE_COUNT) {
        m = &move_cache[ind][slot];
    }
    P[ind].Vspeed = m ? m->sp_vspeed : 0;
    P[ind].Hspeed = m ? m->sp_hspeed : 0;
    P[ind].Gravity = m ? m->sp_gravity : 0;
    P[ind].Friction = m ? m->sp_friction : 0;
    P[ind].Energy += m ? m->sp_energy : 0;
    P[ind].Special += m ? m->sp_special : 0;
    P[ind].EnergyChange = m ? m->sp_energy_change : 0;
    P[ind].SpecialChange = m ? m->sp_special_change : 0;
    P[ind].Visible = m ? m->sp_visible : 1;
    P[ind].RoomLimit = m ? m->sp_room_limit : 1;
    strcpy(P[ind].HitType, m ? m->sp_hit_type : "Normal");
    strcpy(P[ind].HitStack, m ? m->sp_hit_stack : "Multi");
    P[ind].HitPause = m ? m->sp_hit_pause : 0;
    P[ind].ChangeState = m ? m->sp_change_state : 0;
    P[ind].Freeze = m ? m->sp_freeze : 0;
    P[ind].Color = m ? m->sp_color : -1;
    P[ind].TotalFrames = (m && m->sp_total_frames_set) ? m->sp_total_frames : P[ind].QtdeFrames;
    if (forca == 1) { P[ind].ChangeDamage = m ? m->sp_variant_damage[0] : 0; }
    if (forca == 2) { P[ind].ChangeDamage = m ? m->sp_variant_damage[1] : 0; }
    if (forca == 3) { P[ind].ChangeDamage = m ? m->sp_variant_damage[2] : 0; }
}

void load_players() {
    //conta as imagens dos players, abastece o total de frames de cada movimento
    char txt[50] = "";
    platform_invalidate_sprite_textures();
    P[1].SprCacheIndex = -1;
    P[2].SprCacheIndex = -1;
    Fireball[1].SprCacheIndex = -1;
    Fireball[2].SprCacheIndex = -1;
    for (int indPlayer = 1; indPlayer <= 2; indPlayer++) {
        /* Free previous match atlas (and avoid 480x480 waste on small frames). */
        for (int i = 0; i < MAX_SPRITE_ATLAS; i++) {
            if (P[indPlayer].SprAtlas[i]) {
                destroy_bitmap(P[indPlayer].SprAtlas[i]);
                P[indPlayer].SprAtlas[i] = NULL;
            }
        }

        P[indPlayer].TotalDeImagensUtilizadas = -1;
        for (int s = 0; s < CHAR_STATE_COUNT; s++) {
            for (int a = 0; a < MAX_ANIM_FRAMES; a++) {
                P[indPlayer].AtlasIndex[s][a] = -1;
            }
        }

        /* Load palettes once per player (was reloading every frame). */
        char p1_pal_path[128];
        char p2_pal_path[128];
        snprintf(p1_pal_path, sizeof(p1_pal_path), "data/chars/%s/pallete.png", P[1].Name);
        snprintf(p2_pal_path, sizeof(p2_pal_path), "data/chars/%s/pallete.png", P[2].Name);
        BITMAP *P1_Pallete = load_bitmap(p1_pal_path, NULL);
        BITMAP *P2_Pallete = load_bitmap(p2_pal_path, NULL);

        for (int indState = 100; indState <= 999; indState++) {
            P[indPlayer].TotalDeFramesMov[indState] = -1;
            for (int indAnim = 0; indAnim <= 29; indAnim++) {
                if (indAnim < 10) { sprintf(txt, "data/chars/%s/%d_0%d.png", P[indPlayer].Name, indState, indAnim); }
                if (indAnim >= 10) { sprintf(txt, "data/chars/%s/%d_%d.png", P[indPlayer].Name, indState, indAnim); }
                if (exists(txt)) {
                    /*COLOCA A IMAGENS NA MEMORIA*/
                    BITMAP *Spr_Aux = load_bitmap(txt, NULL);
                    if (!Spr_Aux) {
                        indAnim = 29; /* stop this state strip on missing/corrupt frame */
                        continue;
                    }

                    int atlas_i = P[indPlayer].TotalDeImagensUtilizadas + 1;
                    if (atlas_i < 0 || atlas_i >= MAX_SPRITE_ATLAS) {
                        destroy_bitmap(Spr_Aux);
                        indAnim = 29;
                        continue;
                    }

                    int atlas_w = Spr_Aux->w;
                    int atlas_h = Spr_Aux->h;
                    if (P[indPlayer].Type == 1) {
                        atlas_w *= 2;
                        atlas_h *= 2;
                    }
                    if (atlas_w < 1) {
                        atlas_w = 1;
                    }
                    if (atlas_h < 1) {
                        atlas_h = 1;
                    }
                    if (atlas_w > SPRITE_SIZE) {
                        atlas_w = SPRITE_SIZE;
                    }
                    if (atlas_h > SPRITE_SIZE) {
                        atlas_h = SPRITE_SIZE;
                    }

                    P[indPlayer].SprAtlas[atlas_i] = create_bitmap(atlas_w, atlas_h);
                    if (!P[indPlayer].SprAtlas[atlas_i]) {
                        destroy_bitmap(Spr_Aux);
                        indAnim = 29;
                        continue;
                    }

                    P[indPlayer].TotalDeFramesMov[indState]++; //contagem de numero de frames de cada State (Movimento)
                    P[indPlayer].TotalDeImagensUtilizadas++; //contagem total da quantidade de frames deste personagem
                    clear_to_color(P[indPlayer].SprAtlas[atlas_i], makecol(255, 0, 255));
                    P[indPlayer].SprAtlas[atlas_i]->w = atlas_w;
                    P[indPlayer].SprAtlas[atlas_i]->h = atlas_h;

                    if (indPlayer == 1) {
                        /*P1 PALETA DE COR*/
                        if (P[1].PossuiPaletaDeCor == 1 && P1_Pallete) {
                            int x, y;
                            //etapa0: conta a quantidade de cores da paleta
                            for (int ind = 0; ind < 32; ind++) {
                                P1_ContadorDeCor = 0;
                                for (int ind = 0; ind < 32; ind++) {
                                    if (getpixel(P1_Pallete, ind, 0) != makecol(255, 0, 255)) { P1_ContadorDeCor++; }
                                }
                            }
                            //etapa1: pega as duas cores
                            for (int ind = 0; ind < P1_ContadorDeCor; ind++) {
                                P1_COR_ORIGINAL = getpixel(P1_Pallete, ind, 0); //cor0
                                P1_COR_ORIGINAL_R = getr(P1_COR_ORIGINAL);
                                P1_COR_ORIGINAL_G = getg(P1_COR_ORIGINAL);
                                P1_COR_ORIGINAL_B = getb(P1_COR_ORIGINAL);
                                P1_COR_ALTERNATIVA = getpixel(P1_Pallete, ind, P[1].DefineCorDaPaleta); //cor escolhida
                                P1_COR_ALTERNATIVA_R = getr(P1_COR_ALTERNATIVA);
                                P1_COR_ALTERNATIVA_G = getg(P1_COR_ALTERNATIVA);
                                P1_COR_ALTERNATIVA_B = getb(P1_COR_ALTERNATIVA);
                                //etapa2: faz a substituicao das cores, se a cor COR_ALTERNATIVA nao for transparente
                                int PodeTrocarAsCores = 1;
                                if (P1_COR_ALTERNATIVA_R == 255 && P1_COR_ALTERNATIVA_G == 0 && P1_COR_ALTERNATIVA_B ==
                                    255) { PodeTrocarAsCores = 0; }
                                if (PodeTrocarAsCores == 1) {
                                    for (y = 0; y < Spr_Aux->h; y++) {
                                        for (x = 0; x < Spr_Aux->w; x++) {
                                            if (getpixel(Spr_Aux, x, y) == makecol(P1_COR_ORIGINAL_R, P1_COR_ORIGINAL_G,
                                                    P1_COR_ORIGINAL_B)) {
                                                putpixel(Spr_Aux, x, y,
                                                         makecol(P1_COR_ALTERNATIVA_R,P1_COR_ALTERNATIVA_G,
                                                             P1_COR_ALTERNATIVA_B));
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    if (indPlayer == 2) {
                        /*P2 PALETA DE COR*/
                        if (P[2].PossuiPaletaDeCor == 1 && P2_Pallete) {
                            int x, y;
                            //etapa0: conta a quantidade de cores da paleta
                            for (int ind = 0; ind < 32; ind++) {
                                P2_ContadorDeCor = 0;
                                for (int ind = 0; ind < 32; ind++) {
                                    if (getpixel(P2_Pallete, ind, 0) != makecol(255, 0, 255)) { P2_ContadorDeCor++; }
                                }
                            }
                            //etapa1: pega as duas cores
                            for (int ind = 0; ind < P2_ContadorDeCor; ind++) {
                                P2_COR_ORIGINAL = getpixel(P2_Pallete, ind, 0); //cor0
                                P2_COR_ORIGINAL_R = getr(P2_COR_ORIGINAL);
                                P2_COR_ORIGINAL_G = getg(P2_COR_ORIGINAL);
                                P2_COR_ORIGINAL_B = getb(P2_COR_ORIGINAL);
                                P2_COR_ALTERNATIVA = getpixel(P2_Pallete, ind, P[2].DefineCorDaPaleta); //cor escolhida
                                P2_COR_ALTERNATIVA_R = getr(P2_COR_ALTERNATIVA);
                                P2_COR_ALTERNATIVA_G = getg(P2_COR_ALTERNATIVA);
                                P2_COR_ALTERNATIVA_B = getb(P2_COR_ALTERNATIVA);
                                //etapa2: faz a substituicao das cores, se a cor COR_ALTERNATIVA nao for transparente
                                int PodeTrocarAsCores = 1;
                                if (P2_COR_ALTERNATIVA_R == 255 && P2_COR_ALTERNATIVA_G == 0 && P2_COR_ALTERNATIVA_B ==
                                    255) { PodeTrocarAsCores = 0; }
                                if (PodeTrocarAsCores == 1) {
                                    for (y = 0; y < Spr_Aux->h; y++) {
                                        for (x = 0; x < Spr_Aux->w; x++) {
                                            if (getpixel(Spr_Aux, x, y) == makecol(P2_COR_ORIGINAL_R, P2_COR_ORIGINAL_G,
                                                    P2_COR_ORIGINAL_B)) {
                                                putpixel(Spr_Aux, x, y,
                                                         makecol(P2_COR_ALTERNATIVA_R,P2_COR_ALTERNATIVA_G,
                                                             P2_COR_ALTERNATIVA_B));
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    //--!

                    //se for Type 1 dobra o tamanho do Sprite, e abastece o Atlas
                    if (P[indPlayer].Type == 1) {
                        /* Atlas slot already allocated at 2x; stretch into it. */
                        stretch_blit(Spr_Aux, P[indPlayer].SprAtlas[P[indPlayer].TotalDeImagensUtilizadas],
                                     0, 0, Spr_Aux->w, Spr_Aux->h,
                                     0, 0, P[indPlayer].SprAtlas[P[indPlayer].TotalDeImagensUtilizadas]->w,
                                     P[indPlayer].SprAtlas[P[indPlayer].TotalDeImagensUtilizadas]->h);
                    }
                    //abastece o Atlas type2
                    if (P[indPlayer].Type == 2) {
                        const int bw = Spr_Aux->w < atlas_w ? Spr_Aux->w : atlas_w;
                        const int bh = Spr_Aux->h < atlas_h ? Spr_Aux->h : atlas_h;
                        blit(Spr_Aux, P[indPlayer].SprAtlas[P[indPlayer].TotalDeImagensUtilizadas], 0, 0, 0, 0,
                             bw, bh);
                    }
                    destroy_bitmap(Spr_Aux);
                    //tabela do Atlas
                    P[indPlayer].TableAtlas[P[indPlayer].TotalDeImagensUtilizadas].state = indState;
                    P[indPlayer].TableAtlas[P[indPlayer].TotalDeImagensUtilizadas].anim = indAnim;
                    P[indPlayer].TableAtlas[P[indPlayer].TotalDeImagensUtilizadas].image = P[indPlayer].
                            TotalDeImagensUtilizadas;
                    P[indPlayer].AtlasIndex[indState - CHAR_STATE_MIN][indAnim] =
                            (short)P[indPlayer].TotalDeImagensUtilizadas;

                    add_table_atlas(indPlayer, indState, indAnim, P[indPlayer].TotalDeImagensUtilizadas);
                } else { indAnim = 29; }
            }
            if (indState == 100) { P[indPlayer].QtdeFrames = P[indPlayer].TotalDeFramesMov[100]; }
        }

        //movimentos ignorados, pois nao sao utilizados em jogos de luta
        // A sequencia de Movs 311-316 correspondem a golpes aereos pulando para tras,
        //   assume-se que sao iguais os golpes aereos pulando para frente.
        // A sequencia 603 e 605 sao end Pulo para frente e para tras,
        //   assume-se que sao iguais o end Pulo do Pulo Neutro.
        P[indPlayer].TotalDeFramesMov[311] = P[indPlayer].TotalDeFramesMov[321]; //movimentos 311-316 ignorados
        P[indPlayer].TotalDeFramesMov[312] = P[indPlayer].TotalDeFramesMov[322]; //movimentos 311-316 ignorados
        P[indPlayer].TotalDeFramesMov[313] = P[indPlayer].TotalDeFramesMov[323]; //movimentos 311-316 ignorados
        P[indPlayer].TotalDeFramesMov[314] = P[indPlayer].TotalDeFramesMov[324]; //movimentos 311-316 ignorados
        P[indPlayer].TotalDeFramesMov[315] = P[indPlayer].TotalDeFramesMov[325]; //movimentos 311-316 ignorados
        P[indPlayer].TotalDeFramesMov[316] = P[indPlayer].TotalDeFramesMov[326]; //movimentos 311-316 ignorados
        P[indPlayer].TotalDeFramesMov[603] = P[indPlayer].TotalDeFramesMov[604]; //movimentos 603 e 605 ignorados
        P[indPlayer].TotalDeFramesMov[605] = P[indPlayer].TotalDeFramesMov[604]; //movimentos 603 e 605 ignorados

        // Mirror atlas index for aliased states (same images as forward/neutral variants)
        for (int a = 0; a < MAX_ANIM_FRAMES; a++) {
            P[indPlayer].AtlasIndex[311 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[321 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[312 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[322 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[313 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[323 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[314 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[324 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[315 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[325 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[316 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[326 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[603 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[604 - CHAR_STATE_MIN][a];
            P[indPlayer].AtlasIndex[605 - CHAR_STATE_MIN][a] = P[indPlayer].AtlasIndex[604 - CHAR_STATE_MIN][a];
        }

        load_chbox_cache_for_player(indPlayer);
        load_move_cache(indPlayer);

        if (indPlayer == 1) { player_state(1, 100, 0, P[indPlayer].QtdeFrames); }
        if (indPlayer == 2) { player_state(2, 100, 0, P[indPlayer].QtdeFrames); }

        destroy_bitmap(P1_Pallete);
        destroy_bitmap(P2_Pallete);
    }

    //cria o char vazio
    for (int ind = 1; ind <= 2; ind++) {
        if (P[ind].TotalDeImagensUtilizadas == -1) {
            P[ind].TotalDeImagensUtilizadas = 0;
            BITMAP *Spr_Aux = load_bitmap("data/system/char_generic2x.png", NULL);
            if (!Spr_Aux) {
                continue;
            }
            int aw = Spr_Aux->w > 0 ? Spr_Aux->w : 1;
            int ah = Spr_Aux->h > 0 ? Spr_Aux->h : 1;
            if (aw > SPRITE_SIZE) {
                aw = SPRITE_SIZE;
            }
            if (ah > SPRITE_SIZE) {
                ah = SPRITE_SIZE;
            }
            if (P[ind].SprAtlas[0]) {
                destroy_bitmap(P[ind].SprAtlas[0]);
            }
            P[ind].SprAtlas[0] = create_bitmap(aw, ah);
            if (!P[ind].SprAtlas[0]) {
                destroy_bitmap(Spr_Aux);
                continue;
            }
            clear_to_color(P[ind].SprAtlas[0], makecol(255, 0, 255));
            P[ind].SprAtlas[0]->w = aw;
            P[ind].SprAtlas[0]->h = ah;
            blit(Spr_Aux, P[ind].SprAtlas[0], 0, 0, 0, 0, aw, ah);
            destroy_bitmap(Spr_Aux);
            P[ind].TableAtlas[P[ind].TotalDeImagensUtilizadas].state = 100;
            P[ind].TableAtlas[P[ind].TotalDeImagensUtilizadas].anim = 0;
            P[ind].TableAtlas[P[ind].TotalDeImagensUtilizadas].image = P[ind].TotalDeImagensUtilizadas;
            P[ind].AtlasIndex[0][0] = 0;
            load_chbox_cache_for_player(ind);
        }
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// STATES sao funcoes muito importantes para o jogo, player_state() ---------------------------------------------------------------------------[**12]
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void player_state(int Player, int State, int IndexAnim, int QtdeFrames) {
    //for(int ind=1;ind<=2;ind++){

    int ind = Player;

    P[ind].State = State;
    P[ind].State = State;

    P[ind].IndexAnim = IndexAnim;
    P[ind].QtdeFrames = QtdeFrames;

    if (ind == 1) { draw_chboxes_p1(); }
    if (ind == 2) { draw_chboxes_p2(); }

    char P1_Caminho[99];
    if (ind == 1) {
        sprintf(P1_Caminho, "data/chars/%s/char.ini", P[ind].Name);
        set_config_file(P1_Caminho);
    }

    char P2_Caminho[99];
    if (ind == 2) {
        sprintf(P2_Caminho, "data/chars/%s/char.ini", P[ind].Name);
        set_config_file(P2_Caminho);
    }

    P[ind].Vspeed_temp = P[ind].Vspeed;
    P[ind].Hspeed_temp = P[ind].Hspeed;
    P[ind].Gravity_temp = P[ind].Gravity;

    if (P[ind].State >= 100) { sprintf(P[ind].State_s, "%i", P[ind].State); }
    if (P[ind].State < 100) { sprintf(P[ind].State_s, "0%i", P[ind].State); }

    apply_char_move(ind, P[ind].State, QtdeFrames);

    //Altera a Energia
    P[ind].Energy += P[ind].EnergyChange;
    if (P[ind].Energy > MAX_ENERGY) { P[ind].Energy = MAX_ENERGY; }
    if (P[ind].Energy < 0) { P[ind].Energy = 0; }

    //Altera o Special
    P[ind].Special += P[ind].SpecialChange;
    if (P[ind].Special > MAX_SPECIAL) { P[ind].Special = MAX_SPECIAL; }
    if (P[ind].Special < 0) { P[ind].Special = 0; }

    //Mov Automatico ao andar
    if ((P[ind].State == 410 || P[ind].State == 420) && P[ind].Hspeed == 0) {
        P[ind].Hspeed = 2;
        if (P[ind].State == 410) { P[ind].Hspeed = -2; }
    }

    //Mov Automatico ao pular
    if ((P[ind].State == 310 || P[ind].State == 300 || P[ind].State == 320) && (
            P[ind].Vspeed == 0 && P[ind].Gravity == 0)) {
        if (P[ind].State == 300) {
            P[ind].Vspeed = -12;
            P[ind].Gravity = 0.6;
        }
        if (P[ind].State == 310) {
            P[ind].Vspeed = -12;
            P[ind].Gravity = 0.6;
            P[ind].Hspeed = -3;
        }
        if (P[ind].State == 320) {
            P[ind].Vspeed = -12;
            P[ind].Gravity = 0.6;
            P[ind].Hspeed = 3;
        }
    }

    //Mov Automatico reversao aerea
    if ((P[ind].State == 507) && (P[ind].Vspeed == 0 && P[ind].Gravity == 0)) {
        P[ind].Vspeed = -8;
        P[ind].Gravity = 0.5;
        P[ind].Hspeed = -4;
    }

    //Mov Automatico ao cair
    if ((P[ind].State == 550) && (P[ind].Vspeed == 0 && P[ind].Gravity == 0)) {
        P[ind].Vspeed = -8;
        P[ind].Gravity = 0.5;
        P[ind].Hspeed = -1;
    }

    //Mov Automatico ao cair2
    if ((P[ind].State == 551) && (P[ind].Vspeed == 0 && P[ind].Gravity == 0)) {
        P[ind].Vspeed = -1;
        P[ind].Gravity = 0.3;
        P[ind].Hspeed = -1;
    }

    //Mov Automatico ao cair por KO
    if ((P[ind].State == 570)) {
        P[ind].Vspeed = -6;
        P[ind].Gravity = 0.3;
        P[ind].Hspeed = -2;
    }

    //Mov Automatico ao cair2 por KO
    if ((P[ind].State == 571)) {
        P[ind].Vspeed = -1;
        P[ind].Gravity = 0.1;
        P[ind].Hspeed = -1;
    }

    //inverte a velocidade hotizontal se estiver do lado direto da tela
    if (P[ind].Lado == -1) {
        P[ind].Hspeed = P[ind].Hspeed * -1;
    }

    //Atribui atributos do pulo em golpes aereos
    if (P[ind].State == 301 || P[ind].State == 302 || P[ind].State == 303
        || P[ind].State == 304 || P[ind].State == 305 || P[ind].State == 306
        || P[ind].State == 311 || P[ind].State == 312 || P[ind].State == 313
        || P[ind].State == 314 || P[ind].State == 315 || P[ind].State == 316
        || P[ind].State == 321 || P[ind].State == 322 || P[ind].State == 323
        || P[ind].State == 324 || P[ind].State == 325 || P[ind].State == 326) {
        P[ind].Hspeed = P[ind].Hspeed_temp;
        P[ind].Vspeed = P[ind].Vspeed_temp;
        P[ind].Gravity = P[ind].Gravity_temp;
    }

    //}

    //special
    if (P[ind].State >= 700) {
        if (ind == 1) {
            sprintf(P1_Caminho, "data/chars/%s/special.ini", P[ind].Name);
            set_config_file(P1_Caminho);
        }
        if (ind == 2) {
            sprintf(P2_Caminho, "data/chars/%s/special.ini", P[ind].Name);
            set_config_file(P2_Caminho);
        }
        // XAlign and YAlign stay on the char.ini values. The special.ini reads were already disabled.
        apply_special_move(ind);
    }

    /*
        //debug - caso especial, char vazio
        if (strcmp (P[ind].Name_Display,"-")==0){
        allegro_message("Char Empty");
        }
    */
}

///////////////////////////////////////////////////////////////////////////////
// DESENHA HIT e COLISION BOXES -----------------------------------------------
///////////////////////////////////////////////////////////////////////////////

// draw_chboxes_p1(), draw_chboxes_p2(), draw_chboxes_editor(), check_collision(), and apply_hit() moved to hamoopi_collision.c

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CRIA NOVA FIREBALL ---------------------------------------------------------------------------------------------------------------------------
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void new_fireball(int Player) {
    char P1_Caminho[99];
    char P2_Caminho[99];
    char P1_Caminho_sp[99];
    char P2_Caminho_sp[99];

    if (P[Player].State == 700 && P[Player].TotalDeFramesMov[701] > -1 && P[Player].QtdeMagias == 0) {
        if (Player == 1) {
            sprintf(P1_Caminho, "data/chars/%s/char.ini", P[Player].Name);
            set_config_file(P1_Caminho);
        }
        if (Player == 2) {
            sprintf(P2_Caminho, "data/chars/%s/char.ini", P[Player].Name);
            set_config_file(P2_Caminho);
        }

        P[Player].QtdeMagias++;
        Fireball[Player].Ativa = 1;
        Fireball[Player].Direcao = P[Player].Lado;
        Fireball[Player].State = 701;
        sprintf(Fireball[Player].State_s, "%i", Fireball[Player].State);
        Fireball[Player].XAlign = get_config_int(Fireball[Player].State_s, "XAlign", 0);
        Fireball[Player].YAlign = get_config_int(Fireball[Player].State_s, "YAlign", 0);
        Fireball[Player].TotalFrames = P[Player].TotalDeFramesMov[701];
        //Fireball[Player].StartFrame=time;
        if (Player == 1) {
            //tem q verificar a força de variacao tb (DMG), vou implementar depois.
            //V1 = fraco, V2 = medio, V3 = forte
            if (ForcaDoGolpeP1 == 1) {
                if (Fireball[Player].TotalFrames >= 0) {
                    P1_Fireball_FrameTimes[0] = get_config_int("701", "V1_FrameTime_00", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 1) {
                    P1_Fireball_FrameTimes[1] = get_config_int("701", "V1_FrameTime_01", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 2) {
                    P1_Fireball_FrameTimes[2] = get_config_int("701", "V1_FrameTime_02", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 3) {
                    P1_Fireball_FrameTimes[3] = get_config_int("701", "V1_FrameTime_03", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 4) {
                    P1_Fireball_FrameTimes[4] = get_config_int("701", "V1_FrameTime_04", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 5) {
                    P1_Fireball_FrameTimes[5] = get_config_int("701", "V1_FrameTime_05", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 6) {
                    P1_Fireball_FrameTimes[6] = get_config_int("701", "V1_FrameTime_06", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 7) {
                    P1_Fireball_FrameTimes[7] = get_config_int("701", "V1_FrameTime_07", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 8) {
                    P1_Fireball_FrameTimes[8] = get_config_int("701", "V1_FrameTime_08", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 9) {
                    P1_Fireball_FrameTimes[9] = get_config_int("701", "V1_FrameTime_09", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 10) {
                    P1_Fireball_FrameTimes[10] = get_config_int("701", "V1_FrameTime_10", DEFAULT_FRAME_TIME) - 1;
                }
            }
            if (ForcaDoGolpeP1 == 2) {
                if (Fireball[Player].TotalFrames >= 0) {
                    P1_Fireball_FrameTimes[0] = get_config_int("701", "V2_FrameTime_00", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 1) {
                    P1_Fireball_FrameTimes[1] = get_config_int("701", "V2_FrameTime_01", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 2) {
                    P1_Fireball_FrameTimes[2] = get_config_int("701", "V2_FrameTime_02", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 3) {
                    P1_Fireball_FrameTimes[3] = get_config_int("701", "V2_FrameTime_03", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 4) {
                    P1_Fireball_FrameTimes[4] = get_config_int("701", "V2_FrameTime_04", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 5) {
                    P1_Fireball_FrameTimes[5] = get_config_int("701", "V2_FrameTime_05", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 6) {
                    P1_Fireball_FrameTimes[6] = get_config_int("701", "V2_FrameTime_06", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 7) {
                    P1_Fireball_FrameTimes[7] = get_config_int("701", "V2_FrameTime_07", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 8) {
                    P1_Fireball_FrameTimes[8] = get_config_int("701", "V2_FrameTime_08", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 9) {
                    P1_Fireball_FrameTimes[9] = get_config_int("701", "V2_FrameTime_09", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 10) {
                    P1_Fireball_FrameTimes[10] = get_config_int("701", "V2_FrameTime_10", DEFAULT_FRAME_TIME) - 1;
                }
            }
            if (ForcaDoGolpeP1 == 3) {
                if (Fireball[Player].TotalFrames >= 0) {
                    P1_Fireball_FrameTimes[0] = get_config_int("701", "V3_FrameTime_00", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 1) {
                    P1_Fireball_FrameTimes[1] = get_config_int("701", "V3_FrameTime_01", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 2) {
                    P1_Fireball_FrameTimes[2] = get_config_int("701", "V3_FrameTime_02", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 3) {
                    P1_Fireball_FrameTimes[3] = get_config_int("701", "V3_FrameTime_03", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 4) {
                    P1_Fireball_FrameTimes[4] = get_config_int("701", "V3_FrameTime_04", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 5) {
                    P1_Fireball_FrameTimes[5] = get_config_int("701", "V3_FrameTime_05", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 6) {
                    P1_Fireball_FrameTimes[6] = get_config_int("701", "V3_FrameTime_06", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 7) {
                    P1_Fireball_FrameTimes[7] = get_config_int("701", "V3_FrameTime_07", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 8) {
                    P1_Fireball_FrameTimes[8] = get_config_int("701", "V3_FrameTime_08", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 9) {
                    P1_Fireball_FrameTimes[9] = get_config_int("701", "V3_FrameTime_09", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 10) {
                    P1_Fireball_FrameTimes[10] = get_config_int("701", "V3_FrameTime_10", DEFAULT_FRAME_TIME) - 1;
                }
            }
            P1_Fireball_FrameTime = P1_Fireball_FrameTimes[0];

            sprintf(P1_Caminho_sp, "data/chars/%s/special.ini", P[Player].Name);
            set_config_file(P1_Caminho_sp);

            int LocalPosX = get_config_int(Fireball[Player].State_s, "LocalPosX", 0);
            int LocalPosY = get_config_int(Fireball[Player].State_s, "LocalPosY", 0);
            Fireball[Player].x = P[Player].x + (LocalPosX * Fireball[Player].Direcao);
            Fireball[Player].y = P[Player].y + LocalPosY;
            Fireball[Player].HSpeed = get_config_int("701", "HSpeed", 4) - 1;
            Fireball[Player].HSpeed += 1;
            Fireball[Player].VSpeed = get_config_int("701", "VSpeed", -1) - 1;
            Fireball[Player].VSpeed += 1;
            Fireball[Player].ThrowFireball = get_config_int(P[Player].State_s, "ThrowFireball", 1);

            sprintf(P1_Caminho_sp, "data/chars/%s/chbox.ini", P[Player].Name);
            set_config_file(P1_Caminho_sp);
            P1_Fireball_HurtBox01x1 = get_config_int("701_00", "HurtBox01x1", -15);
            P1_Fireball_HurtBox01y1 = get_config_int("701_00", "HurtBox01y1", -15);
            P1_Fireball_HurtBox01x2 = get_config_int("701_00", "HurtBox01x2", 15);
            P1_Fireball_HurtBox01y2 = get_config_int("701_00", "HurtBox01y2", 15);
            P1_Fireball_HitBox01x1 = get_config_int("701_00", "HitBox01x1", -10);
            P1_Fireball_HitBox01y1 = get_config_int("701_00", "HitBox01y1", -10);
            P1_Fireball_HitBox01x2 = get_config_int("701_00", "HitBox01x2", -10);
            P1_Fireball_HitBox01y2 = get_config_int("701_00", "HitBox01y2", -10);
        }

        if (Player == 2) {
            //tem q verificar a força de variacao tb (DMG), vou implementar depois.
            //V1 = fraco, V2 = medio, V3 = forte
            if (ForcaDoGolpeP2 == 1) {
                if (Fireball[Player].TotalFrames >= 0) {
                    P2_Fireball_FrameTimes[0] = get_config_int("701", "V1_FrameTime_00", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 1) {
                    P2_Fireball_FrameTimes[1] = get_config_int("701", "V1_FrameTime_01", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 2) {
                    P2_Fireball_FrameTimes[2] = get_config_int("701", "V1_FrameTime_02", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 3) {
                    P2_Fireball_FrameTimes[3] = get_config_int("701", "V1_FrameTime_03", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 4) {
                    P2_Fireball_FrameTimes[4] = get_config_int("701", "V1_FrameTime_04", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 5) {
                    P2_Fireball_FrameTimes[5] = get_config_int("701", "V1_FrameTime_05", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 6) {
                    P2_Fireball_FrameTimes[6] = get_config_int("701", "V1_FrameTime_06", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 7) {
                    P2_Fireball_FrameTimes[7] = get_config_int("701", "V1_FrameTime_07", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 8) {
                    P2_Fireball_FrameTimes[8] = get_config_int("701", "V1_FrameTime_08", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 9) {
                    P2_Fireball_FrameTimes[9] = get_config_int("701", "V1_FrameTime_09", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 10) {
                    P2_Fireball_FrameTimes[10] = get_config_int("701", "V1_FrameTime_10", DEFAULT_FRAME_TIME) - 1;
                }
            }
            if (ForcaDoGolpeP2 == 2) {
                if (Fireball[Player].TotalFrames >= 0) {
                    P2_Fireball_FrameTimes[0] = get_config_int("701", "V2_FrameTime_00", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 1) {
                    P2_Fireball_FrameTimes[1] = get_config_int("701", "V2_FrameTime_01", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 2) {
                    P2_Fireball_FrameTimes[2] = get_config_int("701", "V2_FrameTime_02", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 3) {
                    P2_Fireball_FrameTimes[3] = get_config_int("701", "V2_FrameTime_03", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 4) {
                    P2_Fireball_FrameTimes[4] = get_config_int("701", "V2_FrameTime_04", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 5) {
                    P2_Fireball_FrameTimes[5] = get_config_int("701", "V2_FrameTime_05", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 6) {
                    P2_Fireball_FrameTimes[6] = get_config_int("701", "V2_FrameTime_06", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 7) {
                    P2_Fireball_FrameTimes[7] = get_config_int("701", "V2_FrameTime_07", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 8) {
                    P2_Fireball_FrameTimes[8] = get_config_int("701", "V2_FrameTime_08", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 9) {
                    P2_Fireball_FrameTimes[9] = get_config_int("701", "V2_FrameTime_09", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 10) {
                    P2_Fireball_FrameTimes[10] = get_config_int("701", "V2_FrameTime_10", DEFAULT_FRAME_TIME) - 1;
                }
            }
            if (ForcaDoGolpeP2 == 3) {
                if (Fireball[Player].TotalFrames >= 0) {
                    P2_Fireball_FrameTimes[0] = get_config_int("701", "V3_FrameTime_00", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 1) {
                    P2_Fireball_FrameTimes[1] = get_config_int("701", "V3_FrameTime_01", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 2) {
                    P2_Fireball_FrameTimes[2] = get_config_int("701", "V3_FrameTime_02", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 3) {
                    P2_Fireball_FrameTimes[3] = get_config_int("701", "V3_FrameTime_03", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 4) {
                    P2_Fireball_FrameTimes[4] = get_config_int("701", "V3_FrameTime_04", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 5) {
                    P2_Fireball_FrameTimes[5] = get_config_int("701", "V3_FrameTime_05", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 6) {
                    P2_Fireball_FrameTimes[6] = get_config_int("701", "V3_FrameTime_06", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 7) {
                    P2_Fireball_FrameTimes[7] = get_config_int("701", "V3_FrameTime_07", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 8) {
                    P2_Fireball_FrameTimes[8] = get_config_int("701", "V3_FrameTime_08", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 9) {
                    P2_Fireball_FrameTimes[9] = get_config_int("701", "V3_FrameTime_09", DEFAULT_FRAME_TIME) - 1;
                }
                if (Fireball[Player].TotalFrames >= 10) {
                    P2_Fireball_FrameTimes[10] = get_config_int("701", "V3_FrameTime_10", DEFAULT_FRAME_TIME) - 1;
                }
            }
            P2_Fireball_FrameTime = P2_Fireball_FrameTimes[0];

            sprintf(P2_Caminho_sp, "data/chars/%s/special.ini", P[Player].Name);
            set_config_file(P2_Caminho_sp);

            int LocalPosX = get_config_int(Fireball[Player].State_s, "LocalPosX", 0);
            int LocalPosY = get_config_int(Fireball[Player].State_s, "LocalPosY", 0);
            Fireball[Player].x = P[Player].x + (LocalPosX * Fireball[Player].Direcao);
            Fireball[Player].y = P[Player].y + LocalPosY;
            Fireball[Player].HSpeed = get_config_int("701", "HSpeed", 4) - 1;
            Fireball[Player].HSpeed += 1;
            Fireball[Player].VSpeed = get_config_int("701", "VSpeed", -1) - 1;
            Fireball[Player].VSpeed += 1;
            Fireball[Player].ThrowFireball = get_config_int(P[Player].State_s, "ThrowFireball", 1);

            sprintf(P2_Caminho_sp, "data/chars/%s/chbox.ini", P[Player].Name);
            set_config_file(P2_Caminho_sp);
            P2_Fireball_HurtBox01x1 = get_config_int("701_00", "HurtBox01x1", -15);
            P2_Fireball_HurtBox01y1 = get_config_int("701_00", "HurtBox01y1", -15);
            P2_Fireball_HurtBox01x2 = get_config_int("701_00", "HurtBox01x2", 15);
            P2_Fireball_HurtBox01y2 = get_config_int("701_00", "HurtBox01y2", 15);
            P2_Fireball_HitBox01x1 = get_config_int("701_00", "HitBox01x1", -10);
            P2_Fireball_HitBox01y1 = get_config_int("701_00", "HitBox01y1", -10);
            P2_Fireball_HitBox01x2 = get_config_int("701_00", "HitBox01x2", -10);
            P2_Fireball_HitBox01y2 = get_config_int("701_00", "HitBox01y2", -10);
        }
    }
    if (P[Player].State != 700) {
        Fireball[Player].Ativa = 0;
        Fireball[Player].x = -9999;
        Fireball[Player].y = -9999;
    }
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// CRIA NOVO HITSPARK ---------------------------------------------------------------------------------------------------------------------------
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void new_hitbox(int Qtde_HitBoxes) {
    //if ( colisaoxP2==1 ){
    Qtde_HitBox++;

    //SONS DE HIT
    if (colisaoxP1 == 1) {
        if (ForcaDoGolpeP2 == 1) { PlaySoundHitLvl1 = 1; }
        if (ForcaDoGolpeP2 == 2) { PlaySoundHitLvl2 = 1; }
        if (ForcaDoGolpeP2 == 3) { PlaySoundHitLvl3 = 1; }
    }
    if (colisaoxP2 == 1) {
        if (ForcaDoGolpeP1 == 1) { PlaySoundHitLvl1 = 1; }
        if (ForcaDoGolpeP1 == 2) { PlaySoundHitLvl2 = 1; }
        if (ForcaDoGolpeP1 == 3) { PlaySoundHitLvl3 = 1; }
    }

    if (colisaoxP2 == 1) {
        HitSpark[Qtde_HitBoxes].x = P1_Hit_x;
        HitSpark[Qtde_HitBoxes].y = P1_Hit_y;
        if (ForcaDoGolpeP1 == 1) {
            HitSpark[Qtde_HitBoxes].Type = 991;
            HitSpark[Qtde_HitBox].XAlign = -30;
        }
        if (ForcaDoGolpeP1 == 2) {
            HitSpark[Qtde_HitBoxes].Type = 992;
            HitSpark[Qtde_HitBox].XAlign = -50;
        }
        if (ForcaDoGolpeP1 == 3) {
            HitSpark[Qtde_HitBoxes].Type = 993;
            HitSpark[Qtde_HitBox].XAlign = -65;
        }
    }
    if (colisaoxP1 == 1) {
        HitSpark[Qtde_HitBoxes].x = P2_Hit_x;
        HitSpark[Qtde_HitBoxes].y = P2_Hit_y;
        if (ForcaDoGolpeP2 == 1) {
            HitSpark[Qtde_HitBoxes].Type = 991;
            HitSpark[Qtde_HitBox].XAlign = -30;
        }
        if (ForcaDoGolpeP2 == 2) {
            HitSpark[Qtde_HitBoxes].Type = 992;
            HitSpark[Qtde_HitBox].XAlign = -50;
        }
        if (ForcaDoGolpeP2 == 3) {
            HitSpark[Qtde_HitBoxes].Type = 993;
            HitSpark[Qtde_HitBox].XAlign = -65;
        }
    }

    HitSpark[Qtde_HitBoxes].StartFrame = frame_count;
    HitSpark[Qtde_HitBoxes].FrameTime = 1;
    HitSpark[Qtde_HitBoxes].TotalFrames = 5;
    HitSpark[Qtde_HitBoxes].IndexAnim = 0;
    HitSpark[Qtde_HitBoxes].YAlign = HitSpark[Qtde_HitBoxes].XAlign;
    //}
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// ADITIVO TABLE ATLAS --------------------------------------------------------------------------------------------------------------------------
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void add_table_atlas(int PlayerInd, int State, int AnimIndex, int TotImg) {
    int line = TotImg;
    int ind = PlayerInd;
    P[ind].State = State;
    P[ind].IndexAnim = AnimIndex;

    //char.ini
    char P1_Caminho[99];
    char P2_Caminho[99];
    if (ind == 1) {
        sprintf(P1_Caminho, "data/chars/%s/char.ini", P[ind].Name);
        set_config_file(P1_Caminho);
    }
    if (ind == 2) {
        sprintf(P2_Caminho, "data/chars/%s/char.ini", P[ind].Name);
        set_config_file(P2_Caminho);
    }

    //strcpy(P[ind].Name_Display, (char *)get_config_string("Info", "Name", "-"));

    //-----------------------------------------------------------------------------------------------------------------

    if (P[ind].IndexAnim == 0) {
        snprintf(P[ind].State_s, sizeof(P[ind].State_s), "%d", P[ind].State); //State String

        if (P[ind].State < 700) {
            P[ind].TableAtlas[line].x_align = get_config_int(P[ind].State_s, "XAlign", P[ind].Largura/2);
            P[ind].TableAtlas[line].y_align = get_config_int(P[ind].State_s, "YAlign", P[ind].Altura);
            P[ind].TableAtlas[line].x = get_config_int(P[ind].State_s, "X", -5555);
            P[ind].TableAtlas[line].y = get_config_int(P[ind].State_s, "Y", -5555);
            P[ind].TableAtlas[line].vspeed = get_config_float(P[ind].State_s, "VSpeed", -5555);
            P[ind].TableAtlas[line].hspeed = get_config_float(P[ind].State_s, "HSpeed", -5555);
            P[ind].TableAtlas[line].gravity = get_config_float(P[ind].State_s, "Gravity", -5555);
            P[ind].TableAtlas[line].friction = get_config_float(P[ind].State_s, "Friction", -5555);
            P[ind].TableAtlas[line].energy_change = get_config_int(P[ind].State_s, "EnergyChange", -5555);
            P[ind].TableAtlas[line].special_change = get_config_int(P[ind].State_s, "SpecialChange", -5555);
            P[ind].TableAtlas[line].visible = get_config_int(P[ind].State_s, "Visible", -5555);
            P[ind].TableAtlas[line].room_limit = get_config_int(P[ind].State_s, "RoomLimit", -5555);
            strcpy(P[ind].HitType, (char *)get_config_string(P[ind].State_s, "HitType","Normal"));
            //pega o hittype em char
            //if (strcmp (P[ind].HitType,"")==0){ P[ind].TableAtlas[line].hit_type = -5555; }
            if (strcmp(P[ind].HitType, "Normal") == 0) { P[ind].TableAtlas[line].hit_type = 1; }
            if (strcmp(P[ind].HitType, "Fall") == 0) { P[ind].TableAtlas[line].hit_type = 2; }
            P[ind].TableAtlas[line].change_state = get_config_int(P[ind].State_s, "ChangeState", -5555);
            P[ind].TableAtlas[line].freeze = get_config_int(P[ind].State_s, "Freeze", -5555);
            P[ind].TableAtlas[line].color = get_config_int(P[ind].State_s, "Color", -5555);
            strcpy(P[ind].HitStack, (char *)get_config_string(P[ind].State_s, "HitStack","Multi"));
            //pega o hitstack em char
            //if (strcmp (P[ind].HitStack,"")==0){ P[ind].TableAtlas[line].hit_stack = -5555; }
            if (strcmp(P[ind].HitStack, "Single") == 0) { P[ind].TableAtlas[line].hit_stack = 1; }
            if (strcmp(P[ind].HitStack, "Multi") == 0) { P[ind].TableAtlas[line].hit_stack = 2; }
        }

        if (P[ind].State >= 700) {
            //carrega X e do char.ini
            P[ind].TableAtlas[line].x_align = get_config_int(P[ind].State_s, "XAlign", P[ind].Largura/2);
            P[ind].TableAtlas[line].y_align = get_config_int(P[ind].State_s, "YAlign", P[ind].Altura);

            //special.ini
            if (ind == 1) {
                sprintf(P1_Caminho, "data/chars/%s/special.ini", P[ind].Name);
                set_config_file(P1_Caminho);
            }
            if (ind == 2) {
                sprintf(P2_Caminho, "data/chars/%s/special.ini", P[ind].Name);
                set_config_file(P2_Caminho);
            }

            P[ind].TableAtlas[line].x = get_config_int(P[ind].State_s, "X", -5555);
            P[ind].TableAtlas[line].y = get_config_int(P[ind].State_s, "Y", -5555);
            P[ind].TableAtlas[line].vspeed = get_config_float(P[ind].State_s, "VSpeed", -5555);
            P[ind].TableAtlas[line].hspeed = get_config_float(P[ind].State_s, "HSpeed", -5555);
            P[ind].TableAtlas[line].gravity = get_config_float(P[ind].State_s, "Gravity", -5555);
            P[ind].TableAtlas[line].friction = get_config_float(P[ind].State_s, "Friction", -5555);
            P[ind].TableAtlas[line].energy_change = get_config_int(P[ind].State_s, "EnergyChange", -5555);
            P[ind].TableAtlas[line].special_change = get_config_int(P[ind].State_s, "SpecialChange", -5555);
            P[ind].TableAtlas[line].visible = get_config_int(P[ind].State_s, "Visible", -5555);
            P[ind].TableAtlas[line].room_limit = get_config_int(P[ind].State_s, "RoomLimit", -5555);
            strcpy(P[ind].HitType, (char *)get_config_string(P[ind].State_s, "HitType","Normal"));
            //pega o hittype em char
            //if (strcmp (P[ind].HitType,"")==0){ P[ind].TableAtlas[line].hit_type = -5555; }
            if (strcmp(P[ind].HitType, "Normal") == 0) { P[ind].TableAtlas[line].hit_type = 1; }
            if (strcmp(P[ind].HitType, "Fall") == 0) { P[ind].TableAtlas[line].hit_type = 2; }
            P[ind].TableAtlas[line].change_state = get_config_int(P[ind].State_s, "ChangeState", -5555);
            P[ind].TableAtlas[line].freeze = get_config_int(P[ind].State_s, "Freeze", -5555);
            P[ind].TableAtlas[line].color = get_config_int(P[ind].State_s, "Color", -5555);
            strcpy(P[ind].HitStack, (char *)get_config_string(P[ind].State_s, "HitStack","Multi"));
            //pega o hitstack em char
            //if (strcmp (P[ind].HitStack,"")==0){ P[ind].TableAtlas[line].hit_stack = -5555; }
            if (strcmp(P[ind].HitStack, "Single") == 0) { P[ind].TableAtlas[line].hit_stack = 1; }
            if (strcmp(P[ind].HitStack, "Multi") == 0) { P[ind].TableAtlas[line].hit_stack = 2; }
        }
    } //fim "P[ind].IndexAnim==0"

    //-----------------------------------------------------------------------------------------------------------------

    if (P[ind].IndexAnim > 0) {
        if (P[ind].IndexAnim < 10) { sprintf(P[ind].State_s, "%i_0%i", P[ind].State, P[ind].IndexAnim); } //State String
        if (P[ind].IndexAnim >= 10) { sprintf(P[ind].State_s, "%i_%i", P[ind].State, P[ind].IndexAnim); } //State String

        if (P[ind].State < 700) {
            P[ind].TableAtlas[line].x_align = get_config_int(P[ind].State_s, "XAlign", -5555);
            P[ind].TableAtlas[line].y_align = get_config_int(P[ind].State_s, "YAlign", -5555);
            P[ind].TableAtlas[line].x = get_config_int(P[ind].State_s, "X", -5555);
            P[ind].TableAtlas[line].y = get_config_int(P[ind].State_s, "Y", -5555);
            P[ind].TableAtlas[line].vspeed = get_config_float(P[ind].State_s, "VSpeed", -5555);
            P[ind].TableAtlas[line].hspeed = get_config_float(P[ind].State_s, "HSpeed", -5555);
            P[ind].TableAtlas[line].gravity = get_config_float(P[ind].State_s, "Gravity", -5555);
            P[ind].TableAtlas[line].friction = get_config_float(P[ind].State_s, "Friction", -5555);
            P[ind].TableAtlas[line].energy_change = get_config_int(P[ind].State_s, "EnergyChange", -5555);
            P[ind].TableAtlas[line].special_change = get_config_int(P[ind].State_s, "SpecialChange", -5555);
            P[ind].TableAtlas[line].visible = get_config_int(P[ind].State_s, "Visible", -5555);
            P[ind].TableAtlas[line].room_limit = get_config_int(P[ind].State_s, "RoomLimit", -5555);
            strcpy(P[ind].HitType, (char *)get_config_string(P[ind].State_s, "HitType","")); //pega o hittype em char
            if (strcmp(P[ind].HitType, "") == 0) { P[ind].TableAtlas[line].hit_type = -5555; }
            if (strcmp(P[ind].HitType, "Normal") == 0) { P[ind].TableAtlas[line].hit_type = 1; }
            if (strcmp(P[ind].HitType, "Fall") == 0) { P[ind].TableAtlas[line].hit_type = 2; }
            P[ind].TableAtlas[line].change_state = get_config_int(P[ind].State_s, "ChangeState", -5555);
            P[ind].TableAtlas[line].freeze = get_config_int(P[ind].State_s, "Freeze", -5555);
            P[ind].TableAtlas[line].color = get_config_int(P[ind].State_s, "Color", -5555);
            strcpy(P[ind].HitStack, (char *)get_config_string(P[ind].State_s, "HitStack","")); //pega o hitstack em char
            if (strcmp(P[ind].HitStack, "") == 0) { P[ind].TableAtlas[line].hit_stack = -5555; }
            if (strcmp(P[ind].HitStack, "Single") == 0) { P[ind].TableAtlas[line].hit_stack = 1; }
            if (strcmp(P[ind].HitStack, "Multi") == 0) { P[ind].TableAtlas[line].hit_stack = 2; }
        }

        if (P[ind].State >= 700) {
            //carrega X e do char.ini
            P[ind].TableAtlas[line].x_align = get_config_int(P[ind].State_s, "XAlign", -5555);
            P[ind].TableAtlas[line].y_align = get_config_int(P[ind].State_s, "YAlign", -5555);

            //special.ini
            if (ind == 1) {
                sprintf(P1_Caminho, "data/chars/%s/special.ini", P[ind].Name);
                set_config_file(P1_Caminho);
            }
            if (ind == 2) {
                sprintf(P2_Caminho, "data/chars/%s/special.ini", P[ind].Name);
                set_config_file(P2_Caminho);
            }

            P[ind].TableAtlas[line].x = get_config_int(P[ind].State_s, "X", -5555);
            P[ind].TableAtlas[line].y = get_config_int(P[ind].State_s, "Y", -5555);
            P[ind].TableAtlas[line].vspeed = get_config_float(P[ind].State_s, "VSpeed", -5555);
            P[ind].TableAtlas[line].hspeed = get_config_float(P[ind].State_s, "HSpeed", -5555);
            P[ind].TableAtlas[line].gravity = get_config_float(P[ind].State_s, "Gravity", -5555);
            P[ind].TableAtlas[line].friction = get_config_float(P[ind].State_s, "Friction", -5555);
            P[ind].TableAtlas[line].energy_change = get_config_int(P[ind].State_s, "EnergyChange", -5555);
            P[ind].TableAtlas[line].special_change = get_config_int(P[ind].State_s, "SpecialChange", -5555);
            P[ind].TableAtlas[line].visible = get_config_int(P[ind].State_s, "Visible", -5555);
            P[ind].TableAtlas[line].room_limit = get_config_int(P[ind].State_s, "RoomLimit", -5555);
            strcpy(P[ind].HitType, (char *)get_config_string(P[ind].State_s, "HitType","")); //pega o hittype em char
            if (strcmp(P[ind].HitType, "") == 0) { P[ind].TableAtlas[line].hit_type = -5555; }
            if (strcmp(P[ind].HitType, "Normal") == 0) { P[ind].TableAtlas[line].hit_type = 1; }
            if (strcmp(P[ind].HitType, "Fall") == 0) { P[ind].TableAtlas[line].hit_type = 2; }
            P[ind].TableAtlas[line].change_state = get_config_int(P[ind].State_s, "ChangeState", -5555);
            P[ind].TableAtlas[line].freeze = get_config_int(P[ind].State_s, "Freeze", -5555);
            P[ind].TableAtlas[line].color = get_config_int(P[ind].State_s, "Color", -5555);
            strcpy(P[ind].HitStack, (char *)get_config_string(P[ind].State_s, "HitStack","")); //pega o hitstack em char
            if (strcmp(P[ind].HitStack, "") == 0) { P[ind].TableAtlas[line].hit_stack = -5555; }
            if (strcmp(P[ind].HitStack, "Single") == 0) { P[ind].TableAtlas[line].hit_stack = 1; }
            if (strcmp(P[ind].HitStack, "Multi") == 0) { P[ind].TableAtlas[line].hit_stack = 2; }
        }
    } //fim "P[ind].IndexAnim>0"
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// EDITOR SAVE CHAR.INI --------------------------------------------------------------------------------------------------------------------------
/////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////