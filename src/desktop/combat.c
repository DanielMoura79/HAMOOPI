#include "combat.h"

#include "../core/combat/fight_input.h"
#include "../core/combat/fight_motion.h"
#include "../core/combat/fighter.h"
#include "../core/combat/match.h"
#include "../game_loop/play.h"

static MatchState match;
static MatchRules rules;
static MatchSetup setup;
static Fighter fighters[2];
static FighterRead reading[2];
static int air_travel[2];
static SAMPLE *special_samples[2][MAX_SPECIAL_INPUTS];
static int slowdown_active;

static int clamp(int value, int minimum, int maximum) {
    return value < minimum ? minimum : value > maximum ? maximum : value;
}

static int fighter_posture(int state) {
    if (state == 250 || state == 450) {
        return 9;
    }
    if (state >= 500 && state < 510) {
        return state <= 503 ? 51 : state <= 506 ? 52 : 53;
    }
    if (state >= 300 && state <= 326) {
        return 3;
    }
    if ((state >= 200 && state <= 226) || state == 601 || state == 608) {
        return 2;
    }
    return state < 500 || (state >= 602 && state <= 607) ? 1 : 0;
}

static FightU16 combat_input(int player) {
    const struct PlayerDEF *p = &P[player];
    return (p->key_UP_pressed || p->key_UP_hold ? FIGHT_UP : 0) |
           (p->key_DOWN_pressed || p->key_DOWN_hold ? FIGHT_DOWN : 0) |
           (p->key_LEFT_pressed || p->key_LEFT_hold ? FIGHT_LEFT : 0) |
           (p->key_RIGHT_pressed || p->key_RIGHT_hold ? FIGHT_RIGHT : 0) |
           (p->key_BT1_pressed || p->key_BT1_hold ? FIGHT_LIGHT_PUNCH : 0) |
           (p->key_BT2_pressed || p->key_BT2_hold ? FIGHT_MEDIUM_PUNCH : 0) |
           (p->key_BT3_pressed || p->key_BT3_hold ? FIGHT_HEAVY_PUNCH : 0) |
           (p->key_BT4_pressed || p->key_BT4_hold ? FIGHT_LIGHT_KICK : 0) |
           (p->key_BT5_pressed || p->key_BT5_hold ? FIGHT_MEDIUM_KICK : 0) |
           (p->key_BT6_pressed || p->key_BT6_hold ? FIGHT_HEAVY_KICK : 0);
}

static void present_fighters(void) {
    for (int i = 0; i < 2; i++) {
        const FighterRead *read = &reading[i];
        const ProjectileRead *projectile = &read->projectile;
        int player = i + 1;
        struct PlayerDEF *view = &P[player];
        int projectile_state = projectile->phase == PROJECTILE_IMPACT ? 702 :
                               projectile->phase == PROJECTILE_ABSENT ? 0 : 701;
        if (view->State != read->state) {
            view->MovStartFrame = frame_count;
        }
        if (view->State != read->state || view->IndexAnim != read->frame) {
            view->StartFrame = frame_count;
        }
        player_present_fight_frame(player, read->state, read->frame, projectile_state);
        view->x = read->x;
        view->y = read->y;
        view->Lado = read->facing;
        view->Visible = read->visible;
        view->Flipped = read->flipped;
        view->Energy = read->energy;
        view->EnergyRedBar = read->red_energy;
        view->Special = read->special;
        view->Special_Version = read->attack_strength;
        view->ConstanteY = air_travel[i] / 10;
        view->Hspeed = read->horizontal_speed;
        view->Vspeed = read->vertical_speed_tenths / 10.0f;
        view->Gravity = read->gravity_tenths / 10.0f;
        strcpy(view->HitType_string, read->knockdown_attack ? "Fall" : "Normal");
        strcpy(view->HitStack_string, read->single_hit ? "Single" : "Multi");
        view->Round_Wins = match.wins[i];
        view->TotalFrames = read->frame_count - 1;
        view->QtdeMagias = projectile_state != 0;
        Fireball[player].Ativa = projectile->phase;
        Fireball[player].x = projectile->x;
        Fireball[player].y = projectile->y;
        Fireball[player].Direcao = projectile->flipped ? -1 : 1;
        Fireball[player].IndexAnim = projectile->frame;
    }
    P1_FrameTime = match_read_frame_duration(&match, 0) - 1;
    P2_FrameTime = match_read_frame_duration(&match, 1) - 1;
    P1HitPause = reading[0].hitstop;
    P2HitPause = reading[1].hitstop;
    MomentoDoP1 = fighter_posture(reading[0].state);
    MomentoDoP2 = fighter_posture(reading[1].state);
    ForcaDoGolpeP1 = reading[0].attack_strength;
    ForcaDoGolpeP2 = reading[1].attack_strength;
    ShakeDist = (frame_count & 1) ? 1 : -1;
    MeioDaTela = (P[1].x + P[2].x) / 2;
    RoundTime = match.clock;
    RoundAtual = match.round;
    timer_rounds = match.phase == MATCH_INTRO ? match.phase_ticks : MATCH_INTRO_TICKS;
    timer_final_de_rounds = match.phase == MATCH_RESULT || match.phase == MATCH_COMPLETE ?
                           match.phase_ticks : 0;
    players_disabled = match.phase != MATCH_ACTIVE;
}

