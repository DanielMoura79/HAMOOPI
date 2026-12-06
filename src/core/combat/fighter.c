#include "fighter.h"

#include "fight_events.h"
#include "fight_input.h"
#include "fight_limits.h"
#include "fight_motion.h"
#include "fight_state.h"
#include "special_input.h"

static const FightBox *find_box(const FightBox *boxes, FightU16 count, FightU16 state, FightU8 frame) {
    FightU16 first = 0;
    while (first < count) {
        FightU16 mid = first + (count - first) / 2;
        const FightBox *pose = &boxes[mid];
        if (pose->state == state && pose->frame == frame) {
            return pose;
        }
        if (pose->state < state || (pose->state == state && pose->frame < frame)) {
            first = mid + 1;
        } else {
            count = mid;
        }
    }
    return 0;
}

const FightMove *fighter_find_move(const FightMoveset *moveset, FightU16 id) {
    const FightMove *table = moveset->moves;
    FightU16 count = moveset->move_count;
    FightU16 i;
    for (i = 0; i < count; i++) {
        if (table[i].state == id) {
            return &table[i];
        }
    }
    return 0;
}

const FightMove *fighter_move(const FightMoveset *moveset, FightU16 id) {
    const FightMove *move = fighter_find_move(moveset, id);
    return move ? move : &moveset->moves[0];
}

static const FightBox *find_pose(const Fighter *fighter, FightU16 state, FightU8 frame) {
    const FightMoveset *data = fighter->moveset;
    return find_box(data->boxes, data->box_count, state, frame);
}

const FightBox *fighter_box(const Fighter *fighter, FightU16 state, FightU8 frame) {
    if (state == fighter->state && frame == fighter->frame) {
        return fighter->pose;
    }
    return find_pose(fighter, state, frame);
}

const FightBox *fighter_projectile_box(const Fighter *fighter) {
    const FightMoveset *data = fighter->moveset->projectiles;
    return find_box(data->boxes, data->box_count, 701, (FightU8)fighter->ball_frame);
}

static const FightMove *find_move(const Fighter *fighter, FightU16 id) {
    return fighter_move(fighter->moveset, id);
}

const FightMoveSettings *fighter_state_settings(const Fighter *fighter, FightU16 state) {
    const FightProfile *profile = fighter->moveset->profile;
    const FightSpecialRules *specials = fighter->moveset->specials;
    if (profile) {
        const FightMove *move = state == fighter->state ? fighter->move : fighter_find_move(fighter->moveset, state);
        return move ? &profile->moves[move - fighter->moveset->moves] : 0;
    }
    if (specials && state >= 700) {
        int i;
        for (i = 0; i < specials->move_count; i++) {
            if (specials->moves[i].state == state) {
                return &specials->moves[i].settings;
            }
        }
    }
    return 0;
}

const FightMoveSettings *fighter_move_settings(const Fighter *fighter) {
    return fighter_state_settings(fighter, fighter->state);
}

const FightFrameSettings *fighter_frame_settings(const Fighter *fighter, FightU16 state, FightU16 frame) {
    const FightMoveSettings *settings = fighter_state_settings(fighter, state);
    if (!settings || !settings->frames) {
        return 0;
    }
    const FightMove *move = state == fighter->state ? fighter->move : fighter_find_move(fighter->moveset, state);
    if (!move || frame >= move->frames) {
        return 0;
    }
    return &settings->frames[frame];
}

static FightS16 gauge_change(FightS16 value, int change, int maximum) {
    long next = (long)value + change;
    return next < 0 ? 0 : next > maximum ? maximum : (FightS16)next;
}

static void move_x(Fighter *fighter, int delta) {
    fighter->x = (FightS16)fight_stage_clamp_x(fighter->x + delta, fighter->left_edge, fighter->right_edge);
}

void fighter_adjust_gauges(Fighter *fighter, int energy, int special) {
    fighter->energy = gauge_change(fighter->energy, energy, MAX_ENERGY);
    fighter->special = gauge_change(fighter->special, special, MAX_SPECIAL);
}

static void apply_frame_settings(Fighter *fighter) {
    const FightFrameSettings *frame = fighter_frame_settings(fighter, fighter->state, fighter->frame);
    if (!frame) {
        return;
    }
    if (frame->flags & MOVE_SET_HSPEED) {
        fighter->hspeed = (FightS16)(frame->hspeed * fighter->lado);
    }
    if (frame->flags & MOVE_SET_VSPEED) {
        fighter->v_tenth = frame->vspeed_tenth;
    }
    if (frame->flags & MOVE_SET_GRAVITY) {
        fighter->gravity = (FightU16)((FightS16)fighter->gravity + frame->gravity_tenth);
    }
    if (frame->flags & MOVE_SET_VISIBLE) {
        fighter->visible = frame->visible;
    }
    if (frame->flags & MOVE_SET_HIT_TYPE) {
        fighter->fall_on_hit = frame->fall;
    }
    if (frame->flags & MOVE_SET_HIT_STACK) {
        fighter->single_hit = frame->single;
    }
    move_x(fighter, frame->dx);
    fighter->y_tenth += frame->dy_tenth;
    fighter_adjust_gauges(fighter, frame->energy, frame->special);
}

