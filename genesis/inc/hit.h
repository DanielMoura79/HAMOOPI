#ifndef HIT_H
#define HIT_H

#include "fighter.h"
#include "modules/collision.h"

typedef enum {
    HIT_DEBUG_HURT, HIT_DEBUG_STRIKE, HIT_DEBUG_PROJECTILE, HIT_DEBUG_COUNT
} HitDebugBox;

bool hit_debug_box(const Fighter *fighter, HitDebugBox kind, ChBox *box);

void hit_resolve(Fighter *p1, Fighter *p2);
/* rest(HitPauseKO) finishes before the KO pose. Call this on the frame after that hold. */
void hit_finish_ko(Fighter *p1, Fighter *p2);
void hit_clear(void);
int hit_ko(void);
int hit_winner(void);
int hit_perfect(void);

#endif
