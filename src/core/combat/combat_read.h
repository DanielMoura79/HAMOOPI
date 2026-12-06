#ifndef HAMOOPI_COMBAT_READ_H
#define HAMOOPI_COMBAT_READ_H

#include "chbox.h"
#include "fight_types.h"

struct MatchState;
struct FightMoveset;

typedef enum {
    PROJECTILE_ABSENT, PROJECTILE_WINDUP, PROJECTILE_FLIGHT, PROJECTILE_IMPACT
} ProjectilePhase;

typedef struct {
    FightS16 x;
    FightS16 y;
    FightU16 frame;
    FightU8 visible;
    FightU8 flipped;
    FightU8 phase;
} ProjectileRead;

typedef struct {
    FightS16 x;
    FightS16 y;
    FightS16 energy;
    FightS16 red_energy;
    FightS16 special;
    FightU16 state;
    FightU16 move_index;
    FightU16 frame;
    FightU16 hitstop;
    FightS8 facing;
    FightU8 flipped;
    FightU8 shaking;
    ProjectileRead projectile;
    FightU16 frame_count;
    FightS16 horizontal_speed, vertical_speed_tenths, gravity_tenths;
    FightU8 visible, attack_strength, knockdown_attack, single_hit;
    FightS16 floor_y;
} FighterRead;

typedef struct {
    FightU8 direction;
    FightU8 button;
} FightInputRead;

typedef struct {
    FightU16 startup;
    FightU16 active;
    FightU16 recovery;
} FightFrameData;

/* World positions are in whole pixels. Player indices are 0 and 1. */
void match_read_fighters(const struct MatchState *match, FighterRead out[2]);
FightU16 match_read_fighter_state(const struct MatchState *match, FightU8 player);
/* Update the snapshot whenever a step changes fighter state. */
FightU8 match_step_read(struct MatchState *match, FightU16 input_a, FightU16 input_b, FightU16 elapsed,
                        FighterRead out[2]);
/* Artwork arrays follow the moveset order. Unknown states use the first entry. */
FightU16 combat_read_move_index(const struct FightMoveset *moveset, FightU16 state);

/* Debug queries run only when their panel is visible. Input slots start at 1, newest first. */
int match_read_box(const struct MatchState *match, FightU8 player, FightBoxKind kind, ChBox *out);
/* Authored boxes are indexed from zero, including empty slots. */
int match_read_box_at(const struct MatchState *match, FightU8 player, FightBoxKind kind, FightU8 index, ChBox *out);
void match_read_input(const struct MatchState *match, FightU8 player, FightU8 slot, FightInputRead *out);
FightU16 match_read_frame_duration(const struct MatchState *match, FightU8 player);
void match_read_frame_data(const struct MatchState *match, FightU8 player, FightFrameData *out);

#endif
