/* The desktop and packed ROM movesets can choose different attacks at the same distance. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "core/combat/fight_state.h"

int main(void) {
    assert(fight_damage(1, 0) == 50);
    assert(fight_damage(2, 0) == 100);
    assert(fight_damage(3, 0) == 150);
    assert(fight_damage(3, 225) == 225);
    FightLaunch launch;

    assert(fight_state_after_animation(101) == 100);
    assert(fight_state_after_animation(153) == 100);
    assert(fight_state_after_animation(206) == 200);
    assert(fight_state_after_animation(505) == 200);
    assert(fight_state_after_animation(603) == 310);
    assert(fight_state_after_animation(604) == 300);
    assert(fight_state_after_animation(605) == 320);
    assert(fight_state_after_animation(790) == 100);
    assert(fight_state_after_animation(611) == 611);

    assert(fight_state_standing_attack(100, 3, 59, 1) == 153);
    assert(fight_state_standing_attack(100, 3, 59, 0) == 103);
    assert(fight_state_standing_attack(100, 3, 60, 1) == 103);
    assert(fight_state_standing_attack(420, 6, 59, 1) == 156);
    assert(fight_state_standing_attack(602, 4, 60, 1) == 104);
    assert(fight_state_standing_attack(101, 1, 60, 1) == 101);
    assert(fight_state_standing_attack(101, 1, 59, 1) == 0);
    assert(fight_state_standing_attack(101, 2, 60, 1) == 0);
    assert(fight_state_standing_attack(200, 1, 60, 1) == 0);
    assert(fight_state_standing_attack(100, 0, 60, 1) == 0);

    assert(fight_state_walk_speed(410) == -2);
    assert(fight_state_walk_speed(420) == 2);
    assert(fight_state_walk_speed(100) == 0);
    assert(fight_state_launch(300, 0, &launch));
    assert(launch.keep_horizontal && launch.vertical_tenths == -120 && launch.gravity_tenths == 6);
    assert(!fight_state_launch(310, 1, &launch));
    assert(fight_state_launch(310, 0, &launch));
    assert(!launch.keep_horizontal && launch.horizontal == -3);
    assert(fight_state_launch(320, 0, &launch));
    assert(!launch.keep_horizontal && launch.horizontal == 3);
    assert(fight_state_launch(507, 0, &launch));
    assert(launch.horizontal == -4 && launch.vertical_tenths == -80 && launch.gravity_tenths == 5);
    assert(!fight_state_launch(551, 1, &launch));
    assert(fight_state_launch(551, 0, &launch));
    assert(launch.horizontal == -1 && launch.vertical_tenths == -10 && launch.gravity_tenths == 3);
    assert(fight_state_launch(570, 1, &launch));
    assert(launch.horizontal == -2 && launch.vertical_tenths == -60 && launch.gravity_tenths == 3);
    assert(fight_state_launch(571, 1, &launch));
    assert(launch.horizontal == -1 && launch.vertical_tenths == -10 && launch.gravity_tenths == 1);

    return 0;
}
