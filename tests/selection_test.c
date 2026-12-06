#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

#include "core/combat/selection.h"

static void wait_steps(Selection *selection, FightU8 a, FightU8 b, int ticks) {
    while (ticks--) {
        assert(selection_step(selection, a, b) == 0);
    }
}

static void test_one_controller(void) {
    Selection selection;
    selection_start(&selection, 3, 3);
    assert(selection.fighters[0] == 0 && selection.fighters[1] == 2);
    wait_steps(&selection, SELECT_CONFIRM, 0, SELECT_READY_TICKS);
    assert(selection_step(&selection, SELECT_CONFIRM, 0) == 0);
    assert(!selection.locked[0]);
    selection_step(&selection, 0, 0);
    assert(selection_step(&selection, SELECT_LEFT, 0) == SELECT_P1_MOVED);
    assert(selection.fighters[0] == 2);
    assert(selection_step(&selection, SELECT_CONFIRM, 0) == SELECT_P1_LOCKED);
    wait_steps(&selection, SELECT_CONFIRM, 0, SELECT_HOLD_TICKS);
    assert(!selection.locked[1]);
    assert(selection_step(&selection, SELECT_RIGHT, 0) == SELECT_P2_MOVED);
    assert(selection.fighters[1] == 0);
    assert(selection_step(&selection, SELECT_CONFIRM, 0) == SELECT_P2_LOCKED);
    wait_steps(&selection, SELECT_CONFIRM, 0, SELECT_HOLD_TICKS + SELECT_READY_TICKS + 1);
    assert(selection.phase == SELECT_STAGE && selection.stage == 0);
    assert(selection_step(&selection, SELECT_RIGHT, 0) == SELECT_STAGE_MOVED);
    assert(selection.stage == 1);
    assert(selection_step(&selection, SELECT_CONFIRM, 0) == SELECT_STAGE_CONFIRMED);
    wait_steps(&selection, 0, 0, SELECT_HOLD_TICKS - 1);
    assert(selection.phase == SELECT_STAGE_LOCKED);
    wait_steps(&selection, 0, 0, 1);
    assert(selection.phase == SELECT_COMPLETE && selection.stage == 1);
}

static void test_two_controllers(void) {
    Selection selection;
    selection_start(&selection, 3, 3);
    wait_steps(&selection, 0, 0, SELECT_READY_TICKS);
    assert(selection_step(&selection, 0, SELECT_CONFIRM) == SELECT_P2_LOCKED);
    selection_step(&selection, 0, SELECT_CANCEL);
    assert(!selection.locked[1]);
    assert(selection_step(&selection, SELECT_CONFIRM, SELECT_CONFIRM) == (SELECT_P1_LOCKED | SELECT_P2_LOCKED));
    wait_steps(&selection, 0, 0, SELECT_HOLD_TICKS + SELECT_READY_TICKS);
    assert(selection_step(&selection, 0, SELECT_LEFT) == 0);
    assert(selection_step(&selection, 0, SELECT_RIGHT) == SELECT_STAGE_MOVED);
    assert(selection_step(&selection, SELECT_RIGHT, 0) == 0);
    wait_steps(&selection, 0, 0, 1);
    assert(selection_step(&selection, 0, SELECT_RIGHT) == SELECT_STAGE_MOVED);
    assert(selection.stage == 2);
    wait_steps(&selection, 0, 0, 1);
    assert(selection_step(&selection, 0, SELECT_RIGHT) == 0);
    assert(selection.stage == 2);
}

int main(void) {
    test_one_controller();
    test_two_controllers();
    return 0;
}
