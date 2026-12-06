#ifndef HAMOOPI_SPECIAL_INPUT_H
#define HAMOOPI_SPECIAL_INPUT_H

enum { SPECIAL_INPUT_SLOTS = 16, SPECIAL_INPUT_WINDOW = 105 };

typedef struct {
    int direction;
    int button;
    int age;
} SpecialInputSlot;

/* History is newest first. A configured pattern can be provided oldest first. */
int special_input_matches(const SpecialInputSlot *history, const int *pattern, int count,
                          int facing, int reverse_pattern);
/* Protected by the pattern length, with an optional age before the first command. */
int special_input_in_window(const SpecialInputSlot *history, int count, int include_oldest_age);
int special_input_strength(int button);

/* Numpad directions, mirrored when the fighter faces left.
   1 and 3 swap, 4 and 6 swap, 7 and 9 swap. A step is mirrored once. */
int special_input_mirror_step(int step);

/* 1 when this buffer step counts toward the special.
   A direction equal to the pattern counts. Otherwise the negated button
   must be the pattern, or one punch for -7, or one kick for -8. */
int special_input_step_matches(int direction, int button, int pattern);

#endif
