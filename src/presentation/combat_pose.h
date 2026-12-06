#ifndef HAMOOPI_COMBAT_POSE_H
#define HAMOOPI_COMBAT_POSE_H

#include "../core/combat/fighter.h"

typedef struct {
    FightU16 anchor_x;
    FightU16 anchor_y;
    FightU16 width;
} CombatPoseAnchor;

typedef struct {
    FightS16 x;
    FightS16 y;
    FightU8 flipped;
} CombatPose;

typedef struct {
    FightS16 camera_x;
    FightS8 shake;
    FightS16 air_travel[2];
} CombatView;

FightU16 combat_pose_index(const FightMoveset *moveset, const FightMove *move);
void combat_view_prepare(CombatView *view, const Fighter *a, const Fighter *b);
void combat_view_vertical(CombatView *view, FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded);
void combat_pose_body(const Fighter *fighter, const CombatView *view, CombatPose *pose);
void combat_pose_projectile(const Fighter *fighter, const CombatView *view, CombatPose *pose);

#endif