static void enter(Fighter *fighter, FightU16 id) {
    const FightMoveSettings *settings;
    fighter->move = find_move(fighter, id);
    if (fighter->moveset->profile && fighter->move->state != id) {
        id = fighter->move->state;
    }
    fighter->state = id;
    fighter->frame = 0;
    fighter->pose = find_pose(fighter, id, 0);
    fighter->timer = 0;
    fighter->hspeed = fighter->move->hspeed;
    fighter->v_tenth = fighter->move->vspeed_tenth;
    fighter->gravity = fighter->move->gravity_tenth;
    FightLaunch launch;
    if (fighter->hspeed == 0) {
        fighter->hspeed = fight_state_walk_speed(id);
    }
    if (fight_state_launch(id, fighter->v_tenth != 0 || fighter->gravity != 0, &launch)) {
        if (!launch.keep_horizontal) {
            fighter->hspeed = launch.horizontal;
        }
        fighter->v_tenth = launch.vertical_tenths;
        fighter->gravity = launch.gravity_tenths;
    }
    if (fighter->lado < 0) {
        fighter->hspeed = (FightS16)(-fighter->hspeed);
    }

    settings = fighter_move_settings(fighter);
    if (settings) {
        fighter->visible = settings->visible;
        fighter->fall_on_hit = settings->fall;
        fighter->single_hit = settings->single;
        fighter->attack_live = 1;
        if (id < 700) {
            fighter->special_tier = (FightU8)fighter_attack_tier(id);
        }
        fighter_adjust_gauges(fighter, settings->energy, settings->special);
        apply_frame_settings(fighter);
    } else if (fighter->moveset->specials) {
        fighter->visible = 1;
    }

    if (fighter_attack_tier(id) == 1) {
        fight_emit_sound(fighter->player, FIGHT_SOUND_PUNCH, 0);
    }
    if (fighter_attack_tier(id) == 2) {
        fight_emit_sound(fighter->player, FIGHT_SOUND_ATTACK2, 0);
    }
    if (fighter_attack_tier(id) == 3) {
        fight_emit_sound(fighter->player, FIGHT_SOUND_ATTACK3, 0);
    }
}

FightU16 fighter_attack_tier(FightU16 state) {
    if (state == 101 || state == 104 || state == 151 || state == 154 || state == 201 || state == 204
        || state == 301 || state == 304 || state == 321 || state == 324) {
        return 1;
    }
    if (state == 102 || state == 105 || state == 152 || state == 155 || state == 202 || state == 205
        || state == 302 || state == 305 || state == 322 || state == 325) {
        return 2;
    }
    if (state == 103 || state == 106 || state == 153 || state == 156 || state == 203 || state == 206
        || state == 303 || state == 306 || state == 323 || state == 326) {
        return 3;
    }
    return 0;
}

static int crouching_ready(const Fighter *fighter) {
    return fighter->state == 200 || fighter->state == 601;
}

static void push_slot(Fighter *fighter, int dir, int button) {
    int i;
    for (i = 16; i >= 2; i--) {
        fighter->dir_slot[i] = fighter->dir_slot[i - 1];
        fighter->bt_slot[i] = fighter->bt_slot[i - 1];
        fighter->age_slot[i] = fighter->age_slot[i - 1];
    }
    fighter->dir_slot[1] = (FightS16)dir;
    fighter->bt_slot[1] = (FightS16)button;
    fighter->age_slot[1] = fighter->since_slot;
    if (fighter->age_slot[1] > 999) {
        fighter->age_slot[1] = 999;
    }
    fighter->since_slot = 0;
}

/* Record the direction first when the last direction and the attack arrive together. */
static void note_input(Fighter *fighter, FightU16 joy, FightU16 pressed) {
    int button = fight_input_first_attack(pressed);
    int direction = fight_input_direction(joy);
    if (direction != 0 && direction != fight_input_direction(fighter->previous)) {
        push_slot(fighter, direction, 0);
    }
    if (button) {
        push_slot(fighter, direction, button);
    }
}

static int grounded_special(const Fighter *fighter) {
    FightU16 state = fighter->state;
    return state == 100 || state == 200 || state == 410 || state == 420 || state == 601 || state == 602
        || state == 603 || state == 604 || state == 605 || state == 606 || state == 607
        || state == 101 || state == 102 || state == 103 || state == 104 || state == 105 || state == 106
        || state == 151 || state == 152 || state == 153 || state == 154 || state == 155 || state == 156;
}

