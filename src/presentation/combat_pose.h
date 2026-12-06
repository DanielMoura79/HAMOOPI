#ifndef HAMOOPI_COMBAT_POSE_H
#define HAMOOPI_COMBAT_POSE_H

#include "../core/combat/combat_read.h"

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

const CombatPoseAnchor *combat_pose_anchors(FightU8 kind);
const CombatPoseAnchor *combat_projectile_anchor(void);
FightS16 combat_camera_follow(FightS16 left, FightS16 right, FightS16 stage_width, FightS16 screen_width);
void combat_view_prepare(CombatView *view, const FighterRead *a, const FighterRead *b);
void combat_view_vertical(CombatView *view, FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded);
void combat_pose_body(const FighterRead *fighter, const CombatPoseAnchor *art,
                      const CombatView *view, CombatPose *pose);
void combat_pose_projectile(const ProjectileRead *projectile, const CombatPoseAnchor *art,
                            const CombatView *view, CombatPose *pose);

#endif
