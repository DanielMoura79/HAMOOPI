#ifndef HAMOOPI_COLLISION_H
#define HAMOOPI_COLLISION_H

#include "../backend/sdl/platform_compat.h"
#include "../desktop/types.h"
#include "../desktop/globals.h"

#include "../core/combat/chbox.h"

void chbox_load_current(int player, ChBox hit[MAX_HITBOXES], ChBox hurt[MAX_HURTBOXES]);
ChBox chbox_world(int px, int py, int lado, const ChBox *local);
void draw_player_chboxes(BITMAP *dest, int player, int cam_x, int cam_y, int filled);
void debug_print_chboxes(BITMAP *dest, FONT *font, int player,
                         int x, int y, int color, int align_right,
                         int show_hit, int hit_color, const char *hit_label);

void check_collision();
void apply_hit();
void draw_chboxes_p1();
void draw_chboxes_p2();
void draw_chboxes_editor();

#endif // HAMOOPI_COLLISION_H
