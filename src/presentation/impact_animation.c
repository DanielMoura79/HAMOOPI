#include "impact_animation.h"

enum { IMPACT_FRAMES = 6, IMPACT_FRAME_TICKS = 2 };

void impact_clear(ImpactAnimation *slots) {
    FightU8 i;
    for (i = 0; i < IMPACT_SLOTS; i++) {
        slots[i].active = 0;
    }
}

void impact_spawn(ImpactAnimation *slots, FightS16 x, FightS16 y, FightU16 tier) {
    ImpactAnimation *slot;
    FightU8 i;
    FightU8 oldest = 0;
    for (i = 0; i < IMPACT_SLOTS; i++) {
        if (!slots[i].active) {
            oldest = i;
            break;
        }
        if (slots[i].frame >= slots[oldest].frame) {
            oldest = i;
        }
    }
    slot = &slots[oldest];
    slot->x = x;
    slot->y = y;
    slot->tier = tier == 2 || tier == 3 ? (FightU8)tier : 1;
    slot->frame = 0;
    slot->timer = 0;
    slot->active = 1;
    slot->fresh = 1;
}

void impact_tick(ImpactAnimation *impact) {
    if (!impact->active) {
        return;
    }
    if (impact->timer >= IMPACT_FRAME_TICKS) {
        impact->timer = 0;
        if (++impact->frame >= IMPACT_FRAMES) {
            impact->active = 0;
            return;
        }
    }
    impact->timer++;
}
