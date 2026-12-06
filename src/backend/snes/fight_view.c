#include "fight_view.h"

#include "../../game_data/combat/roster.h"
#include "../../presentation/combat_pose.h"
#include "../../presentation/impact_animation.h"

typedef struct {
    SnesSprite *body;
    SnesSprite *ball;
    SnesSprite *shadow;
    const FightMove *move;
} FighterSprites;

extern const SnesSpriteDefinition *const ryu_sprites[];
extern const SnesSpriteDefinition *const tpl_sprites[];

static FighterSprites sprites[2];
static CombatView camera = {0, 1, {0, 0}};
static ImpactAnimation animations[IMPACT_SLOTS];
static SnesSprite *impact_sprites;

void fight_view_bind(u8 player, SnesSprite *body, SnesSprite *projectile, SnesSprite *shadow) {
    FighterSprites *view = &sprites[player];
    view->body = body;
    view->ball = projectile;
    view->shadow = shadow;
    view->move = 0;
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

void fighter_place(const Fighter *fighter) {
    FighterSprites *view = &sprites[fighter->player];
    const FightMove *move = fighter->move;
    const SnesSpriteDefinition *const *table;
    CombatPose pose;

    if (view->move != move) {
        table = fighter->moveset == &tpl_moveset ? tpl_sprites : ryu_sprites;
        view->body->definition = table[combat_pose_index(fighter->moveset, move)];
        view->move = move;
    }
    combat_pose_body(fighter, &camera, &pose);
    view->body->frame = fighter->frame;
    view->body->flipped = pose.flipped;
    view->body->x = pose.x;
    view->body->y = pose.y;

    view->shadow->visible = 1;
    view->shadow->x = fighter->x - camera.camera_x - 16;
    view->shadow->y = 196 + camera.air_travel[fighter->player] / 60;

    view->ball->visible = fighter->ball_on == 2;
    if (view->ball->visible) {
        combat_pose_projectile(fighter, &camera, &pose);
        view->ball->frame = fighter->ball_frame;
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
