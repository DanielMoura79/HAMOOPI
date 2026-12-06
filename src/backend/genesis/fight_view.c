#include "fight_view.h"
#include <genesis.h>
#include "../../game_data/combat/roster.h"

#include "../../presentation/combat_pose.h"
#include "shadow_moves.h"
#include "tpl_shadow_moves.h"

typedef struct {
    Sprite *body;
    Sprite *ball;
    Sprite *shadow;
    const FightMove *move;
    u16 frame;
    u16 shadow_state;
    u16 shadow_frame;
} FighterSprites;

extern const SpriteDefinition *const ryu_sprites[];
extern const SpriteDefinition *const tpl_sprites[];

static FighterSprites sprites[2];
static CombatView camera = {0, 1, {0, 0}};

void sprite_set_definition(Sprite *sprite, const SpriteDefinition *def) {
    if (SPR_setDefinition(sprite, def)) {
        return;
    }
    SPR_defragVRAM();
    SPR_setDefinition(sprite, def);
}

static const SpriteDefinition *move_sprite(const FightMoveset *data, const FightMove *move) {
    const SpriteDefinition *const *table = data == &tpl_moveset ? tpl_sprites : ryu_sprites;
    return table[combat_pose_index(data, move)];
}

const SpriteDefinition *fight_view_sprite(u8 kind, u16 state) {
    const FightMoveset *data = console_moveset(kind);
    return move_sprite(data, fighter_move(data, state));
}

void fight_view_bind(u8 player, Sprite *body, Sprite *projectile, Sprite *shadow) {
    FighterSprites *view = &sprites[player];
    view->body = body;
    view->ball = projectile;
    view->shadow = shadow;
    view->move = 0;
    view->frame = 0xffff;
    view->shadow_state = 0xffff;
    view->shadow_frame = 0xffff;
    sprite_set_definition(projectile, fight_view_sprite(1, 701));
    SPR_setAnimAndFrame(projectile, 0, 0);
}

void fighter_shake_prepare(const Fighter *a, const Fighter *b) {
    combat_view_prepare(&camera, a, b);
}

void fighter_set_camera(s16 cam) {
    camera.camera_x = cam;
}

s16 fighter_camera(void) {
    return camera.camera_x;
}

static void place_ball(const Fighter *fighter, Sprite *ball) {
    CombatPose pose;
    if (fighter->ball_on != 2) {
        SPR_setVisibility(ball, HIDDEN);
        return;
    }
    combat_pose_projectile(fighter, &camera, &pose);
    SPR_setVisibility(ball, VISIBLE);
    SPR_setHFlip(ball, pose.flipped);
    SPR_setFrame(ball, fighter->ball_frame);
    SPR_setPosition(ball, pose.x, pose.y);
}

void fighter_place(const Fighter *fighter) {
    FighterSprites *view = &sprites[fighter->player];
    const FightMove *move = fighter->move;
    CombatPose pose;

    if (view->move != move) {
        sprite_set_definition(view->body, move_sprite(fighter->moveset, move));
        view->move = move;
        view->frame = 0xffff;
    }
    if (view->frame != fighter->frame) {
        SPR_setAnimAndFrame(view->body, 0, fighter->frame);
        view->frame = fighter->frame;
    }
    combat_pose_body(fighter, &camera, &pose);
    SPR_setHFlip(view->body, pose.flipped);
    SPR_setPosition(view->body, pose.x, pose.y);
    place_ball(fighter, view->ball);
}

/* The squashed frame sits on the floor. A jump lifts it by ConstanteY/6. */
void fighter_shadow_place(const Fighter *fighter, int bitmap_flip) {
    FighterSprites *view = &sprites[fighter->player];
    const ShadowMove *sh = fighter->moveset == &tpl_moveset ? tpl_shadow_move(fighter->state) : shadow_move(fighter->state);
    int pos_flip;
    s16 pivot;
    s16 visual;
    s16 lift;
    if (!view->shadow || !sh || fighter->frame >= sh->frames) {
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
    pos_flip = fighter->lado < 0;
    pivot = (s16)sh->anchor_x;
    if (pos_flip) {
        pivot = (s16)sh->cell_w - pivot;
    }
    lift = (s16)(camera.air_travel[fighter->player] / 60);
    SPR_setVisibility(view->shadow, VISIBLE);
    SPR_setHFlip(view->shadow, bitmap_flip);
    SPR_setPosition(view->shadow,
                    fighter->x - pivot - camera.camera_x + (fighter->hit_received && fighter->hitpause ? camera.shake : 0),
                    (s16)(FLOOR_Y - visual + lift));
}

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    combat_view_vertical(&camera, player, velocity, gravity, grounded);
}
