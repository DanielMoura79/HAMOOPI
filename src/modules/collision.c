#include "collision.h"
#include "player.h"
#include "../desktop/combat.h"

static void format_state_chs(int player) {
    if (P[player].IndexAnim < 10) {
        sprintf(P[player].State_chs, "%i_0%i", P[player].State, P[player].IndexAnim);
    } else {
        sprintf(P[player].State_chs, "%i_%i", P[player].State, P[player].IndexAnim);
    }
}

void draw_chboxes_p1() {
    format_state_chs(1);
}

void draw_chboxes_p2() {
    format_state_chs(2);
}

void draw_chboxes_editor() {
    ED_HitBox01x1 = -1;
    ED_HitBox01y1 = -1;
    ED_HitBox01x2 = -1;
    ED_HitBox01y2 = -1;
    ED_HitBox02x1 = -1;
    ED_HitBox02y1 = -1;
    ED_HitBox02x2 = -1;
    ED_HitBox02y2 = -1;
    ED_HitBox03x1 = -1;
    ED_HitBox03y1 = -1;
    ED_HitBox03x2 = -1;
    ED_HitBox03y2 = -1;
    ED_HitBox04x1 = -1;
    ED_HitBox04y1 = -1;
    ED_HitBox04x2 = -1;
    ED_HitBox04y2 = -1;
    ED_HitBox05x1 = -1;
    ED_HitBox05y1 = -1;
    ED_HitBox05x2 = -1;
    ED_HitBox05y2 = -1;
    ED_HitBox06x1 = -1;
    ED_HitBox06y1 = -1;
    ED_HitBox06x2 = -1;
    ED_HitBox06y2 = -1;
    ED_HitBox07x1 = -1;
    ED_HitBox07y1 = -1;
    ED_HitBox07x2 = -1;
    ED_HitBox07y2 = -1;
    ED_HitBox08x1 = -1;
    ED_HitBox08y1 = -1;
    ED_HitBox08x2 = -1;
    ED_HitBox08y2 = -1;
    ED_HitBox09x1 = -1;
    ED_HitBox09y1 = -1;
    ED_HitBox09x2 = -1;
    ED_HitBox09y2 = -1;
    ED_HurtBox01x1 = -1;
    ED_HurtBox01y1 = -1;
    ED_HurtBox01x2 = -1;
    ED_HurtBox01y2 = -1;
    ED_HurtBox02x1 = -1;
    ED_HurtBox02y1 = -1;
    ED_HurtBox02x2 = -1;
    ED_HurtBox02y2 = -1;
    ED_HurtBox03x1 = -1;
    ED_HurtBox03y1 = -1;
    ED_HurtBox03x2 = -1;
    ED_HurtBox03y2 = -1;
    ED_HurtBox04x1 = -1;
    ED_HurtBox04y1 = -1;
    ED_HurtBox04x2 = -1;
    ED_HurtBox04y2 = -1;
    ED_HurtBox05x1 = -1;
    ED_HurtBox05y1 = -1;
    ED_HurtBox05x2 = -1;
    ED_HurtBox05y2 = -1;
    ED_HurtBox06x1 = -1;
    ED_HurtBox06y1 = -1;
    ED_HurtBox06x2 = -1;
    ED_HurtBox06y2 = -1;
    ED_HurtBox07x1 = -1;
    ED_HurtBox07y1 = -1;
    ED_HurtBox07x2 = -1;
    ED_HurtBox07y2 = -1;
    ED_HurtBox08x1 = -1;
    ED_HurtBox08y1 = -1;
    ED_HurtBox08x2 = -1;
    ED_HurtBox08y2 = -1;
    ED_HurtBox09x1 = -1;
    ED_HurtBox09y1 = -1;
    ED_HurtBox09x2 = -1;
    ED_HurtBox09y2 = -1;
    ED_HitBox_tot = 0;
    ED_HurtBox_tot = 0;

    char ED_Caminho_CHBOX[99];
    char ED_State_chs[99];
    sprintf(ED_Caminho_CHBOX, "data/chars/%s/chbox.ini", ED_Name);
    if (ED_IndexAnim < 10) { sprintf(ED_State_chs, "%i_0%i", ED_State, ED_IndexAnim); }
    if (ED_IndexAnim >= 10) { sprintf(ED_State_chs, "%i_%i", ED_State, ED_IndexAnim); }

    set_config_file(ED_Caminho_CHBOX);
    ED_HitBox01x1 = get_config_int(ED_State_chs, "HitBox01x1", -5555);
    if (ED_HitBox01x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox01y1 = get_config_int(ED_State_chs, "HitBox01y1", -5555);
    ED_HitBox01x2 = get_config_int(ED_State_chs, "HitBox01x2", -5555);
    ED_HitBox01y2 = get_config_int(ED_State_chs, "HitBox01y2", -5555);
    ED_HitBox02x1 = get_config_int(ED_State_chs, "HitBox02x1", -5555);
    if (ED_HitBox02x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox02y1 = get_config_int(ED_State_chs, "HitBox02y1", -5555);
    ED_HitBox02x2 = get_config_int(ED_State_chs, "HitBox02x2", -5555);
    ED_HitBox02y2 = get_config_int(ED_State_chs, "HitBox02y2", -5555);
    ED_HitBox03x1 = get_config_int(ED_State_chs, "HitBox03x1", -5555);
    if (ED_HitBox03x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox03y1 = get_config_int(ED_State_chs, "HitBox03y1", -5555);
    ED_HitBox03x2 = get_config_int(ED_State_chs, "HitBox03x2", -5555);
    ED_HitBox03y2 = get_config_int(ED_State_chs, "HitBox03y2", -5555);
    ED_HitBox04x1 = get_config_int(ED_State_chs, "HitBox04x1", -5555);
    if (ED_HitBox04x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox04y1 = get_config_int(ED_State_chs, "HitBox04y1", -5555);
    ED_HitBox04x2 = get_config_int(ED_State_chs, "HitBox04x2", -5555);
    ED_HitBox04y2 = get_config_int(ED_State_chs, "HitBox04y2", -5555);
    ED_HitBox05x1 = get_config_int(ED_State_chs, "HitBox05x1", -5555);
    if (ED_HitBox05x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox05y1 = get_config_int(ED_State_chs, "HitBox05y1", -5555);
    ED_HitBox05x2 = get_config_int(ED_State_chs, "HitBox05x2", -5555);
    ED_HitBox05y2 = get_config_int(ED_State_chs, "HitBox05y2", -5555);
    ED_HitBox06x1 = get_config_int(ED_State_chs, "HitBox06x1", -5555);
    if (ED_HitBox06x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox06y1 = get_config_int(ED_State_chs, "HitBox06y1", -5555);
    ED_HitBox06x2 = get_config_int(ED_State_chs, "HitBox06x2", -5555);
    ED_HitBox06y2 = get_config_int(ED_State_chs, "HitBox06y2", -5555);
    ED_HitBox07x1 = get_config_int(ED_State_chs, "HitBox07x1", -5555);
    if (ED_HitBox07x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox07y1 = get_config_int(ED_State_chs, "HitBox07y1", -5555);
    ED_HitBox07x2 = get_config_int(ED_State_chs, "HitBox07x2", -5555);
    ED_HitBox07y2 = get_config_int(ED_State_chs, "HitBox07y2", -5555);
    ED_HitBox08x1 = get_config_int(ED_State_chs, "HitBox08x1", -5555);
    if (ED_HitBox08x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox08y1 = get_config_int(ED_State_chs, "HitBox08y1", -5555);
    ED_HitBox08x2 = get_config_int(ED_State_chs, "HitBox08x2", -5555);
    ED_HitBox08y2 = get_config_int(ED_State_chs, "HitBox08y2", -5555);
    ED_HitBox09x1 = get_config_int(ED_State_chs, "HitBox09x1", -5555);
    if (ED_HitBox09x1 != -5555) { ED_HitBox_tot++; }
    ED_HitBox09y1 = get_config_int(ED_State_chs, "HitBox09y1", -5555);
    ED_HitBox09x2 = get_config_int(ED_State_chs, "HitBox09x2", -5555);
    ED_HitBox09y2 = get_config_int(ED_State_chs, "HitBox09y2", -5555);
    ED_HurtBox01x1 = get_config_int(ED_State_chs, "HurtBox01x1", -5555);
    if (ED_HurtBox01x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox01y1 = get_config_int(ED_State_chs, "HurtBox01y1", -5555);
    ED_HurtBox01x2 = get_config_int(ED_State_chs, "HurtBox01x2", -5555);
    ED_HurtBox01y2 = get_config_int(ED_State_chs, "HurtBox01y2", -5555);
    ED_HurtBox02x1 = get_config_int(ED_State_chs, "HurtBox02x1", -5555);
    if (ED_HurtBox02x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox02y1 = get_config_int(ED_State_chs, "HurtBox02y1", -5555);
    ED_HurtBox02x2 = get_config_int(ED_State_chs, "HurtBox02x2", -5555);
    ED_HurtBox02y2 = get_config_int(ED_State_chs, "HurtBox02y2", -5555);
    ED_HurtBox03x1 = get_config_int(ED_State_chs, "HurtBox03x1", -5555);
    if (ED_HurtBox03x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox03y1 = get_config_int(ED_State_chs, "HurtBox03y1", -5555);
    ED_HurtBox03x2 = get_config_int(ED_State_chs, "HurtBox03x2", -5555);
    ED_HurtBox03y2 = get_config_int(ED_State_chs, "HurtBox03y2", -5555);
    ED_HurtBox04x1 = get_config_int(ED_State_chs, "HurtBox04x1", -5555);
    if (ED_HurtBox04x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox04y1 = get_config_int(ED_State_chs, "HurtBox04y1", -5555);
    ED_HurtBox04x2 = get_config_int(ED_State_chs, "HurtBox04x2", -5555);
    ED_HurtBox04y2 = get_config_int(ED_State_chs, "HurtBox04y2", -5555);
    ED_HurtBox05x1 = get_config_int(ED_State_chs, "HurtBox05x1", -5555);
    if (ED_HurtBox05x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox05y1 = get_config_int(ED_State_chs, "HurtBox05y1", -5555);
    ED_HurtBox05x2 = get_config_int(ED_State_chs, "HurtBox05x2", -5555);
    ED_HurtBox05y2 = get_config_int(ED_State_chs, "HurtBox05y2", -5555);
    ED_HurtBox06x1 = get_config_int(ED_State_chs, "HurtBox06x1", -5555);
    if (ED_HurtBox06x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox06y1 = get_config_int(ED_State_chs, "HurtBox06y1", -5555);
    ED_HurtBox06x2 = get_config_int(ED_State_chs, "HurtBox06x2", -5555);
    ED_HurtBox06y2 = get_config_int(ED_State_chs, "HurtBox06y2", -5555);
    ED_HurtBox07x1 = get_config_int(ED_State_chs, "HurtBox07x1", -5555);
    if (ED_HurtBox07x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox07y1 = get_config_int(ED_State_chs, "HurtBox07y1", -5555);
    ED_HurtBox07x2 = get_config_int(ED_State_chs, "HurtBox07x2", -5555);
    ED_HurtBox07y2 = get_config_int(ED_State_chs, "HurtBox07y2", -5555);
    ED_HurtBox08x1 = get_config_int(ED_State_chs, "HurtBox08x1", -5555);
    if (ED_HurtBox08x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox08y1 = get_config_int(ED_State_chs, "HurtBox08y1", -5555);
    ED_HurtBox08x2 = get_config_int(ED_State_chs, "HurtBox08x2", -5555);
    ED_HurtBox08y2 = get_config_int(ED_State_chs, "HurtBox08y2", -5555);
    ED_HurtBox09x1 = get_config_int(ED_State_chs, "HurtBox09x1", -5555);
    if (ED_HurtBox09x1 != -5555) { ED_HurtBox_tot++; }
    ED_HurtBox09y1 = get_config_int(ED_State_chs, "HurtBox09y1", -5555);
    ED_HurtBox09x2 = get_config_int(ED_State_chs, "HurtBox09x2", -5555);
    ED_HurtBox09y2 = get_config_int(ED_State_chs, "HurtBox09y2", -5555);
}

///////////////////////////////////////////////////////////////////////////////
// CHECAR COLISAO -------------------------------------------------------[**04]
///////////////////////////////////////////////////////////////////////////////

static ChBox chbox_make(int x1, int y1, int x2, int y2) {
    ChBox box;
    box.x1 = x1;
    box.y1 = y1;
    box.x2 = x2;
    box.y2 = y2;
    return box;
}

static void chbox_read_slot(int player, int line, int slot, int mark, ChBox *out) {
    if (line < 0) {
        *out = chbox_make(mark, mark, mark, mark);
        return;
    }
    out->x1 = P[player].ChBoxCache[line][slot][0];
    out->y1 = P[player].ChBoxCache[line][slot][1];
    out->x2 = P[player].ChBoxCache[line][slot][2];
    out->y2 = P[player].ChBoxCache[line][slot][3];
}

void chbox_load_current(int player, ChBox hit[MAX_HITBOXES], ChBox hurt[MAX_HURTBOXES]) {
    int mark = chbox_mark(player);
    int line = FindAtlasLine(player, P[player].State, P[player].IndexAnim);
    for (int b = 0; b < MAX_HITBOXES; b++) {
        chbox_read_slot(player, line, b, mark, &hit[b]);
    }
    for (int b = 0; b < MAX_HURTBOXES; b++) {
        chbox_read_slot(player, line, MAX_HITBOXES + b, mark, &hurt[b]);
    }
}

static void paint_box(BITMAP *dest, int x1, int y1, int x2, int y2, int color, int filled) {
    if (filled) {
        rectfill(dest, x1, y1, x2, y2, color);
    } else {
        rect(dest, x1, y1, x2, y2, color);
    }
}

void draw_player_chboxes(BITMAP *dest, int player, int cam_x, int cam_y, int filled) {
    const FightBoxKind kinds[] = {FIGHT_BOX_HURT, FIGHT_BOX_STRIKE};
    const int limits[] = {MAX_HURTBOXES, MAX_HITBOXES};
    const int colors[] = {makecol(0, 0, 255), makecol(255, 0, 0)};

    for (int kind = 0; kind < 2; kind++) {
        for (int i = 0; i < limits[kind]; i++) {
            ChBox box;
            if (desktop_combat_read_box(player, kinds[kind], i, &box)) {
                paint_box(dest, box.x1 * 2 - cam_x, box.y1 * 2 - cam_y,
                          box.x2 * 2 - cam_x, box.y2 * 2 - cam_y, colors[kind], filled);
            }
        }
    }
}

static void debug_box_text(BITMAP *dest, FONT *font, int align_right, int x, int y, int color,
                           const char *text) {
    if (align_right) {
        textprintf_right_ex(dest, font, x, y, color, -1, "%s", text);
    } else {
        textprintf_ex(dest, font, x, y, color, -1, "%s", text);
    }
}

static void debug_box_coords(BITMAP *dest, FONT *font, int align_right, int x, int y, int color,
                             const char *label, int index, const ChBox *box) {
    if (align_right) {
        textprintf_right_ex(dest, font, x, y, color, -1, "%s%i: %i,%i,%i,%i",
                            label, index, box->x1, box->y1, box->x2, box->y2);
    } else {
        textprintf_ex(dest, font, x, y, color, -1, "%s%i: %i,%i,%i,%i",
                      label, index, box->x1, box->y1, box->x2, box->y2);
    }
}

void debug_print_chboxes(BITMAP *dest, FONT *font, int player,
                         int x, int y, int color, int align_right,
                         int show_hit, int hit_color, const char *hit_label) {
    ChBox hit[MAX_HITBOXES];
    ChBox hurt[MAX_HURTBOXES];
    int mark = chbox_mark(player);
    int hurt_tot;
    int hit_tot;

    chbox_load_current(player, hit, hurt);
    hurt_tot = chbox_count_present(hurt, MAX_HURTBOXES, mark);
    hit_tot = chbox_count_present(hit, MAX_HITBOXES, mark);

    if (align_right) {
        textprintf_right_ex(dest, font, x, y + 10, color, -1, "HurtBox Total: %i", hurt_tot);
        textprintf_right_ex(dest, font, x, y + 20, color, -1, "HitBox Total: %i", hit_tot);
    } else {
        textprintf_ex(dest, font, x, y + 10, color, -1, "HurtBox Total: %i", hurt_tot);
        textprintf_ex(dest, font, x, y + 20, color, -1, "HitBox Total: %i", hit_tot);
    }

    for (int i = 0; i < MAX_HURTBOXES; i++) {
        int line_y = y + (3 + i) * 10;
        if (hurt[i].x1 != mark) {
            debug_box_coords(dest, font, align_right, x, line_y, color, "HurtBox", i + 1, &hurt[i]);
        } else {
            debug_box_text(dest, font, align_right, x, line_y, color, "----");
        }
    }
    for (int i = 0; i < MAX_HITBOXES; i++) {
        int line_y = y + (12 + i) * 10;
        if (hit[i].x1 != mark) {
            if (align_right) {
                textprintf_right_ex(dest, font, x, line_y, color, -1, "HitBox%i.: %i,%i,%i,%i",
                                    i + 1, hit[i].x1, hit[i].y1, hit[i].x2, hit[i].y2);
            } else {
                textprintf_ex(dest, font, x, line_y, color, -1, "HitBox%i.: %i,%i,%i,%i",
                              i + 1, hit[i].x1, hit[i].y1, hit[i].x2, hit[i].y2);
            }
        } else {
            debug_box_text(dest, font, align_right, x, line_y, color, "----");
        }
    }
    if (show_hit && hit_label) {
        debug_box_text(dest, font, align_right, x, y + 21 * 10, hit_color, hit_label);
    }
}

//Aplicar HIT
