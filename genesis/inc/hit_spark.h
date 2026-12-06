#ifndef HIT_SPARK_H
#define HIT_SPARK_H

#include <genesis.h>

void hit_spark_init(Sprite *a, Sprite *b);
void hit_spark_clear(void);
/* tier 1, 2 and 3 select sparks 991, 992 and 993. x and y are the hit point. */
void hit_spark_spawn(s16 x, s16 y, u16 tier);
void hit_spark_place(s16 camera_x);

#endif
