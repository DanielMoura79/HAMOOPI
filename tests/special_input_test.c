#include "core/combat/special_input.h"

#include <stdio.h>

static int failed;

static void expect_int(const char *name, int got, int want) {
    if (got != want) {
        fprintf(stderr, "%s: got %d, want %d\n", name, got, want);
        failed = 1;
    }
}

int main(void) {
    expect_int("mirror down-left", special_input_mirror_step(1), 3);
    expect_int("mirror down-right", special_input_mirror_step(3), 1);
    expect_int("mirror left", special_input_mirror_step(4), 6);
    expect_int("mirror right", special_input_mirror_step(6), 4);
    expect_int("mirror up-left", special_input_mirror_step(7), 9);
    expect_int("mirror up-right", special_input_mirror_step(9), 7);
    expect_int("down stays", special_input_mirror_step(2), 2);
    expect_int("up stays", special_input_mirror_step(8), 8);
    expect_int("any punch stays", special_input_mirror_step(-7), -7);
    expect_int("mirror is its own inverse", special_input_mirror_step(special_input_mirror_step(1)), 1);

    expect_int("direction hit", special_input_step_matches(6, 0, 6), 1);
    expect_int("direction miss", special_input_step_matches(4, 0, 6), 0);
    expect_int("direction ignores the button", special_input_step_matches(4, -6, 6), 0);
    expect_int("low pattern accepts the button", special_input_step_matches(0, -1, 1), 1);

    expect_int("any punch light", special_input_step_matches(0, 1, -7), 1);
    expect_int("any punch medium", special_input_step_matches(0, 2, -7), 1);
    expect_int("any punch heavy", special_input_step_matches(0, 3, -7), 1);
    expect_int("kick is not a punch", special_input_step_matches(0, 4, -7), 0);
    expect_int("stored any-punch counts", special_input_step_matches(-7, 0, -7), 1);

    expect_int("any kick light", special_input_step_matches(0, 4, -8), 1);
    expect_int("any kick medium", special_input_step_matches(0, 5, -8), 1);
    expect_int("any kick heavy", special_input_step_matches(0, 6, -8), 1);
    expect_int("punch is not a kick", special_input_step_matches(0, 1, -8), 0);

    expect_int("exact button", special_input_step_matches(0, 2, -2), 1);
    expect_int("wrong button", special_input_step_matches(0, 1, -2), 0);

    const int configured[] = {2, 3, 6, -7};
    const int compiled[] = {-7, 6, 3, 2};
    const SpecialInputSlot slots[] = {{4, 2, 5}, {4, 0, 9}, {1, 0, 9}, {2, 0, 90}};
    expect_int("configured motion facing left", special_input_matches(slots, configured, 4, -1, 1), 1);
    expect_int("compiled motion facing left", special_input_matches(slots, compiled, 4, -1, 0), 1);
    expect_int("command faces the wrong side", special_input_matches(slots, configured, 4, 1, 1), 0);
    expect_int("age before first command excluded", special_input_in_window(slots, 4, 0), 1);
    expect_int("age before first command included", special_input_in_window(slots, 4, 1), 0);
    expect_int("medium kick strength", special_input_strength(5), 2);

    return failed ? 1 : 0;
}
