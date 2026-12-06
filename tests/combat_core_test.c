#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "core/combat/fight_input.h"
#include "core/combat/fight_limits.h"
#include "core/combat/hit.h"
#include "game_data/combat/roster.h"

static int attacks, impacts, sparks;
static int ascent, landings;

void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact) {
    assert(player == 0);
    if (impact) {
        assert(sample == FIGHT_SOUND_HIT3);
        impacts++;
    } else {
        assert(sample == FIGHT_SOUND_ATTACK3);
        attacks++;
    }
}

void fight_emit_impact(FightS16 x, FightS16 y, FightU16 tier) {
    assert(x > 0 && y < FLOOR_Y && tier == 3);
    sparks++;
}

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    assert(player <= 1);
    if (grounded) {
        assert(velocity == 0 && gravity == 0);
        landings++;
    } else if (velocity < 0) {
        assert(gravity > 0);
        ascent++;
    }
}

int main(void) {
    Fighter left, right;
    int i;

    hit_clear();
    fighter_init(&left, 0, &ryu_moveset, 176, 1);
    fighter_init(&right, 1, &tpl_moveset, 224, -1);
    fighter_step_pair(&left, &right, FIGHT_HEAVY_PUNCH, 0, 0);
    assert(left.state == 103 && attacks == 1);
    assert(left.energy == MAX_ENERGY && right.energy == MAX_ENERGY);
    for (i = 0; i < 30; i++) {
        hit_resolve(&left, &right);
        fighter_step_pair(&left, &right, 0, 0, 0);
    }
    assert(!hit_ko() && right.energy == MAX_ENERGY - 150);
    assert(impacts == 1 && sparks == 1);

    fighter_init(&left, 0, &ryu_moveset, 176, 1);
    landings = 0;
    ascent = 0;
    fighter_step_pair(&left, &right, FIGHT_UP, 0, 0);
    assert(left.state == 604);
    for (i = 0; i < 20 && !ascent; i++) {
        fighter_step_pair(&left, &right, 0, 0, 0);
    }
    assert(left.y_tenth < FLOOR_Y * 10 && ascent == 1);
    for (i = 0; i < 60; i++) {
        fighter_step_pair(&left, &right, 0, 0, 0);
    }
    assert(left.y_tenth == FLOOR_Y * 10 && landings == 1);
    return 0;
}