/* The oldest slot's age includes time before the motion started. */
static int motion_ready(const Fighter *fighter, const int *pattern, int count, int configured) {
    SpecialInputSlot slots[SPECIAL_INPUT_SLOTS];
    int i;
    if (!grounded_special(fighter) || count < 1 || count > SPECIAL_INPUT_SLOTS) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        slots[i].direction = fighter->dir_slot[i + 1];
        slots[i].button = fighter->bt_slot[i + 1];
        slots[i].age = fighter->age_slot[i + 1];
    }
    if (!special_input_matches(slots, pattern, count, fighter->lado, configured) ||
        !special_input_in_window(slots, count, 0)) {
        return 0;
    }
    return special_input_strength(fighter->bt_slot[1]);
}

/* Arm the projectile during the windup. Its position comes from the release pose. */
static void arm_ball(Fighter *fighter, FightU16 tier) {
    const FightProfile *profile = fighter->moveset->profile;
    const FightSpecialRules *specials = fighter->moveset->specials;
    fighter->ball_on = 1;
    fighter->ball_hspeed = profile ? profile->projectile_speed : specials ? specials->projectile_speed : 4;
    fighter->ball_frame = 0;
    fighter->ball_timer = 0;
    fighter->ball_tier = tier;
    fight_emit_sound(fighter->player, FIGHT_SOUND_HADOU, 0);
}

static void read_configured_special(Fighter *fighter, const FightCommand *commands, int count) {
    int index;
    for (index = count - 1; index >= 0; index--) {
        const FightCommand *command = &commands[index];
        int tier;
        if (fighter->state == command->state || !fighter_find_move(fighter->moveset, command->state)) {
            continue;
        }
        tier = motion_ready(fighter, command->steps, command->count, 1);
        if (!tier) {
            continue;
        }
        fighter->special_tier = tier;
        enter(fighter, command->state);
        if (command->state == 700 && fighter->moveset->projectiles &&
            fighter_find_move(fighter->moveset->projectiles, 701)) {
            arm_ball(fighter, (FightU16)tier);
        } else {
            fight_emit_sound(fighter->player, command->state == 710 ? FIGHT_SOUND_TATSU :
                             fighter->moveset->uppercut_sound, 0);
        }
        return;
    }
}

static void read_special(Fighter *fighter, FightU16 pressed) {
    static const int hadouken[] = {-7, 6, 3, 2};
    static const int tatsumaki[] = {-8, 4, 1, 2};
    static const int shoryuken[] = {-7, 3, 2, 6};
    static const int shoryuken_extended[] = {-7, 6, 3, 2, 6};
    const FightProfile *profile = fighter->moveset->profile;
    const FightSpecialRules *specials = fighter->moveset->specials;
    int tier;

    if (profile || specials) {
        if (pressed) {
            read_configured_special(fighter, profile ? profile->commands : specials->commands,
                                    profile ? profile->command_count : specials->command_count);
        }
        return;
    }
    if (pressed & (FIGHT_LIGHT_PUNCH | FIGHT_MEDIUM_PUNCH | FIGHT_HEAVY_PUNCH)) {
        tier = motion_ready(fighter, shoryuken, 4, 0);
        if (!tier) {
            tier = motion_ready(fighter, shoryuken_extended, 5, 0);
        }
        if (tier) {
            fighter->special_tier = (FightU8)tier;
            enter(fighter, 720);
            fighter->attack_live = 1;
            fight_emit_sound(fighter->player, fighter->moveset->uppercut_sound, 0);
            return;
        }
        tier = motion_ready(fighter, hadouken, 4, 0);
        if (tier) {
            fighter->special_tier = (FightU8)tier;
            enter(fighter, 700);
            arm_ball(fighter, (FightU16)tier);
        }
    } else if (pressed & (FIGHT_LIGHT_KICK | FIGHT_MEDIUM_KICK | FIGHT_HEAVY_KICK)) {
        tier = motion_ready(fighter, tatsumaki, 4, 0);
        if (tier) {
            fighter->special_tier = (FightU8)tier;
            enter(fighter, 710);
            fighter->attack_live = 1;
            fight_emit_sound(fighter->player, FIGHT_SOUND_TATSU, 0);
        }
    }
}

