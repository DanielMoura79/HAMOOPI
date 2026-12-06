#include "combat_read.h"

#include "hit.h"
#include "match.h"

static void read_fighter(const Fighter *fighter, FighterRead *out) {
    int turn = fighter->state == 607 || fighter->state == 608;
    out->x = fighter->x;
    out->y = (FightS16)(fighter->y_tenth / 10);
    out->floor_y = (FightS16)(fighter->floor_tenth / 10);
    out->energy = fighter->energy;
    out->red_energy = fighter->red_energy;
    out->special = fighter->special;
    out->state = fighter->state;
    out->move_index = (FightU16)(fighter->move - fighter->moveset->moves);
    out->frame = fighter->frame;
    out->hitstop = fighter->hitpause;
    out->facing = fighter->lado;
    out->flipped = turn ? fighter->lado > 0 : fighter->lado < 0;
    out->shaking = fighter->hit_received && fighter->hitpause;
    out->projectile.phase = fighter->ball_on == 3 ? PROJECTILE_IMPACT :
                            fighter->ball_on == 2 ? PROJECTILE_FLIGHT :
                            fighter->ball_on == 1 ? PROJECTILE_WINDUP : PROJECTILE_ABSENT;
    out->projectile.visible = out->projectile.phase >= PROJECTILE_FLIGHT;
    out->projectile.x = fighter->ball_x;
    out->projectile.y = fighter->ball_y;
    out->projectile.frame = fighter->ball_frame;
    out->projectile.flipped = fighter->ball_lado < 0;
    out->frame_count = fighter->move->frames;
    out->horizontal_speed = fighter->hspeed;
    out->vertical_speed_tenths = fighter->v_tenth;
    out->gravity_tenths = (FightS16)fighter->gravity;
    out->visible = fighter->visible;
    out->attack_strength = fighter->special_tier;
    out->knockdown_attack = fighter->fall_on_hit;
    out->single_hit = fighter->single_hit;
}

FightU16 match_read_fighter_state(const MatchState *match, FightU8 player) {
    return match->fighters[player]->state;
}

void match_read_fighters(const MatchState *match, FighterRead out[2]) {
    read_fighter(match->fighters[0], &out[0]);
    read_fighter(match->fighters[1], &out[1]);
}

FightU8 match_step_read(MatchState *match, FightU16 input_a, FightU16 input_b, FightU16 elapsed,
                        FighterRead out[2]) {
    FightU8 events = match_step(match, input_a, input_b, elapsed);
    if (events) {
        match_read_fighters(match, out);
    }
    return events;
}

FightU16 combat_read_move_index(const FightMoveset *moveset, FightU16 state) {
    return (FightU16)(fighter_move(moveset, state) - moveset->moves);
}

int match_read_box_at(const MatchState *match, FightU8 player, FightBoxKind kind, FightU8 index, ChBox *out) {
    const Fighter *fighter = match->fighters[player];
    const FightProfile *profile = fighter->moveset->profile;
    const FightFrameSettings *frame;
    const ChBox *boxes;
    ChBoxOrigin origin;
    int projectile = kind == FIGHT_BOX_PROJECTILE;
    int hurt = kind == FIGHT_BOX_HURT;
    if (!profile) {
        return index == 0 && hit_world_box(fighter, kind, out);
    }
    if (projectile && fighter->ball_on != 2) {
        return 0;
    }
    frame = fighter_frame_settings(fighter, projectile ? 701 : fighter->state,
                                   projectile ? fighter->ball_frame : fighter->frame);
    if (!frame || index >= (hurt ? profile->hurt_boxes : profile->hit_boxes)) {
        return 0;
    }
    boxes = hurt ? frame->hurts : frame->hits;
    if (!boxes || boxes[index].x1 == chbox_mark(player + 1)) {
        return 0;
    }
    origin.x = projectile ? fighter->ball_x : fighter->x;
    origin.y = projectile ? fighter->ball_y : fighter->y_tenth / 10;
    origin.facing = projectile ? fighter->ball_lado : fighter->lado;
    origin.scale = 1;
    origin.y_offset = 0;
    *out = chbox_transform(&boxes[index], origin);
    return 1;
}

int match_read_box(const MatchState *match, FightU8 player, FightBoxKind kind, ChBox *out) {
    const Fighter *fighter = match->fighters[player];
    const FightProfile *profile = fighter->moveset->profile;
    int count, index;
    if (!profile) {
        return hit_world_box(fighter, kind, out);
    }
    if (kind == FIGHT_BOX_STRIKE && !fighter->attack_live) {
        return 0;
    }
    count = kind == FIGHT_BOX_HURT ? profile->hurt_boxes : profile->hit_boxes;
    for (index = 0; index < count; index++) {
        if (match_read_box_at(match, player, kind, index, out)) {
            chbox_order_x(out, kind != FIGHT_BOX_HURT);
            return 1;
        }
    }
    return 0;
}

void match_read_input(const MatchState *match, FightU8 player, FightU8 slot, FightInputRead *out) {
    const Fighter *fighter = match->fighters[player];
    out->direction = (FightU8)fighter->dir_slot[slot];
    out->button = (FightU8)fighter->bt_slot[slot];
}

FightU16 match_read_frame_duration(const MatchState *match, FightU8 player) {
    const Fighter *fighter = match->fighters[player];
    return fighter_frame_duration(fighter, fighter->frame);
}

void match_read_frame_data(const MatchState *match, FightU8 player, FightFrameData *out) {
    const Fighter *fighter = match->fighters[player];
    const FightProfile *profile = fighter->moveset->profile;
    FightU16 i;
    FightU16 duration;
    const FightBox *pose;
    int has_hit_box;

    out->startup = 0;
    out->active = 0;
    out->recovery = 0;
    for (i = 0; i < fighter->move->frames; i++) {
        duration = fighter_frame_duration(fighter, i);
        if (duration == 255) {
            break;
        }
        if (profile) {
            const FightFrameSettings *frame = fighter_frame_settings(fighter, fighter->state, i);
            has_hit_box = frame && frame->hits &&
                          chbox_count_present(frame->hits, profile->hit_boxes, chbox_mark(player + 1));
        } else {
            pose = fighter_box(fighter, fighter->state, (FightU8)i);
            has_hit_box = pose && pose->hit_on;
        }
        if (has_hit_box) {
            out->active += duration;
            out->recovery = 0;
        } else if (out->active) {
            out->recovery += duration;
        } else {
            out->startup += duration;
        }
    }
}
