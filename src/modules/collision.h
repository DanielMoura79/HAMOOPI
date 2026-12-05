#ifndef HAMOOPI_COLLISION_H
#define HAMOOPI_COLLISION_H

#include "../backend/platform_compat.h"
#include "../core/types.h"
#include "../core/globals.h"
#include "../modules/player.h"

/* Caixa local do sprite. P1 grava ausência como -5555, P2 como +5555. */
typedef struct ChBox {
    int x1;
    int y1;
    int x2;
    int y2;
} ChBox;

enum {
    CHBOX_MARK_P1 = -5555,
    CHBOX_MARK_P2 = 5555
};

int chbox_mark(int player);
int chbox_usable(const ChBox *box, int mark);
int chbox_count_present(const ChBox *boxes, int count, int mark);
void chbox_load_current(int player, ChBox hit[MAX_HITBOXES], ChBox hurt[MAX_HURTBOXES]);
ChBox chbox_world(int px, int py, int lado, const ChBox *local);
void chbox_order_x(ChBox *box, int clamp_left);
int chbox_overlap(const ChBox *hurt, const ChBox *hit);
void draw_player_chboxes(BITMAP *dest, int player, int cam_x, int cam_y, int filled);
void debug_print_chboxes(BITMAP *dest, FONT *font, int player,
                         int x, int y, int color, int align_right,
                         int show_hit, int hit_color, const char *hit_label);

void Checar_Colisao();
void Aplicar_HIT();
void Draw_CHBoxes_P1();
void Draw_CHBoxes_P2();
void Draw_CHBoxes_ED();

#endif // HAMOOPI_COLLISION_H
