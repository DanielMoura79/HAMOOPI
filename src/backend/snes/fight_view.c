#include "fight_view.h"

#include "../../presentation/combat_pose.h"
#include "../../presentation/impact_animation.h"

typedef struct {
    SnesSprite *body;
    SnesSprite *ball;
    SnesSprite *shadow;
    const CombatPoseAnchor *anchors;
    const SnesSpriteDefinition *const *definitions;
    u16 move_index;
} FighterSprites;

extern const SnesSpriteDefinition *const ryu_sprites[];
extern const SnesSpriteDefinition *const tpl_sprites[];

static FighterSprites sprites[2];
static CombatView camera = {0, 1, {0, 0}};
static const CombatPoseAnchor *projectile_anchor;
static ImpactAnimation animations[IMPACT_SLOTS];
static SnesSprite *impact_sprites;

void fight_view_bind(u8 player, u8 kind, SnesSprite *body, SnesSprite *projectile, SnesSprite *shadow) {
    FighterSprites *view = &sprites[player];
    view->body = body;
    view->ball = projectile;
    view->shadow = shadow;
    view->anchors = combat_pose_anchors(kind);
    view->definitions = kind == 0 ? tpl_sprites : ryu_sprites;
    view->move_index = 0xffff;
    projectile_anchor = combat_projectile_anchor();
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

void fight_view_place(u8 player, const FighterRead *fighter) {
    FighterSprites *view = &sprites[player];
    u16 move_index = fighter->move_index;
    CombatPose pose;

    if (view->move_index != move_index) {
        view->body->definition = view->definitions[move_index];
        view->move_index = move_index;
    }
    combat_pose_body(fighter, &view->anchors[move_index], &camera, &pose);
    view->body->visible = fighter->visible;
    view->body->frame = fighter->frame;
    view->body->flipped = pose.flipped;
    view->body->x = pose.x;
    view->body->y = pose.y;

    view->shadow->visible = fighter->visible;
    view->shadow->x = fighter->x - camera.camera_x - 16;
    view->shadow->y = fighter->floor_y - 8 + camera.air_travel[player] / 60;

    view->ball->visible = fighter->projectile.visible;
    if (view->ball->visible) {
        combat_pose_projectile(&fighter->projectile, projectile_anchor, &camera, &pose);
        view->ball->frame = fighter->projectile.frame;
        view->ball->flipped = pose.flipped;
        view->ball->x = pose.x;
        view->ball->y = pose.y;
    }
}

void hit_spark_init(SnesSprite *slots) {
    impact_sprites = slots;
    hit_spark_clear();
}

void hit_spark_clear(void) {
    u8 i;
    impact_clear(animations);
    for (i = 0; i < IMPACT_SLOTS; i++) {
        impact_sprites[i].visible = 0;
    }
}

void fight_emit_impact(FightS16 x, FightS16 y, FightU16 tier) {
    impact_spawn(animations, x, y, tier);
}

void hit_spark_place(s16 camera_x) {
    u8 i;
    for (i = 0; i < IMPACT_SLOTS; i++) {
        ImpactAnimation *animation = &animations[i];
        SnesSprite *sprite = &impact_sprites[i];
        impact_tick(animation);
        sprite->visible = animation->active;
        if (animation->active) {
            sprite->x = animation->x - camera_x;
            sprite->y = animation->y;
            sprite->frame = animation->frame;
        }
    }
}

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    combat_view_vertical(&camera, player, velocity, gravity, grounded);
}
