#include "combat_pose.h"
#include "../game_data/combat/roster.h"

extern const CombatPoseAnchor ryu_pose_anchors[];
extern const CombatPoseAnchor tpl_pose_anchors[];

FightU16 combat_pose_index(const FightMoveset *moveset, const FightMove *move) {
    return (FightU16)(move - moveset->moves);
}

void combat_view_prepare(CombatView *view, const Fighter *a, const Fighter *b) {
    if (a->hitpause || b->hitpause) {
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

static const CombatPoseAnchor *anchor(const FightMoveset *moveset, const FightMove *move) {
    const CombatPoseAnchor *table = moveset == &tpl_moveset ? tpl_pose_anchors : ryu_pose_anchors;
    return &table[combat_pose_index(moveset, move)];
}

static FightS16 horizontal_anchor(const CombatPoseAnchor *pose, int flipped) {
    return flipped ? (FightS16)pose->width - (FightS16)pose->anchor_x : (FightS16)pose->anchor_x;
}

void combat_pose_body(const Fighter *fighter, const CombatView *view, CombatPose *pose) {
    const CombatPoseAnchor *art = anchor(fighter->moveset, fighter->move);
    int turn = fighter->state == 607 || fighter->state == 608;

    pose->flipped = turn ? fighter->lado > 0 : fighter->lado < 0;
    pose->x = fighter->x - horizontal_anchor(art, pose->flipped) - view->camera_x;
    if (fighter->hit_received && fighter->hitpause) {
        pose->x += view->shake;
    }
    pose->y = (FightS16)(fighter->y_tenth / 10) - (FightS16)art->anchor_y;
}

void combat_pose_projectile(const Fighter *fighter, const CombatView *view, CombatPose *pose) {
    const FightMoveset *moveset = fighter->moveset->projectiles;
    const CombatPoseAnchor *art = anchor(moveset, fighter_move(moveset, 701));

    pose->flipped = fighter->ball_lado < 0;
    pose->x = fighter->ball_x - horizontal_anchor(art, pose->flipped) - view->camera_x;
    pose->y = fighter->ball_y - (FightS16)art->anchor_y;
}