static void projectile(Fighter *fighter) {
    const FightProfile *profile = fighter->moveset->profile;
    const FightSpecialRules *specials = fighter->moveset->specials;
    if (fighter->ball_on >= 2) {
        const FightMove *shot = fighter_move(fighter->moveset->projectiles, fighter->ball_on == 3 ? 702 : 701);
        const FightU8 *time = shot->time;
        if (fighter->ball_on == 2) {
            fighter->ball_x = (FightS16)(fighter->ball_x + fighter->ball_hspeed * fighter->ball_lado);
            fighter->ball_y += profile ? profile->projectile_vspeed : specials ? specials->projectile_vspeed : 0;
            const FightMoveSettings *settings = fighter_state_settings(fighter, 701);
            if (settings && fighter->ball_tier >= 1 && fighter->ball_tier <= 3) {
                const FightU8 *variant = settings->variant_time[fighter->ball_tier - 1];
                if (variant) {
                    time = variant;
                }
            }
            if (fighter->ball_x < -300 || fighter->ball_x > fighter->stage_width + 300) {
                fighter->ball_on = 0;
                return;
            }
        }
        if (time[fighter->ball_frame] < 255 && ++fighter->ball_timer >= time[fighter->ball_frame]) {
            fighter->ball_timer = 0;
            if (++fighter->ball_frame >= shot->frames) {
                fighter->ball_frame = 0;
                if (fighter->ball_on == 3) {
                    fighter->ball_on = 0;
                }
            }
        }
    } else if (fighter->ball_on == 1) {
        if (fighter->state != 700) {
            fighter->ball_on = 0;
        } else if (fighter->frame == (profile ? profile->projectile_release :
                                      specials ? specials->projectile_release : 3)) {
            FightS16 offset_x = fighter->moveset->fireball_offset_x;
            FightS16 offset_y = fighter->moveset->fireball_offset_y;
            fighter->ball_lado = fighter->lado;
            fighter->ball_x = (FightS16)(fighter->x + offset_x * fighter->ball_lado);
            fighter->ball_y = (FightS16)(fighter->y_tenth / 10 + offset_y);
            fighter->ball_on = 2;
        }
    }
}

static int air_attack(FightU16 state) {
    return (state >= 301 && state <= 306) || (state >= 321 && state <= 326);
}

/* The jump speeds are already facing the right way. enter() would replace them. */
static void enter_air(Fighter *fighter, FightU16 id) {
    FightS16 hspeed = fighter->hspeed;
    FightS16 v_tenth = fighter->v_tenth;
    FightU16 gravity = fighter->gravity;
    enter(fighter, id);
    fighter->hspeed = hspeed;
    fighter->v_tenth = v_tenth;
    fighter->gravity = gravity;
    fighter->attack_live = 1;
}

