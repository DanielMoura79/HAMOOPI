#include "fight_view.h"
#include "../../core/combat/fight_limits.h"
#include "../../game_data/combat/roster.h"

#include "../../presentation/combat_pose.h"
#include "shadow_moves.h"
#include "tpl_shadow_moves.h"

typedef struct {
    Sprite *body;
    Sprite *ball;
    Sprite *shadow;
    const CombatPoseAnchor *anchors;
    u8 kind;
    u16 move_index;
    u16 frame;
    u16 shadow_state;
    u16 shadow_frame;
} FighterSprites;

extern const SpriteDefinition *const ryu_sprites[];
extern const SpriteDefinition *const tpl_sprites[];

static FighterSprites sprites[2];
static CombatView camera = {0, 1, {0, 0}};
static const CombatPoseAnchor *projectile_anchor;

void sprite_set_definition(Sprite *sprite, const SpriteDefinition *def) {
    if (SPR_setDefinition(sprite, def)) {
        return;
    }
    SPR_defragVRAM();
    SPR_setDefinition(sprite, def);
}

static const SpriteDefinition *move_sprite(u8 kind, u16 move_index) {
    const SpriteDefinition *const *table = kind == 0 ? tpl_sprites : ryu_sprites;
    return table[move_index];
}

const SpriteDefinition *fight_view_sprite(u8 kind, u16 state) {
    return move_sprite(kind, combat_read_move_index(console_moveset(kind), state));
}

void fight_view_bind(u8 player, u8 kind, Sprite *body, Sprite *projectile, Sprite *shadow) {
    FighterSprites *view = &sprites[player];
    view->body = body;
    view->ball = projectile;
    view->shadow = shadow;
    view->anchors = combat_pose_anchors(kind);
    view->kind = kind;
    view->move_index = 0xffff;
    projectile_anchor = combat_projectile_anchor();
    view->frame = 0xffff;
    view->shadow_state = 0xffff;
    view->shadow_frame = 0xffff;
    sprite_set_definition(projectile, fight_view_sprite(1, 701));
    SPR_setAnimAndFrame(projectile, 0, 0);
}

void fight_view_prepare(const FighterRead *a, const FighterRead *b) {
    combat_view_prepare(&camera, a, b);
}

void fight_view_set_camera(s16 cam) {
    camera.camera_x = cam;
}

s16 fight_view_camera(void) {
    return camera.camera_x;
}

static void place_ball(const ProjectileRead *projectile, Sprite *ball) {
    CombatPose pose;
    if (!projectile->visible) {
        SPR_setVisibility(ball, HIDDEN);
        return;
    }
    combat_pose_projectile(projectile, projectile_anchor, &camera, &pose);
    SPR_setVisibility(ball, VISIBLE);
    SPR_setHFlip(ball, pose.flipped);
    SPR_setFrame(ball, projectile->frame);
    SPR_setPosition(ball, pose.x, pose.y);
}

void fight_view_place(u8 player, const FighterRead *fighter) {
    FighterSprites *view = &sprites[player];
    u16 move_index = fighter->move_index;
    CombatPose pose;

    if (view->move_index != move_index) {
        sprite_set_definition(view->body, move_sprite(view->kind, move_index));
        view->move_index = move_index;
        view->frame = 0xffff;
    }
    if (view->frame != fighter->frame) {
        SPR_setAnimAndFrame(view->body, 0, fighter->frame);
        view->frame = fighter->frame;
    }
    combat_pose_body(fighter, &view->anchors[move_index], &camera, &pose);
    SPR_setVisibility(view->body, fighter->visible ? VISIBLE : HIDDEN);
    SPR_setHFlip(view->body, pose.flipped);
    SPR_setPosition(view->body, pose.x, pose.y);
    place_ball(&fighter->projectile, view->ball);
}

/* The squashed frame sits on the floor. A jump lifts it by ConstanteY/6. */
void fight_view_place_shadow(u8 player, const FighterRead *fighter, int bitmap_flip) {
    FighterSprites *view = &sprites[player];
    const ShadowMove *sh = view->kind == 0 ? tpl_shadow_move(fighter->state) : shadow_move(fighter->state);
    int pos_flip;
    s16 pivot;
    s16 visual;
    s16 lift;
    if (!fighter->visible || !view->shadow || !sh || fighter->frame >= sh->frames) {
        if (view->shadow) {
            SPR_setVisibility(view->shadow, HIDDEN);
        }
        return;
    }
    if (view->shadow_state != fighter->state) {
        sprite_set_definition(view->shadow, sh->sprite);
        view->shadow_state = fighter->state;
        view->shadow_frame = 0xFFFF;
    }
    if (view->shadow_frame != fighter->frame) {
        SPR_setAnimAndFrame(view->shadow, 0, fighter->frame);
        view->shadow_frame = fighter->frame;
    }
    visual = sh->visual_h[fighter->frame];
    /* 607 and 608 flip the body. The shadow follows lado, as play.c does. */
    pos_flip = fighter->facing < 0;
    pivot = (s16)sh->anchor_x;
    if (pos_flip) {
        pivot = (s16)sh->cell_w - pivot;
    }
    lift = (s16)(camera.air_travel[player] / 60);
    SPR_setVisibility(view->shadow, VISIBLE);
    SPR_setHFlip(view->shadow, bitmap_flip);
    SPR_setPosition(view->shadow,
                    fighter->x - pivot - camera.camera_x + (fighter->shaking ? camera.shake : 0),
                    (s16)(FLOOR_Y - visual + lift));
}

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    combat_view_vertical(&camera, player, velocity, gravity, grounded);
}
