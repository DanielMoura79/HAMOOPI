#include "hit_spark.h"

#include "fight_view.h"
#include "spark.h"
#include "spark_anim.h"
#include "../../presentation/impact_animation.h"

typedef struct {
    const SpriteDefinition *definition;
    u16 anchor_x;
    u16 anchor_y;
} SparkArt;

static const SparkArt art[] = {
    {&spark_991, SPARK_991_AX, SPARK_991_AY},
    {&spark_992, SPARK_992_AX, SPARK_992_AY},
    {&spark_993, SPARK_993_AX, SPARK_993_AY}
};
static Sprite *sprites_for_impacts[IMPACT_SLOTS];
static ImpactAnimation animations[IMPACT_SLOTS];

void hit_spark_init(Sprite *a, Sprite *b) {
    sprites_for_impacts[0] = a;
    sprites_for_impacts[1] = b;
    hit_spark_clear();
}

void hit_spark_clear(void) {
    u16 i;
    impact_clear(animations);
    for (i = 0; i < IMPACT_SLOTS; i++) {
        if (sprites_for_impacts[i]) {
            SPR_setVisibility(sprites_for_impacts[i], HIDDEN);
        }
    }
}

void fight_emit_impact(FightS16 x, FightS16 y, FightU16 tier) {
    impact_spawn(animations, x, y, tier);
}

void hit_spark_place(s16 camera_x) {
    u16 i;
    for (i = 0; i < IMPACT_SLOTS; i++) {
        ImpactAnimation *animation = &animations[i];
        Sprite *sprite = sprites_for_impacts[i];
        const SparkArt *pose;
        impact_tick(animation);
        if (!animation->active) {
            SPR_setVisibility(sprite, HIDDEN);
            continue;
        }
        pose = &art[animation->tier - 1];
        if (animation->fresh) {
            sprite_set_definition(sprite, pose->definition);
            animation->fresh = 0;
        }
        SPR_setVisibility(sprite, VISIBLE);
        SPR_setAnimAndFrame(sprite, 0, animation->frame);
        SPR_setPosition(sprite, (s16)(animation->x - pose->anchor_x - camera_x),
                        (s16)(animation->y - pose->anchor_y));
    }
}
