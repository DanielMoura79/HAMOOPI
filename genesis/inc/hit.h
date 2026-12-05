#ifndef HIT_H
#define HIT_H

#include "fighter.h"

void hit_resolve(Fighter *p1, Fighter *p2);
void hit_clear(void);
int hit_ko(void);
int hit_winner(void);
int hit_perfect(void);

#endif