static void read_controls(Fighter *fighter, FightU16 joy, FightU16 pressed, FightU16 released, FightS16 mid, FightS16 other_x) {
    FightS16 gap = (FightS16)(fighter->x - other_x);
    if (gap < 0) {
        gap = (FightS16)(-gap);
    }

    if (fighter->moveset->profile) {
        FightU16 back = fighter->lado > 0 ? FIGHT_LEFT : FIGHT_RIGHT;
        if ((fighter->state == 250 || fighter->state == 450) && !(joy & back)) {
            enter(fighter, joy & FIGHT_DOWN ? 200 : 100);
        }
        if ((fighter->state == 100 || fighter->state == 410 || fighter->state == 420) &&
            (joy & FIGHT_DOWN) && fight_input_first_attack(pressed)) {
            enter(fighter, 601);
        }
    }

    if (pressed) {
        int button = fight_input_first_attack(pressed);
        int has_close = fighter->moveset->profile ?
                        fighter_find_move(fighter->moveset, (FightU16)(150 + button)) != 0 : button != 3;
        int standing = fight_state_standing_attack(fighter->state, button, gap, has_close);
        if (standing) {
            enter(fighter, (FightU16)standing);
        }
    }
    if (crouching_ready(fighter) && (pressed & FIGHT_LIGHT_PUNCH)) {
        enter(fighter, 201);
    }
    if (crouching_ready(fighter) && (pressed & FIGHT_MEDIUM_PUNCH)) {
        enter(fighter, 202);
    }
    if (crouching_ready(fighter) && (pressed & FIGHT_HEAVY_PUNCH)) {
        enter(fighter, 203);
    }
    if (crouching_ready(fighter) && (pressed & FIGHT_LIGHT_KICK)) {
        enter(fighter, 204);
    }
    if (crouching_ready(fighter) && (pressed & FIGHT_MEDIUM_KICK)) {
        enter(fighter, 205);
    }
    if (crouching_ready(fighter) && (pressed & FIGHT_HEAVY_KICK)) {
        enter(fighter, 206);
    }
    if (fighter->state == 100 && fighter->lado == 1 && (joy & FIGHT_LEFT)) {
        enter(fighter, 410);
    }
    if (fighter->state == 100 && fighter->lado == -1 && (joy & FIGHT_RIGHT)) {
        enter(fighter, 410);
    }
    if (fighter->state == 100 && fighter->lado == 1 && (joy & FIGHT_RIGHT)) {
        enter(fighter, 420);
    }
    if (fighter->state == 100 && fighter->lado == -1 && (joy & FIGHT_LEFT)) {
        enter(fighter, 420);
    }
    if ((fighter->state == 100 || fighter->state == 410 || fighter->state == 420) && (joy & FIGHT_DOWN)) {
        enter(fighter, 601);
    }
    if (fighter->state == 410 && fighter->lado == 1 && (joy & FIGHT_UP) && (joy & FIGHT_LEFT)
        && !(joy & FIGHT_RIGHT)) {
        enter(fighter, 603);
    }
    if (fighter->state == 410 && fighter->lado == -1 && (joy & FIGHT_UP) && (joy & FIGHT_RIGHT)
        && !(joy & FIGHT_LEFT)) {
        enter(fighter, 603);
    }
    if (fighter->state == 100 && (joy & FIGHT_UP) && !(joy & FIGHT_LEFT) && !(joy & FIGHT_RIGHT)) {
        enter(fighter, 604);
    }
    if (fighter->state == 420 && fighter->lado == -1 && (joy & FIGHT_UP) && (joy & FIGHT_LEFT)
        && !(joy & FIGHT_RIGHT)) {
        enter(fighter, 605);
    }
    if (fighter->state == 420 && fighter->lado == 1 && (joy & FIGHT_UP) && (joy & FIGHT_RIGHT)
        && !(joy & FIGHT_LEFT)) {
        enter(fighter, 605);
    }
    if ((fighter->state == 300 || fighter->state == 310 || fighter->state == 320 || fighter->state == 507
         || air_attack(fighter->state))
        && fighter->y_tenth >= fighter->floor_tenth && fighter->v_tenth >= 0) {
        enter(fighter, 606);
    }
    if (fighter->state == 300 && (pressed & FIGHT_LIGHT_PUNCH)) {
        enter_air(fighter, 301);
    }
    if (fighter->state == 300 && (pressed & FIGHT_MEDIUM_PUNCH)) {
        enter_air(fighter, 302);
    }
    if (fighter->state == 300 && (pressed & FIGHT_HEAVY_PUNCH)) {
        enter_air(fighter, 303);
    }
    if (fighter->state == 300 && (pressed & FIGHT_LIGHT_KICK)) {
        enter_air(fighter, 304);
    }
    if (fighter->state == 300 && (pressed & FIGHT_MEDIUM_KICK)) {
        enter_air(fighter, 305);
    }
    if (fighter->state == 300 && (pressed & FIGHT_HEAVY_KICK)) {
        enter_air(fighter, 306);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & FIGHT_LIGHT_PUNCH)) {
        enter_air(fighter, 321);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & FIGHT_MEDIUM_PUNCH)) {
        enter_air(fighter, 322);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & FIGHT_HEAVY_PUNCH)) {
        enter_air(fighter, 323);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & FIGHT_LIGHT_KICK)) {
        enter_air(fighter, 324);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & FIGHT_MEDIUM_KICK)) {
        enter_air(fighter, 325);
    }
    if ((fighter->state == 310 || fighter->state == 320) && (pressed & FIGHT_HEAVY_KICK)) {
        enter_air(fighter, 326);
    }
    if (fighter->state == 606 && (joy & FIGHT_DOWN)) {
        if ((fighter->lado == 1 && fighter->x > mid) || (fighter->lado == -1 && fighter->x < mid)) {
            fighter->lado = (FightS8)(-fighter->lado);
            enter(fighter, 608);
        } else {
            enter(fighter, 601);
        }
    }
    if (fighter->state == 550 && fighter->y_tenth >= fighter->floor_tenth && fighter->v_tenth >= 0) {
        enter(fighter, 551);
    }
    if (fighter->state == 551 && fighter->y_tenth >= fighter->floor_tenth && fighter->v_tenth >= 0) {
        enter(fighter, 552);
    }
    if (fighter->state == 410 && fighter->lado == 1 && (released & FIGHT_LEFT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 410 && fighter->lado == -1 && (released & FIGHT_RIGHT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 420 && fighter->lado == 1 && (released & FIGHT_RIGHT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 420 && fighter->lado == -1 && (released & FIGHT_LEFT)) {
        enter(fighter, 100);
    }
    if (fighter->state == 200 && !(joy & FIGHT_DOWN)) {
        enter(fighter, 602);
    }
    /* Midpoint of the two fighters. Crossing it while idle or walking forward turns. */
    if ((fighter->state == 100 || fighter->state == 420) && fighter->lado == 1 && fighter->x > mid) {
        fighter->lado = -1;
        enter(fighter, 607);
    }
    if ((fighter->state == 100 || fighter->state == 420) && fighter->lado == -1 && fighter->x < mid) {
        fighter->lado = 1;
        enter(fighter, 607);
    }
    if (fighter->state == 200 && fighter->lado == 1 && fighter->x > mid) {
        fighter->lado = -1;
        enter(fighter, 608);
    }
    if (fighter->state == 200 && fighter->lado == -1 && fighter->x < mid) {
        fighter->lado = 1;
        enter(fighter, 608);
    }
}

/* 611 plays when the other fighter is idle or already in the time-over pose. */
static int other_posed(FightU16 state) {
    return state == 100 || state == 572 || state == 616 || state == 617 || state == 618;
}

/* 616 is the time-over loss. Air, knockdown and KO stay in those states. */
static int airborne_special(const Fighter *fighter) {
    return (fighter->state == 710 || fighter->state == 720) && fighter->y_tenth < fighter->floor_tenth;
}

static int time_loss_blocked(const Fighter *fighter) {
    FightU16 state = fighter->state;
    return state == 616 || state == 570 || state == 571 || state == 572
        || state == 550 || state == 551 || state == 552
        || state == 300 || state == 310 || state == 320 || air_attack(state) || airborne_special(fighter);
}

static void round_end(Fighter *fighter, FightU16 other_state, FightS16 other_energy, int round_over) {
    if (!round_over) {
        return;
    }
    if (fighter->state == 100 && fighter->energy >= other_energy && other_posed(other_state)) {
        enter(fighter, 611);
    }
    if (!time_loss_blocked(fighter) && fighter->energy > 0 && fighter->energy <= other_energy) {
        enter(fighter, 616);
    }
}

static void physics(Fighter *fighter) {
    if (fighter->hspeed != 0) {
        move_x(fighter, fighter->hspeed);
    }
    if (fighter->v_tenth != 0) {
        fighter->y_tenth = (FightS16)(fighter->y_tenth + fighter->v_tenth);
        if (fighter->y_tenth >= fighter->floor_tenth) {
            fighter->y_tenth = fighter->floor_tenth;
            fighter->hspeed = 0;
            fighter->v_tenth = 0;
            fighter->gravity = 0;
            fight_emit_vertical_motion(fighter->player, 0, 0, 1);
        } else {
            fight_emit_vertical_motion(fighter->player, fighter->v_tenth, fighter->gravity, 0);
        }
    }
    if (fighter->gravity != 0) {
        fighter->v_tenth = (FightS16)(fighter->v_tenth + (FightS16)fighter->gravity);
    }
    if (fighter->state == 100) {
        fighter->hspeed = 0;
        fighter->v_tenth = 0;
    }
}

/* play.c with zoom off: if the gap is past 250, add Hspeed * -1. */
void fighter_limit_gap(Fighter *fighter, FightS16 other_x) {
    FightS16 gap = (FightS16)(fighter->x - other_x);
    if (gap < 0) {
        gap = (FightS16)(-gap);
    }
    if (gap > fighter->max_gap) {
        move_x(fighter, -fighter->hspeed);
    }
}

/* special.lua sets the rising speeds on frames 2, 3 and 4. Pixels become tenths. */
static void shoryu_speed(Fighter *fighter) {
    if (fighter->frame == 2) {
        fighter->v_tenth = -60;
        fighter->hspeed = 5;
        if (fighter->lado < 0) {
            fighter->hspeed = -5;
        }
    }
    if (fighter->frame == 3) {
        fighter->v_tenth = -10;
        fighter->hspeed = 0;
    }
    if (fighter->frame == 4) {
        fighter->v_tenth = 60;
    }
}

/* CharTemplate special.lua lifts the fighter, carries the spin, then descends. */
static void tatsu_speed(Fighter *fighter) {
    switch (fighter->frame) {
    case 1:
        fighter->v_tenth = -50;
        break;
    case 2:
        fighter->hspeed = (FightS16)(4 * fighter->lado);
        fighter->v_tenth = 0;
        break;
    case 18:
        fighter->v_tenth = 60;
        break;
    }
}

static void step_anim(Fighter *fighter) {
    FightU16 dest;
    /* 720 and the light air attacks are HitStack Single. */
    const FightMoveSettings *settings = fighter_move_settings(fighter);
    if (settings ? !fighter->single_hit :
        (fighter->state != 720 && fighter->state != 301 && fighter->state != 321
         && fighter->state != 304 && fighter->state != 324)) {
        fighter->attack_live = 1;
    }
    fighter->timer = 0;
    fighter->frame++;
    if (fighter->frame < fighter->move->frames) {
        fighter->pose = find_pose(fighter, fighter->state, (FightU8)fighter->frame);

        if (settings) {
            const FightFrameSettings *frame = fighter_frame_settings(fighter, fighter->state, fighter->frame);
            apply_frame_settings(fighter);
            if (frame && frame->next_state && frame->next_state != fighter->state) {
                enter(fighter, (FightU16)frame->next_state);
            }
        } else if (fighter->state == 720) {
            shoryu_speed(fighter);
        } else if (fighter->state == 710) {
            tatsu_speed(fighter);
        }
        return;
    }
    dest = settings && settings->next_state ? (FightU16)settings->next_state : fight_state_after_animation(fighter->state);
    if (dest != fighter->state) {
        enter(fighter, dest);
        return;
    }
    fighter->frame = 0;
    fighter->pose = find_pose(fighter, fighter->state, 0);
    if (settings) {
        apply_frame_settings(fighter);
    }
}

static void follow_red(Fighter *fighter) {
    if (fighter->red_energy == fighter->energy) {
        fighter->red_sleep = 60;
    }
    if (fighter->red_energy != fighter->energy) {
        fighter->red_sleep--;
        if (fighter->red_sleep < 0) {
            fighter->red_sleep = 0;
        }
    }
    if (fighter->red_energy != fighter->energy && fighter->red_sleep == 0) {
        fighter->red_energy = (FightS16)(fighter->red_energy - 5);
    }
}

void fighter_init(Fighter *fighter, FightU8 player, const FightMoveset *moveset, FightS16 x, FightS8 lado) {
    fighter_init_on_stage(fighter, player, moveset, x, lado, &fight_default_arena, FIGHT_DEFAULT_GAP);
}

void fighter_init_on_stage(Fighter *fighter, FightU8 player, const FightMoveset *moveset, FightS16 x,
                          FightS8 lado, const FightArena *arena, FightS16 max_gap) {
    int slot;
    fighter->stage_width = arena->width;
    fighter->floor_tenth = arena->floor_y * 10;
    fighter->left_edge = arena->left_x;
    fighter->right_edge = arena->right_x;
    fighter->max_gap = max_gap;
    fighter->held_input = 0;
    fighter->visible = 1;
    fighter->fall_on_hit = 0;
    fighter->single_hit = 0;
    fighter->player = player;
    fighter->moveset = moveset;
    fight_emit_vertical_motion(player, 0, 0, 1);
    fighter->x = fight_stage_clamp_x(x, fighter->left_edge, fighter->right_edge);
    fighter->y_tenth = fighter->floor_tenth;
    fighter->lado = lado;
    fighter->previous = 0;
    fighter->hitpause = 0;
    fighter->hit_received = 0;
    fighter->since_slot = 0;
    fighter->ball_on = 0;
    fighter->ball_x = 0;
    fighter->ball_y = 0;
    fighter->ball_hspeed = 0;
    fighter->ball_lado = lado;
    fighter->ball_frame = 0;
    fighter->ball_timer = 0;
    fighter->ball_tier = 0;
    fighter->special_tier = 0;
    for (slot = 0; slot <= 16; slot++) {
        fighter->dir_slot[slot] = 0;
        fighter->bt_slot[slot] = 0;
        fighter->age_slot[slot] = 0;
    }
    fighter->energy = MAX_ENERGY;
    fighter->red_energy = MAX_ENERGY;
    fighter->special = MAX_SPECIAL;
    fighter->red_sleep = 60;
    fighter->attack_live = 1;
    fighter->knock_armed = 0;
    fighter->knock_hspeed = 0;
    fighter->move = find_move(fighter, 100);
    fighter->state = 100;
    fighter->frame = 0;
    fighter->pose = find_pose(fighter, 100, 0);
    fighter->timer = 0;
    fighter->hspeed = 0;
    fighter->v_tenth = 0;
    fighter->gravity = 0;
    if (moveset->profile) {
        enter(fighter, 100);
    }
}

static int low_strike(FightU16 state) {
    return state == 200 || state == 601 || state == 608 || (state >= 201 && state <= 206);
}

int fighter_try_guard(Fighter *fighter, FightU16 attack_state) {
    FightU16 back = fighter->lado > 0 ? FIGHT_LEFT : FIGHT_RIGHT;
    int crouch = (fighter->held_input & FIGHT_DOWN) != 0;
    int neutral = fighter->state == 100 || fighter->state == 410 ||
                  fighter->state == 450 || fighter->state == 250 || crouching_ready(fighter);
    FightU16 state = crouch ? 250 : 450;
    if (!fighter->moveset->profile || !neutral || !(fighter->held_input & back) ||
        (!crouch && low_strike(attack_state)) || (crouch && air_attack(attack_state)) ||
        !fighter_find_move(fighter->moveset, state)) {
        return 0;
    }
    enter(fighter, state);
    return 1;
}

void fighter_hurt(Fighter *fighter, FightU16 tier, FightU16 attacker_state) {
    int low = fighter->state == 200 || fighter->state == 601 || fighter->state == 608
        || (fighter->state >= 201 && fighter->state <= 206)
        || (fighter->state >= 504 && fighter->state <= 506);
    int hurting = fighter->state == 501 || fighter->state == 502 || fighter->state == 503
        || fighter->state == 511 || fighter->state == 512 || fighter->state == 513;
    int overhead = air_attack(attacker_state) || low_strike(attacker_state)
        || attacker_state == 300 || attacker_state == 310 || attacker_state == 320;
    /* A hit in the jump, including an air attack, tumbles. A second hit knocks down. */
    if (fighter->state == 300 || fighter->state == 310 || fighter->state == 320 || air_attack(fighter->state)
        || airborne_special(fighter)) {
        enter(fighter, 507);
        return;
    }
    if (fighter->state == 507) {
        enter(fighter, 550);
        return;
    }
    if (fighter->state == 550 || fighter->state == 551 || fighter->state == 552) {
        return;
    }
    if (low && tier == 2) {
        enter(fighter, 505);
        return;
    }
    if (low && tier == 3) {
        enter(fighter, 506);
        return;
    }
    if (low) {
        enter(fighter, 504);
        return;
    }
    /* A crouching or jumping strike on a standing fighter uses 511, 512 and 513. */
    if (overhead && !hurting) {
        if (tier == 2) {
            enter(fighter, 512);
            return;
        }
        if (tier == 3) {
            enter(fighter, 513);
            return;
        }
        enter(fighter, 511);
        return;
    }
    if (tier == 2) {
        enter(fighter, 502);
        return;
    }
    if (tier == 3) {
        enter(fighter, 503);
        return;
    }
    enter(fighter, 501);
}

void fighter_fall(Fighter *fighter) {
    enter(fighter, 550);
}

void fighter_ko(Fighter *fighter) {
    enter(fighter, 570);
}

/* Hurtboxes overlap: each side steps 1. A wall passes that step to the other. */
void fighter_separate(Fighter *p1, Fighter *p2) {
    int a = p1->x;
    int b = p2->x;
    fight_separate_x(&a, &b, p1->left_edge, p1->right_edge);
    p1->x = (FightS16)a;
    p2->x = (FightS16)b;
}

FightU16 fighter_frame_duration(const Fighter *fighter, FightU16 frame) {
    static const FightU8 shoryu_time[3][6] = {
        {6, 6, 6, 6, 6, 6},
        {7, 7, 10, 7, 7, 10},
        {7, 8, 15, 8, 8, 15},
    };

    const FightMoveSettings *settings = fighter_move_settings(fighter);
    if (settings) {
        if (fighter->special_tier >= 1 && fighter->special_tier <= 3 &&
            settings->variant_time[fighter->special_tier - 1]) {
            return settings->variant_time[fighter->special_tier - 1][frame];
        }
        return fighter->move->time[frame];
    }

    if (fighter->state == 720 && frame < 6 && fighter->special_tier >= 1 && fighter->special_tier <= 3) {
        return shoryu_time[fighter->special_tier - 1][frame];
    }
    if (fighter->state == 700 && fighter->moveset->fireball_tier_timing && fighter->special_tier >= 1 && fighter->special_tier <= 3) {
        /* RyuSSF2T char.lua uses 4, 5 and 6 ticks per pose for V1, V2 and V3. */
        return (FightU16)(3 + fighter->special_tier);
    }
    if (fighter->state == 710) {
        return frame < 2 ? 6 : (FightU16)(5 + fighter->special_tier);
    }
    /* 255 holds the frame until a transition changes the state. */
    return fighter->move->time[frame];
}

void fighter_update(Fighter *fighter, FightU16 joy, FightS16 mid, FightS16 other_x, FightU16 other_state, FightS16 other_energy, int round_over) {
    FightU16 pressed = joy & (FightU16)~fighter->previous;
    FightU16 released = fighter->previous & (FightU16)~joy;
    if (fighter->since_slot < 999) {
        fighter->since_slot++;
    }
    note_input(fighter, joy, pressed);
    fighter->previous = joy;
    read_special(fighter, pressed);
    follow_red(fighter);
    if (fighter->hitpause > 0) {
        fighter->hitpause--;
        if (fighter->hitpause == 0) {
            fighter->hit_received = 0;
        }
        /* Light knock is (int)1.8, which is 1, times the attacker's facing. */
        if (fighter->hitpause == 1 && fighter->knock_armed) {
            fighter->hspeed = fighter->knock_hspeed;
            fighter->knock_armed = 0;
        }
        round_end(fighter, other_state, other_energy, round_over);
        projectile(fighter);

        return;
    }
    read_controls(fighter, joy, pressed, released, mid, other_x);
    round_end(fighter, other_state, other_energy, round_over);
    physics(fighter);
    FightU16 duration = fighter_frame_duration(fighter, fighter->frame);
    if (duration < 255 && fighter->timer >= duration) {
        step_anim(fighter);
    }
    projectile(fighter);

    fighter->timer++;
}

void fighter_step_pair(Fighter *a, Fighter *b, FightU16 input_a, FightU16 input_b, int round_over) {
    FightS16 x1 = a->x;
    FightS16 x2 = b->x;
    FightS16 mid = (FightS16)((x1 + x2) / 2);
    fighter_update(a, input_a, mid, x2, b->state, b->energy, round_over);
    fighter_limit_gap(a, b->x);
    fighter_update(b, input_b, mid, x1, a->state, a->energy, round_over);
    fighter_limit_gap(b, a->x);
}
