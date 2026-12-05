#include "hit_spark.h"

#include "fighter.h"
#include "spark.h"
#include "spark_anim.h"

/* play.c stores FrameTime 1 and advances when frame_count > start + time, so each frame lasts 2. */
#define SPARK_FRAMES 6
#define SPARK_TIME 2
#define SPARK_SLOTS 2

typedef struct {
    Sprite *sprite;
    const SpriteDefinition *def;
    u16 anchor_x;
    u16 anchor_y;
    u16 frame;
    u16 timer;
    s16 x;
    s16 y;
    u8 on;
    u8 def_dirty;
} SparkSlot;

static SparkSlot slots[SPARK_SLOTS];

static const SpriteDefinition *kind_def(u16 tier) {
    if (tier == 2) {
        return &spark_992;
    }
    if (tier == 3) {
        return &spark_993;
    }
    return &spark_991;
}

static u16 kind_anchor_x(u16 tier) {
    if (tier == 2) {
        return SPARK_992_AX;
    }
    if (tier == 3) {
        return SPARK_993_AX;
    }
    return SPARK_991_AX;
}

static u16 kind_anchor_y(u16 tier) {
    if (tier == 2) {
        return SPARK_992_AY;
    }
    if (tier == 3) {
        return SPARK_993_AY;
    }
    return SPARK_991_AY;
}

void hit_spark_init(Sprite *a, Sprite *b) {
    slots[0].sprite = a;
    slots[1].sprite = b;
    slots[0].on = 0;
    slots[1].on = 0;
    SPR_setVisibility(a, HIDDEN);
    SPR_setVisibility(b, HIDDEN);
}

void hit_spark_clear(void) {
    u16 i;
    for (i = 0; i < SPARK_SLOTS; i++) {
        slots[i].on = 0;
        if (slots[i].sprite) {
            SPR_setVisibility(slots[i].sprite, HIDDEN);
        }
    }
}

void hit_spark_spawn(s16 x, s16 y, u16 tier) {
    SparkSlot *slot = 0;
    u16 i;
    u16 oldest = 0;
    for (i = 0; i < SPARK_SLOTS; i++) {
        if (!slots[i].on) {
            slot = &slots[i];
            break;
        }
        if (slots[i].frame >= slots[oldest].frame) {
            oldest = i;
        }
    }
    if (!slot) {
        slot = &slots[oldest];
    }
    slot->def = kind_def(tier);
    slot->anchor_x = kind_anchor_x(tier);
    slot->anchor_y = kind_anchor_y(tier);
    slot->frame = 0;
    slot->timer = 0;
    slot->x = x;
    slot->y = y;
    slot->on = 1;
    slot->def_dirty = 1;
}

void hit_spark_place(s16 camera_x) {
    u16 i;
    for (i = 0; i < SPARK_SLOTS; i++) {
        SparkSlot *slot = &slots[i];
        if (!slot->on) {
            SPR_setVisibility(slot->sprite, HIDDEN);
            continue;
        }
        if (slot->timer >= SPARK_TIME) {
            slot->timer = 0;
            slot->frame++;
            if (slot->frame >= SPARK_FRAMES) {
                slot->on = 0;
                SPR_setVisibility(slot->sprite, HIDDEN);
                continue;
            }
        }
        if (slot->def_dirty) {
            sprite_set_definition(slot->sprite, slot->def);
            slot->def_dirty = 0;
        }
        SPR_setVisibility(slot->sprite, VISIBLE);
        SPR_setAnimAndFrame(slot->sprite, 0, slot->frame);
        SPR_setPosition(slot->sprite,
                        (s16)(slot->x - (s16)slot->anchor_x - camera_x),
                        (s16)(slot->y - (s16)slot->anchor_y));
        slot->timer++;
    }
}
