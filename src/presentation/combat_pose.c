#include "combat_pose.h"
#include "../game_data/combat/roster.h"

extern const CombatPoseAnchor ryu_pose_anchors[];
extern const CombatPoseAnchor tpl_pose_anchors[];

const CombatPoseAnchor *combat_pose_anchors(FightU8 kind) {
    return kind == 0 ? tpl_pose_anchors : ryu_pose_anchors;
}

const CombatPoseAnchor *combat_projectile_anchor(void) {
    return &ryu_pose_anchors[combat_read_move_index(&ryu_moveset, 701)];
}

FightS16 combat_camera_follow(FightS16 left, FightS16 right, FightS16 stage_width, FightS16 screen_width) {
    long target = ((long)left + right - screen_width) / 2;
    FightS16 limit = stage_width - screen_width;
    if (target <= 0 || limit <= 0) {
        return 0;
    }
    return target >= limit ? limit : (FightS16)target;
}

void combat_view_prepare(CombatView *view, const FighterRead *a, const FighterRead *b) {
    if (a->hitstop || b->hitstop) {
        view->shake = (FightS8)-view->shake;
    }
}

void combat_view_vertical(CombatView *view, FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    if (grounded) {
        view->air_travel[player] = 0;
    } else {
        view->air_travel[player] += velocity - (FightS16)gravity;
    }
}

static FightS16 horizontal_anchor(const CombatPoseAnchor *pose, int flipped) {
    return flipped ? (FightS16)pose->width - (FightS16)pose->anchor_x : (FightS16)pose->anchor_x;
}

void combat_pose_body(const FighterRead *fighter, const CombatPoseAnchor *art,
                      const CombatView *view, CombatPose *pose) {
    pose->flipped = fighter->flipped;
    pose->x = fighter->x - horizontal_anchor(art, pose->flipped) - view->camera_x;
    if (fighter->shaking) {
        pose->x += view->shake;
    }
    pose->y = fighter->y - (FightS16)art->anchor_y;
}

void combat_pose_projectile(const ProjectileRead *projectile, const CombatPoseAnchor *art,
                            const CombatView *view, CombatPose *pose) {
    pose->flipped = projectile->flipped;
    pose->x = projectile->x - horizontal_anchor(art, pose->flipped) - view->camera_x;
    pose->y = projectile->y - (FightS16)art->anchor_y;
}
