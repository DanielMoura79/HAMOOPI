#ifndef HAMOOPI_FIGHT_TYPES_H
#define HAMOOPI_FIGHT_TYPES_H

/* Keep the core's types independent of SDK headers and their aliases. */
typedef unsigned char FightU8;
typedef signed char FightS8;
typedef unsigned short FightU16;
typedef signed short FightS16;

typedef enum {
    FIGHT_BOX_HURT, FIGHT_BOX_STRIKE, FIGHT_BOX_PROJECTILE, FIGHT_BOX_COUNT
} FightBoxKind;

#endif
