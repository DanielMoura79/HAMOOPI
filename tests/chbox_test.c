#include "core/combat/chbox.h"

#include <stdio.h>

static int failed;

static void expect_int(const char *name, int got, int want) {
    if (got != want) {
        fprintf(stderr, "%s: got %d, want %d\n", name, got, want);
        failed = 1;
    }
}

static ChBox box(int x1, int y1, int x2, int y2) {
    ChBox value;
    value.x1 = x1;
    value.y1 = y1;
    value.x2 = x2;
    value.y2 = y2;
    return value;
}

int main(void) {
    ChBox hurt = box(0, 0, 10, 10);
    ChBox hit = box(9, 9, 20, 20);
    expect_int("overlap", chbox_overlap(&hurt, &hit), 1);

    hit = box(10, 0, 20, 10);
    expect_int("shared x edge", chbox_overlap(&hurt, &hit), 0);

    hit = box(0, 10, 10, 20);
    expect_int("shared y edge", chbox_overlap(&hurt, &hit), 0);

    hit = box(11, 0, 20, 10);
    expect_int("gap on x", chbox_overlap(&hurt, &hit), 0);

    hurt = box(0, 10, 10, 0);
    hit = box(0, 0, 10, 10);
    expect_int("unordered y", chbox_overlap(&hurt, &hit), 0);

    ChBox ordered = box(8, 3, 2, 9);
    chbox_order_x(&ordered, 0);
    expect_int("ordered x1", ordered.x1, 2);
    expect_int("ordered x2", ordered.x2, 8);
    expect_int("y1 stays", ordered.y1, 3);
    expect_int("y2 stays", ordered.y2, 9);

    ChBox clamped = box(-4, 1, 6, 2);
    chbox_order_x(&clamped, 1);
    expect_int("clamped x1", clamped.x1, 0);
    expect_int("clamped x2", clamped.x2, 6);

    ChBox open_left = box(-4, 1, 6, 2);
    chbox_order_x(&open_left, 0);
    expect_int("unclamped x1", open_left.x1, -4);

    ChBox swapped_then_clamped = box(-1, 0, -8, 4);
    chbox_order_x(&swapped_then_clamped, 1);
    expect_int("swap then clamp x1", swapped_then_clamped.x1, 0);
    expect_int("swap then clamp x2", swapped_then_clamped.x2, -1);

    expect_int("mark p1", chbox_mark(1), CHBOX_MARK_P1);
    expect_int("mark p2", chbox_mark(2), CHBOX_MARK_P2);
    expect_int("mark other", chbox_mark(0), CHBOX_MARK_P2);

    ChBox present = box(1, 2, 3, 4);
    ChBox absent = box(CHBOX_MARK_P1, CHBOX_MARK_P1, CHBOX_MARK_P1, CHBOX_MARK_P1);
    ChBox one_corner = box(1, CHBOX_MARK_P1, 3, 4);
    expect_int("usable", chbox_usable(&present, CHBOX_MARK_P1), 1);
    expect_int("absent box", chbox_usable(&absent, CHBOX_MARK_P1), 0);
    expect_int("marked corner", chbox_usable(&one_corner, CHBOX_MARK_P1), 0);

    ChBox row[4];
    row[0] = present;
    row[1] = absent;
    row[2] = present;
    row[3] = box(0, CHBOX_MARK_P1, CHBOX_MARK_P1, CHBOX_MARK_P1);
    expect_int("count uses x1", chbox_count_present(row, 4, CHBOX_MARK_P1), 3);

    ChBox strikes[] = {absent, box(5, -8, 12, 0)};
    ChBox guards[] = {box(-3, -10, 3, 0)};
    ChBoxGroup attacks = {strikes, 2, CHBOX_MARK_P1, {50, 120, -1, 2, 100}};
    ChBoxGroup targets = {guards, 1, CHBOX_MARK_P1, {42, 120, 1, 2, 100}};
    expect_int("second mirrored hitbox contacts at desktop scale", chbox_first_contact(&attacks, &targets), 2);
    attacks.origin.scale = targets.origin.scale = 1;
    attacks.origin.y_offset = targets.origin.y_offset = 0;
    expect_int("same strike at console scale", chbox_first_contact(&attacks, &targets), 2);
    targets.origin.x = 22;
    expect_int("no contacting hitboxes", chbox_first_contact(&attacks, &targets), 0);

    return failed ? 1 : 0;
}
