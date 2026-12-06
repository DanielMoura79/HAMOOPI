#ifndef HAMOOPI_FIGHT_STATE_H
#define HAMOOPI_FIGHT_STATE_H

typedef struct {
    int horizontal;
    int vertical_tenths;
    int gravity_tenths;
    int keep_horizontal;
} FightLaunch;

enum { FIGHT_DEFAULT_HIT_PAUSE = 15 };

/* A nonzero damage override comes from the move data. */
int fight_damage(int tier, int override);

/* The destination after a finite animation ends. Other states keep their ID. */
int fight_state_after_animation(int state);

/* Attack buttons use 1–3 for punches and 4–6 for kicks. Returns 0 if blocked. */
int fight_state_standing_attack(int state, int button, int distance, int has_close_move);

/* Default horizontal speed for walking when the moveset leaves it at zero. */
int fight_state_walk_speed(int state);

/* Apply a built-in jump or fall when its entry overrides the moveset.
   Horizontal speed is relative to the fighter's facing. */
int fight_state_launch(int state, int has_vertical_motion, FightLaunch *launch);

#endif
