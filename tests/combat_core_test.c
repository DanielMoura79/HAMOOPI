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
static int fireballs;

void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact) {
    assert(player == 0);
    if (impact) {
        assert(sample == FIGHT_SOUND_HIT3);
        impacts++;
    } else if (sample == FIGHT_SOUND_HADOU) {
        fireballs++;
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

static void test_configured_projectile(void) {
    static const int motion[] = {2, -7};
    static const FightCommand command = {motion, 2, 700};
    FightMoveset moves = ryu_moveset;
    FightSpecialRules rules = *moves.specials;
    Fighter left, right;
    int elapsed;

    rules.commands = &command;
    rules.command_count = 1;
    rules.projectile_release = 1;
    rules.projectile_speed = 7;
    rules.projectile_vspeed = 2;
    moves.specials = &rules;
    moves.fireball_offset_x = 33;
    moves.fireball_offset_y = -40;

    fighter_init(&left, 0, &moves, 176, 1);
    fighter_init(&right, 1, &tpl_moveset, 336, -1);
    fighter_step_pair(&left, &right, FIGHT_DOWN, 0, 0);
    fighter_step_pair(&left, &right, FIGHT_DOWN | FIGHT_LIGHT_PUNCH, 0, 0);
    assert(left.state == 700 && left.ball_on == 1 && fireballs == 1);
    for (elapsed = 0; elapsed < 20 && left.ball_on == 1; elapsed++) {
        fighter_step_pair(&left, &right, 0, 0, 0);
    }
    assert(left.ball_on == 2 && left.frame == 1);
    assert(left.ball_x == left.x + 33 && left.ball_y == FLOOR_Y - 40);
    int x = left.ball_x;
    fighter_step_pair(&left, &right, 0, 0, 0);
    assert(left.ball_x == x + 7 && left.ball_y == FLOOR_Y - 38);
}

static void test_configured_normal_hit(void) {
    static const FightNormalHit hits[] = {{103, 225, 9}};
    static const FightNormalHits normal_hits = {hits, 1};
    FightMoveset moves = ryu_moveset;
    Fighter left, right;
    int elapsed;

    moves.normal_hits = &normal_hits;
    hit_clear();
    fighter_init(&left, 0, &moves, 176, 1);
    fighter_init(&right, 1, &tpl_moveset, 224, -1);
    fighter_step_pair(&left, &right, FIGHT_HEAVY_PUNCH, 0, 0);
    for (elapsed = 0; elapsed < 30; elapsed++) {
        hit_resolve(&left, &right);
        if (right.energy != MAX_ENERGY) {
            break;
        }
        fighter_step_pair(&left, &right, 0, 0, 0);
    }
    assert(right.energy == MAX_ENERGY - 225);
    assert(left.hitpause == 9 && right.hitpause == 9);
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
    test_configured_normal_hit();
    test_configured_projectile();
    return 0;
}
