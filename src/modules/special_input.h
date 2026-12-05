#ifndef HAMOOPI_SPECIAL_INPUT_H
#define HAMOOPI_SPECIAL_INPUT_H

/* Numpad directions, mirrored when the fighter faces left.
   1 and 3 swap, 4 and 6 swap, 7 and 9 swap. A step is mirrored once. */
int special_input_mirror_step(int step);

/* 1 when this buffer step counts toward the special.
   A direction equal to the pattern counts. Otherwise the negated button
   must be the pattern, or one punch for -7, or one kick for -8. */
int special_input_step_matches(int direction, int button, int pattern);

#endif
