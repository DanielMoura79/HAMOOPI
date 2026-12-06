#ifndef HIT_H
#define HIT_H

#include "fighter.h"
#include "chbox.h"

typedef enum {
    FIGHT_BOX_HURT, FIGHT_BOX_STRIKE, FIGHT_BOX_PROJECTILE, FIGHT_BOX_COUNT
} FightBoxKind;

int hit_world_box(const Fighter *fighter, FightBoxKind kind, ChBox *box);

void hit_resolve(Fighter *p1, Fighter *p2);
/* rest(HitPauseKO) finishes before the KO pose. Call this on the frame after that hold. */
void hit_finish_ko(Fighter *p1, Fighter *p2);
void hit_clear(void);
int hit_ko(void);
int hit_winner(void);
int hit_perfect(void);

#endif