void desktop_combat_start(void) {
    const FightMoveset *left = player_fight_moveset(1);
    const FightMoveset *right = player_fight_moveset(2);
    rules = (MatchRules){clamp(EndRoundT, 1, 65535),
                         clamp(EndRoundT, 1, ROUND_DRAW_RESULT_TICKS),
                         clamp(RoundTotal, 1, 255)};
    setup = (MatchSetup){
        clamp(RoundTime, 0, 32767), MATCH_KO_FREEZE_TICKS,
        clamp(bg_test->w, 160, 32767), clamp(bg_test->h - 20, 0, 3000),
        clamp(op_Zoom ? (int)(bg_test_2x->h * 0.6) : FIGHT_DEFAULT_GAP, 1, 32767),
        {clamp(P[1].Energy, 0, MAX_ENERGY), clamp(P[2].Energy, 0, MAX_ENERGY)},
        {clamp(P[1].Special, 0, MAX_SPECIAL), clamp(P[2].Special, 0, MAX_SPECIAL)}
    };
    AlturaPiso = setup.floor_y;
    for (int i = 0; i < 2; i++) {
        for (int special = 0; special < MAX_SPECIAL_INPUTS; special++) {
            destroy_sample(special_samples[i][special]);
            special_samples[i][special] = NULL;
        }
        Fireball[i + 1].SprCacheIndex = -1;
    }
    slowdown_active = 0;
    Qtde_HitBox = 0;
    match_start_configured(&match, &rules, &setup, &fighters[0], &fighters[1], left, right);
    match_read_fighters(&match, reading);
    present_fighters();
}

FightU8 desktop_combat_step(void) {
    FightU8 events;
    hit_on_p1 = hit_on_p2 = 0;
    events = match_step_read(&match, combat_input(1), combat_input(2), 1, reading);
    if (events & MATCH_ROUND_ENDED) {
        if (match.perfect && match.round_winner) {
            P[match.round_winner].Perfects++;
        }
        zeraListaDeInputs();
    }
    if (events & MATCH_KO_RELEASED) {
        slowdown_active = 1;
        EndRoundSlowDown = 15;
        Ctrl_FPS = 15;
    } else if (slowdown_active) {
        if ((events & (MATCH_ROUND_STARTED | MATCH_FINISHED)) || EndRoundSlowDown >= END_ROUND_SLOWDOWN_MAX) {
            slowdown_active = 0;
            Ctrl_FPS = DEFAULT_FPS;
            EndRoundSlowDown = END_ROUND_SLOWDOWN_MAX;
        } else {
            EndRoundSlowDown += match.phase_ticks <= 50 ? 0.2f : 1.0f;
            Ctrl_FPS = clamp((int)EndRoundSlowDown, 1, DEFAULT_FPS);
        }
    }
    present_fighters();
    return events;
}

void desktop_combat_adjust_gauges(int player, int delta) {
    match_adjust_gauges(&match, player - 1, delta);
    match_read_fighters(&match, reading);
}

void desktop_combat_read_frame_data(int player, FightFrameData *out) {
    match_read_frame_data(&match, player - 1, out);
}

int desktop_combat_read_box(int player, FightBoxKind kind, int index, ChBox *out) {
    return match_read_box_at(&match, player - 1, kind, index, out);
}

int desktop_combat_result(void) {
    return match.winner;
}

RoundOutcome desktop_round_outcome(void) {
    return (RoundOutcome){match.round_winner, match.perfect};
}

void desktop_combat_leave(void) {
    players_disabled = 0;
    Ctrl_FPS = DEFAULT_FPS;
    EndRoundSlowDown = END_ROUND_SLOWDOWN_MAX;
    timer_rounds = 0;
    timer_final_de_rounds = 0;
    P[1].Round_Wins = P[2].Round_Wins = 0;
}

void fight_emit_sound(FightU8 player, FightSound sample, FightU8 impact) {
    SAMPLE *sound = NULL;
    switch (sample) {
    case FIGHT_SOUND_PUNCH: sound = attacklvl1; break;
    case FIGHT_SOUND_ATTACK2: sound = attacklvl2; break;
    case FIGHT_SOUND_ATTACK3: sound = attacklvl3; break;
    case FIGHT_SOUND_HIT1: sound = hitlvl1; break;
    case FIGHT_SOUND_HIT2: sound = hitlvl2; break;
    case FIGHT_SOUND_HIT3: sound = hitlvl3; break;
    default: {
        int state = match_read_fighter_state(&match, player);
        int index = (state - 700) / 10;
        if (state < 700 || index >= MAX_SPECIAL_INPUTS) {
            break;
        }
        if (!special_samples[player][index]) {
            char path[128];
            snprintf(path, sizeof(path), "data/chars/%s/%d.wav", P[player + 1].Name, state);
            special_samples[player][index] = load_sample(path);
        }
        sound = special_samples[player][index];
        break;
    }
    }
    if (impact) {
        hit_on_p1 = player == 1;
        hit_on_p2 = player == 0;
    }
    if (sound) {
        play_sample(sound, 255, 128, 1000, 0);
    }
}

void fight_emit_impact(FightS16 x, FightS16 y, FightU16 tier) {
    if (Qtde_HitBox + 1 >= MAX_HIT_SPARKS) {
        return;
    }
    int size = tier == 3 ? 65 : tier == 2 ? 50 : 30;
    struct HitSparkDEF *spark = &HitSpark[++Qtde_HitBox];
    spark->Type = 990 + tier;
    spark->x = x * 2;
    spark->y = y * 2;
    spark->XAlign = -size;
    spark->YAlign = -size;
    spark->StartFrame = frame_count;
    spark->FrameTime = 1;
    spark->TotalFrames = 5;
    spark->IndexAnim = 0;
}

void fight_emit_vertical_motion(FightU8 player, FightS16 velocity, FightU16 gravity, FightU8 grounded) {
    air_travel[player] = grounded ? 0 : air_travel[player] + velocity - (FightS16)gravity;
}
